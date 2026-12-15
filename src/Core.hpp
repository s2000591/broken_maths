#pragma once
#include "Modules.hpp"
#include <atomic>
namespace bm {
constexpr unsigned slots=8;
constexpr unsigned routeCount=slots*slots*inputs*outputs;
struct RouteMod {unsigned slot=0,port=0;double depth=0;};
struct Patch {
 std::array<ModuleConfig,slots> modules{};
 std::array<double,routeCount> gains{};
 std::array<RouteMod,routeCount> modulation{};
 unsigned left=0,right=0;
 double master=0.12;
 uint32_t reset=0;
 static constexpr unsigned index(unsigned from,unsigned out,unsigned to,unsigned in) noexcept{return (((to*inputs+in)*slots+from)*outputs+out);}
 void connect(unsigned from,unsigned out,unsigned to,unsigned in,double gain=1) noexcept {if(from<slots&&out<outputs&&to<slots&&in<inputs)gains[index(from,out,to,in)]=gain;}
 bool active(unsigned i)const noexcept {return gains[i]!=0||modulation[i].depth!=0;}
 void modulate(unsigned from,unsigned out,unsigned to,unsigned in,unsigned source,unsigned port,double depth) noexcept {
  if(from<slots&&out<outputs&&to<slots&&in<inputs&&source<slots&&port<outputs)modulation[index(from,out,to,in)]={source,port,depth};
 }
 void disconnect(unsigned from,unsigned out,unsigned to,unsigned in) noexcept {if(from<slots&&out<outputs&&to<slots&&in<inputs){auto i=index(from,out,to,in);gains[i]=0;modulation[i]={};}}
 // Schema 1 stored flat indices with two destination inputs.
 static constexpr unsigned legacyIndex(unsigned old) noexcept {
  unsigned out=old%2;old/=2;unsigned from=old%8;old/=8;unsigned in=old%2;unsigned to=old/2;
  return index(from,out,to,in);
 }
};
inline Patch sanitize(Patch p) noexcept {
 for(auto& m:p.modules){if(m.type>=registry.size())m=make("constant");
 if(static_cast<unsigned>(m.policy)>=static_cast<unsigned>(Policy::count))m.policy=Policy::propagate;
 const auto& d=registry[m.type];
 auto clamp=[](double x,Param a){return std::isfinite(x)?std::clamp(x,a.min,a.max):a.def;};
 for(unsigned i=0;i<parameterCapacity;++i)m.params.at(i)=clamp(m.params.at(i),d.parameter(i));}
 for(auto& g:p.gains)g=std::isfinite(g)?std::clamp(g,-8.0,8.0):0;
 for(auto& m:p.modulation){if(m.slot>=slots||m.port>=outputs||!std::isfinite(m.depth))m={};else m.depth=std::clamp(m.depth,-8.0,8.0);}
 for(unsigned t=0;t<slots;++t)for(unsigned i=registry[p.modules[t].type].inputCount;i<inputs;++i)for(unsigned f=0;f<slots;++f)for(unsigned o=0;o<outputs;++o)p.disconnect(f,o,t,i);
 p.left=std::min(p.left,slots-1);p.right=std::min(p.right,slots-1);
 p.master=std::isfinite(p.master)?std::clamp(p.master,0.0,0.5):0;
 return p;
}
// Single consumer, serialized producers. No allocation or lock in consume.
// Each slot has exactly one owner; exchange transfers ownership.
class Mailbox {
 std::array<Patch,3> data{};
 std::atomic<unsigned> middle{1};
 unsigned front=0,back=2;
public:
 void publish(const Patch& p) noexcept {data[back]=p;back=middle.exchange(back|4u,std::memory_order_acq_rel)&3u;}
 bool consume(Patch& p) noexcept {if(!(middle.load(std::memory_order_acquire)&4u))return false;
 front=middle.exchange(front,std::memory_order_acq_rel)&3u;p=data[front];return true;}
};
static_assert(std::atomic<unsigned>::is_always_lock_free);
struct Edge {unsigned from,out,in; double gain; bool delayed; RouteMod mod;};
class Engine {
 Patch patch{};
 std::array<State,slots> state{};
 std::array<std::array<double,outputs>,slots> values{},previous{};
 std::array<unsigned,slots> order{},counts{};
 std::array<std::array<Edge,slots*inputs*outputs>,slots> edges{};
 std::array<double,2> dcIn{},dcOut{};
 std::array<In,slots> lastInputs{};
 double level=0;
 bool initialized=false;
 void compile() noexcept {
  // Kahn-style ordering. If a cycle blocks progress, lowest remaining slot
  // is chosen and its incoming edges from unscheduled slots become delayed.
  std::array<bool,slots> done{};
  std::array<unsigned,slots> rank{};
  for(unsigned k=0;k<slots;++k){
   unsigned pick=slots, fallback=slots;
   for(unsigned t=0;t<slots;++t)if(!done[t]){
    if(fallback==slots)fallback=t;
    bool blocked=false;
    for(unsigned f=0;f<slots;++f)if(f!=t&&!done[f])
     for(unsigned o=0;o<outputs;++o)for(unsigned i=0;i<inputs;++i)
      blocked|=patch.active(Patch::index(f,o,t,i));
    if(!blocked){pick=t;break;}
   }
   if(pick==slots)pick=fallback;
   order[k]=pick;rank[pick]=k;done[pick]=true;
  }
  counts.fill(0);
  for(unsigned t=0;t<slots;++t)for(unsigned i=0;i<inputs;++i)
   for(unsigned f=0;f<slots;++f)for(unsigned o=0;o<outputs;++o){
    auto idx=Patch::index(f,o,t,i);
    if(patch.active(idx))edges[t][counts[t]++]={f,o,i,patch.gains[idx],rank[f]>=rank[t],patch.modulation[idx]};
   }
 }
public:
 void apply(Patch p) noexcept {
  p=sanitize(p);bool reset=!initialized||p.reset!=patch.reset;
  for(unsigned i=0;i<slots;++i)if(reset||p.modules[i].type!=patch.modules[i].type){state[i]={};state[i].rng^=0x85ebca6bu*(i+1);values[i]={};previous[i]={};}
  if(reset){dcIn={};dcOut={};level=0;}
  patch=p;compile();initialized=true;
 }
 void tick(const Context& c) noexcept {
  previous=values;
  for(auto t:order){In a{};for(unsigned n=0;n<counts[t];++n){const auto& e=edges[t][n];double g=e.gain;
    if(e.mod.depth!=0){g+=e.mod.depth*previous[e.mod.slot][e.mod.port];if(std::isfinite(g))g=std::clamp(g,-8.0,8.0);}
    if(g!=0)a[e.in]+=(e.delayed?previous:values)[e.from][e.out]*g;}
   lastInputs[t]=a;values[t]=bm::tick(state[t],patch.modules[t],a,c);}
 }
 double inputValue(unsigned slot,unsigned port)const noexcept{return lastInputs[slot][port];}
 double value(unsigned slot,unsigned port=0)const noexcept{return values[slot][port];}
 uint64_t slotEvents(unsigned slot)const noexcept{return state[slot].events;}
 uint64_t events()const noexcept{uint64_t n=0;for(auto& s:state)n+=s.events;return n;}
 static double finiteBound(double x) noexcept{return std::isfinite(x)?std::clamp(x,-8.0,8.0):0;}
 std::array<float,2> render(const Context& c,bool mute=false) noexcept {
  tick(c);
  double target=mute?0:patch.master*c.gate;
  level+=(target-level)*(-std::expm1(-1/(0.008*c.rate)));
  std::array<float,2> out{};
  for(unsigned j=0;j<2;++j){
   double x=finiteBound(value(j?patch.right:patch.left));
   double y=x-dcIn[j]+std::exp(-2*std::numbers::pi*12/c.rate)*dcOut[j];dcIn[j]=x;dcOut[j]=y;
   out[j]=mute?0.f:static_cast<float>(std::clamp(std::tanh(y)*level,-0.5,0.5));
  }
  return out;
 }
};
}

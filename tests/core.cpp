#include "Presets.hpp"
#include "Safety.hpp"
#include "Telemetry.hpp"
#include "PatchEdit.hpp"
#include "ModuleGuide.hpp"
#include <thread>
#include <catch2/catch_test_macros.hpp>
#include <random>
TEST_CASE("Nonfinite policy and event port"){
 bm::State s;auto m=bm::make("divide");bm::Context c;
 auto v=bm::tick(s,m,{1,0},c);REQUIRE(std::isinf(v[0]));REQUIRE(v[1]==1);
 m.policy=bm::Policy::zero;v=bm::tick(s,m,{0,0},c);REQUIRE(v[0]==0);REQUIRE(s.events==2);
 m.policy=bm::Policy::hold;bm::tick(s,m,{3,1},c);REQUIRE(bm::tick(s,m,{1,0},c)[0]==3);
}
TEST_CASE("Graph schedules feedforward before destination and delays self feedback"){
 bm::Patch p;p.modules[7]=bm::make("constant");p.modules[7].params.p=2;p.modules[1]=bm::make("add");p.connect(7,0,1,0,2);p.connect(1,0,1,1);
 bm::Engine e;e.apply(p);e.tick({});REQUIRE(e.value(1)==4);e.tick({});REQUIRE(e.value(1)==8);
}
TEST_CASE("All presets finite and audible at host boundary"){
 for(unsigned n=0;n<bm::names.size();++n)for(double rate:{44100.,48000.,96000.}){
  bm::Engine e;e.apply(bm::preset(n));bm::Context c;c.rate=rate;c.gate=1;double peak=0;
  for(int j=0;j<12000;++j){auto a=e.render(c);for(float x:a){REQUIRE(std::isfinite(x));REQUIRE(std::abs(x)<=0.5f);peak=std::max(peak,double(std::abs(x)));}}
  INFO(bm::names[n]);REQUIRE(peak>0.0001);
 }
}
TEST_CASE("Random graphs remain bounded"){
 std::mt19937 rng(71);bm::Context c;c.gate=1;
 for(int k=0;k<100;++k){bm::Patch p;for(auto& m:p.modules){m=bm::make(bm::registry[rng()%bm::registry.size()].id);m.policy=static_cast<bm::Policy>(rng()%unsigned(bm::Policy::count));}
 for(int i=0;i<50;++i)p.connect(rng()%bm::slots,rng()%bm::outputs,rng()%bm::slots,rng()%bm::inputs,double(int(rng()%17)-8));
 bm::Engine e;e.apply(p);for(int i=0;i<200;++i)for(float x:e.render(c)){REQUIRE(std::isfinite(x));REQUIRE(std::abs(x)<=0.5f);}}
}
TEST_CASE("Mailbox delivers latest coherent patch"){
 bm::Mailbox m;bm::Patch a,b;a.left=2;a.right=3;m.publish(a);a.left=4;a.right=5;m.publish(a);REQUIRE(m.consume(b));REQUIRE(b.left==4);REQUIRE(b.right==5);REQUIRE_FALSE(m.consume(b));
}

TEST_CASE("Startup waits for first gate, ramps five seconds, panic rearms"){
 bm::OutputGuard g;g.prepare(48000);
 for(int i=0;i<480000;++i)REQUIRE(g.gain(false,false)==0);
 REQUIRE(g.gain(true,false)==0);
 for(int i=1;i<120000;++i)g.gain(true,false);
 auto mid=g.gain(true,false);REQUIRE(mid>0.499);REQUIRE(mid<0.501);
 for(int i=120001;i<240001;++i)g.gain(true,false);
 REQUIRE(g.gain(true,false)>0.999);
 REQUIRE(g.gain(true,true)==0);REQUIRE(g.gain(true,false)==0);
 g.patchChanged();REQUIRE(g.gain(true,false)==0);
 REQUIRE(bm::OutputGuard::sample(bm::nan(),1)==0);
 REQUIRE(bm::OutputGuard::sample(100,1)==0.25f);
 REQUIRE(bm::OutputGuard::sample(-100,1)==-0.25f);
 REQUIRE(bm::OutputGuard::sample(1,0)==0);
}

TEST_CASE("Scope ring returns chronological samples"){
 bm::ScopeBuffer b;
 for(unsigned i=0;i<bm::ScopeBuffer::length+3;++i)for(int j=0;j<4;++j)b.push(float(i),-float(i));
 auto f=b.read();REQUIRE(f[0][0]==3);REQUIRE(f[0].back()==float(bm::ScopeBuffer::length+2));REQUIRE(f[1].back()==-f[0].back());
}
TEST_CASE("Registry ids unique and new modules bounded at host"){
 for(unsigned i=0;i<bm::registry.size();++i){REQUIRE(bm::kind(bm::registry[i].id)==i);auto m=bm::make(bm::registry[i].id);REQUIRE(m.type==i);}
}
TEST_CASE("Concurrent mailbox delivers coherent snapshots"){
 bm::Mailbox m;std::atomic<bool> done=false;std::thread writer([&]{for(unsigned i=1;i<20000;++i){bm::Patch p;p.reset=i;p.master=double(i);p.gains.fill(double(i));m.publish(p);}done.store(true,std::memory_order_release);});
 bool coherent=true;unsigned last=0;
 do{bm::Patch p;if(m.consume(p)){coherent&=p.reset>=last && p.master==double(p.reset);for(auto x:p.gains)coherent&=x==p.master;last=p.reset;}}while(!done.load(std::memory_order_acquire));
 writer.join();bm::Patch p;if(m.consume(p)){coherent&=p.reset>=last&&p.master==double(p.reset);last=p.reset;}REQUIRE(coherent);REQUIRE(last==19999);
}

TEST_CASE("Legacy route mapping preserves every source and destination"){
 for(unsigned t=0;t<bm::slots;++t)for(unsigned i=0;i<2;++i)for(unsigned f=0;f<bm::slots;++f)for(unsigned o=0;o<2;++o)
 REQUIRE(bm::Patch::legacyIndex(((t*2+i)*8+f)*2+o)==bm::Patch::index(f,o,t,i));
}
TEST_CASE("Four input routing and parameter metadata"){
 bm::Patch p;for(unsigned i=0;i<4;++i){p.modules[i]=bm::make("constant");p.modules[i].params.p=i+1;}
 p.modules[4]=bm::make("mix4");p.modules[4].params={1,2,3,4};
 for(unsigned i=0;i<4;++i)p.connect(i,0,4,i);bm::Engine e;e.apply(p);e.tick({});REQUIRE(e.value(4)==30);
 p.modules[4]=bm::make("add");p=bm::sanitize(p);REQUIRE(p.gains[bm::Patch::index(3,0,4,3)]==0);
}
TEST_CASE("Mutation deterministic, preserves topology and master, reversible"){
 auto p=bm::preset(21),a=bm::mutate(p,77),b=bm::mutate(p,77);
 REQUIRE(a.master==p.master);REQUIRE(a.gains==b.gains);
 for(unsigned i=0;i<bm::routeCount;++i)REQUIRE((a.gains[i]==0)==(p.gains[i]==0));
 bm::History h;h.record(p);REQUIRE(h.undo(a));REQUIRE(a.gains==p.gains);REQUIRE(h.redo(a));REQUIRE(a.gains==b.gains);
}

TEST_CASE("Route modulation is previous-sample and zero base is active"){
 bm::Patch p;p.modules[0]=bm::make("constant");p.modules[0].params.p=2;p.modules[1]=bm::make("constant");p.modules[1].params.p=0.5;p.modules[2]=bm::make("add");
 p.modulate(0,0,2,0,1,0,2);bm::Engine e;e.apply(p);e.tick({});REQUIRE(e.value(2)==0);e.tick({});REQUIRE(e.value(2)==2);
 p.disconnect(0,0,2,0);e.apply(p);e.tick({});REQUIRE(e.value(2)==0);
}
TEST_CASE("Exception pulse can switch a route without a base gain"){
 bm::Patch p;p.modules[0]=bm::make("constant");p.modules[0].params.p=1;p.modules[1]=bm::make("divide");p.modules[1].policy=bm::Policy::zero;p.modules[2]=bm::make("add");
 p.modulate(0,0,2,0,1,1,0.5);bm::Engine e;e.apply(p);e.tick({});REQUIRE(e.value(2)==0);e.tick({});REQUIRE(e.value(2)==0.5);
}
TEST_CASE("Modulation invalid source and narrow ports sanitized"){
 bm::Patch p;p.modulation[0]={99,0,1};p.modules[1]=bm::make("add");p.modulate(0,0,1,3,0,0,1);
 p=bm::sanitize(p);REQUIRE(p.modulation[0].depth==0);REQUIRE_FALSE(p.active(bm::Patch::index(0,0,1,3)));
}

TEST_CASE("Guide IDs and input masks match registry order"){
 for(unsigned i=0;i<bm::registry.size();++i){REQUIRE(std::string_view(bm::guide(i).id)==bm::registry[i].id);REQUIRE((bm::guide(i).used>>bm::registry[i].inputCount)==0);}
}
TEST_CASE("Reachability includes modulator and ignores unused input"){
 bm::Patch p;p.modules[2]=bm::make("add");p.modules[3]=bm::make("constant");p.left=p.right=2;
 p.connect(0,0,2,0,1);p.modulate(0,0,2,0,1,1,0.5);p.connect(4,0,3,0);
 auto a=bm::analyze(p);REQUIRE(a.reachable[0]);REQUIRE(a.reachable[1]);REQUIRE(a.reachable[2]);REQUIRE_FALSE(a.reachable[3]);REQUIRE_FALSE(a.reachable[4]);REQUIRE(a.relevant[bm::Patch::index(0,0,2,0)]);
 p.connect(4,0,2,1,1);p.modules[2]=bm::make("log");a=bm::analyze(p);REQUIRE_FALSE(a.reachable[4]);
}
TEST_CASE("Examples are finite at output and preserve selected module"){
 for(unsigned i=0;i<bm::registry.size();++i){auto p=bm::example(i);REQUIRE(p.modules[5].type==i);bm::Engine e;e.apply(p);bm::Context c;c.gate=1;for(int j=0;j<1000;++j)for(float x:e.render(c)){REQUIRE(std::isfinite(x));REQUIRE(std::abs(x)<=0.5f);}}
}

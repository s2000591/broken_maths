#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.hpp"
#include "Safety.hpp"
#include "PatchEdit.hpp"
#include "ModuleGuide.hpp"
#include "Telemetry.hpp"
#include "LabEditor.hpp"
#include <mutex>
#include <atomic>
#include <cstdint>

namespace {
constexpr int schema=3;
class Processor final : public juce::AudioProcessor {
 bm::Engine engine;
 bm::Mailbox mailbox;
 mutable std::mutex editMutex; // UI/state producers only; never acquired in processBlock
 bm::Patch patch=bm::preset(0);
 bm::History history;
 bool gesture=false,gestureRecorded=false;
 std::atomic<unsigned> revision{0};
 std::atomic<bool> drone{false}, panic{false};
 std::atomic<float> meter{0};
 std::atomic<uint64_t> eventCount{0};
 bm::ScopeBuffer scope,rawScope;
 std::atomic<unsigned> scopeSlot{0};
 std::array<std::atomic<uint64_t>,bm::slots> perSlot{};
 std::array<std::atomic<float>,bm::slots> rawPeak{},rawSpan{};
 std::array<std::atomic<bool>,bm::slots> rawBad{};
 std::array<std::array<std::atomic<float>,bm::inputs>,bm::slots> inputPeak{};
 std::atomic<bool> gateOpen{false};
 bm::Context context;
 std::array<bool,128> held{};
 std::array<unsigned,128> recency{};
 unsigned serial=0;
 int note=-1;
 bm::OutputGuard guard;
 uint32_t appliedReset=0;
 void publishLocked(){patch=bm::sanitize(patch);mailbox.publish(patch);revision.fetch_add(1,std::memory_order_release);}
 void chooseNote() noexcept {
  note=-1;unsigned newest=0;
  for(unsigned n=0;n<128;++n)if(held[n]&&(note<0||recency[n]>newest)){note=int(n);newest=recency[n];}
  if(note>=0)context.pitch=440*std::exp2((note-69)/12.0);
 }
 void midi(const uint8_t* d,int count) noexcept {
  if(count<3)return;auto command=d[0]&0xf0;unsigned n=d[1]&127;
  if(command==0x90 && d[2]){held[n]=true;recency[n]=++serial;context.velocity=double(d[2]&127)/127;chooseNote();}
  else if(command==0x80 || command==0x90){held[n]=false;chooseNote();}
  else if(command==0xb0&&(n==120||n==123)){held.fill(false);chooseNote();}
 }
public:
 Processor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)){mailbox.publish(patch);}
 const juce::String getName()const override{return "Broken Mathematics";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 0.1;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const juce::String getProgramName(int)override{return {};}
 void changeProgramName(int,const juce::String&)override{}
 bm::Patch snapshot()const {std::lock_guard lock(editMutex);return patch;}
 unsigned version()const noexcept{return revision.load(std::memory_order_acquire);}
 void beginGesture(){std::lock_guard lock(editMutex);gesture=true;gestureRecorded=false;}
 void endGesture(){std::lock_guard lock(editMutex);gesture=false;gestureRecorded=false;}
 template<class F> void edit(F f){std::lock_guard lock(editMutex);if(!gesture||!gestureRecorded){history.record(patch);gestureRecorded=true;}f(patch);publishLocked();}
 bool canUndo()const{std::lock_guard lock(editMutex);return history.canUndo();}
 bool canRedo()const{std::lock_guard lock(editMutex);return history.canRedo();}
 void undo(){std::lock_guard lock(editMutex);if(history.undo(patch))publishLocked();}
 void redo(){std::lock_guard lock(editMutex);if(history.redo(patch))publishLocked();}
 void mutatePatch(uint32_t seed){edit([seed](auto& p){p=bm::mutate(p,seed);});}
 void loadPreset(unsigned n){edit([n](auto& p){auto next=p.reset+1;p=bm::preset(n);p.reset=next;});}
 void loadExample(unsigned type){edit([type](auto& p){auto n=p.reset+1;p=bm::example(type);p.reset=n;});}
 float slotPeak(unsigned i)const noexcept{return rawPeak[i].load(std::memory_order_relaxed);}
 float slotSpan(unsigned i)const noexcept{return rawSpan[i].load(std::memory_order_relaxed);}
 bool slotBad(unsigned i)const noexcept{return rawBad[i].load(std::memory_order_relaxed);}
 float portPeak(unsigned i,unsigned j)const noexcept{return inputPeak[i][j].load(std::memory_order_relaxed);}
 bool isGateOpen()const noexcept{return gateOpen.load(std::memory_order_relaxed);}
 void resetGraph(){edit([](auto& p){++p.reset;});}
 bool isDrone()const noexcept{return drone.load();}
 void setDrone(bool on)noexcept{drone.store(on);}
 bool isPanic()const noexcept{return panic.load();}
 void setPanic(bool on)noexcept{panic.store(on);}
 float peak()const noexcept{return meter.load();}
 uint64_t events()const noexcept{return eventCount.load();}
 uint64_t slotEvents(unsigned i)const noexcept{return perSlot[i].load(std::memory_order_relaxed);}
 bm::ScopeBuffer::Frame scopeFrame()const noexcept{return scope.read();}
 bm::ScopeBuffer::Frame rawScopeFrame()const noexcept{return rawScope.read();}
 void setScopeSlot(unsigned i)noexcept{scopeSlot.store(std::min(i,bm::slots-1),std::memory_order_relaxed);}
 void prepareToPlay(double rate,int)override{
  context={};context.rate=std::isfinite(rate)&&rate>0?rate:48000;
  held.fill(false);recency.fill(0);serial=0;note=-1;guard.prepare(context.rate);
  auto p=snapshot();engine={};engine.apply(p);appliedReset=p.reset;
  meter.store(0);eventCount.store(0);
 }
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainInputChannelSet().isDisabled()&&l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& messages)override{
  juce::ScopedNoDenormals noDenormals;
  bm::Patch next;if(mailbox.consume(next)){if(next.reset!=appliedReset){guard.patchChanged();appliedReset=next.reset;}engine.apply(next);}
  auto it=messages.begin();auto end=messages.end();float blockPeak=0;
  const unsigned tap=scopeSlot.load(std::memory_order_relaxed);
  std::array<double,bm::slots> lo{},hi{},pk{};lo.fill(1e12);hi.fill(-1e12);
  std::array<bool,bm::slots> bad{};std::array<std::array<float,bm::inputs>,bm::slots> ip{};
  for(int i=0;i<buffer.getNumSamples();++i){
   while(it!=end&&(*it).samplePosition<=i){auto m=*it;midi(m.data,m.numBytes);++it;}
   bool muted=panic.load(std::memory_order_relaxed);
   context.gate=(note>=0||drone.load(std::memory_order_relaxed))?1:0;
   auto a=engine.render(context,muted);
   for(unsigned j=0;j<bm::slots;++j){double x=engine.value(j);if(std::isfinite(x)){x=std::clamp(x,-1e12,1e12);lo[j]=std::min(lo[j],x);hi[j]=std::max(hi[j],x);pk[j]=std::max(pk[j],std::abs(x));}else bad[j]=true;
    for(unsigned k=0;k<bm::inputs;++k){double v=engine.inputValue(j,k);ip[j][k]=std::max(ip[j][k],std::isfinite(v)?float(std::min(std::abs(v),1e12)):std::numeric_limits<float>::infinity());}}

   double g=guard.gain(context.gate>0,muted);
   scope.push(bm::OutputGuard::sample(a[0],g),bm::OutputGuard::sample(a[1],g));
   // Display transform only: never feeds raw signals to audio output.
   double raw=engine.value(tap);rawScope.push(std::isfinite(raw)?float(std::clamp(raw,-1.0,1.0)):0.f,float(engine.value(tap,1)));
   for(int c=0;c<buffer.getNumChannels();++c){
    float y=bm::OutputGuard::sample(a[unsigned(c)&1],g);
    buffer.setSample(c,i,y);blockPeak=std::max(blockPeak,std::abs(y));
   }
  }
  for(unsigned i=0;i<bm::slots;++i){perSlot[i].store(engine.slotEvents(i),std::memory_order_relaxed);rawPeak[i].store(float(pk[i]),std::memory_order_relaxed);rawSpan[i].store(float(std::max(0.0,hi[i]-lo[i])),std::memory_order_relaxed);rawBad[i].store(bad[i],std::memory_order_relaxed);for(unsigned j=0;j<bm::inputs;++j)inputPeak[i][j].store(ip[i][j],std::memory_order_relaxed);}
  gateOpen.store(context.gate>0,std::memory_order_relaxed);
  meter.store(blockPeak,std::memory_order_relaxed);eventCount.store(engine.events(),std::memory_order_relaxed);messages.clear();
 }
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 void getStateInformation(juce::MemoryBlock& b)override{
  auto p=snapshot();juce::XmlElement x("BrokenMathematics");x.setAttribute("schema",schema);
  x.setAttribute("left",int(p.left));x.setAttribute("right",int(p.right));x.setAttribute("master",p.master);
  // Drone and panic intentionally not restored: opening a session should not enable unattended audio.
  for(unsigned i=0;i<bm::slots;++i){auto* m=x.createNewChildElement("Module");m->setAttribute("slot",int(i));m->setAttribute("type",bm::registry[p.modules[i].type].id);m->setAttribute("policy",int(p.modules[i].policy));m->setAttribute("p",p.modules[i].params.p);m->setAttribute("q",p.modules[i].params.q);m->setAttribute("r",p.modules[i].params.r);m->setAttribute("s",p.modules[i].params.s);}
  for(unsigned i=0;i<bm::routeCount;++i)if(p.active(i)){auto* r=x.createNewChildElement("Route");r->setAttribute("index",int(i));r->setAttribute("gain",p.gains[i]);const auto& m=p.modulation[i];r->setAttribute("modSlot",int(m.slot));r->setAttribute("modPort",int(m.port));r->setAttribute("depth",m.depth);}
  copyXmlToBinary(x,b);
 }
 void setStateInformation(const void* data,int bytes)override{restorePatch(data,bytes,true);}
 bool restorePatch(const void* data,int bytes,bool host){
  if(bytes<=0||bytes>1024*1024)return false;
  auto x=getXmlFromBinary(data,bytes);if(!x||!x->hasTagName("BrokenMathematics"))return false;
  int fileSchema=x->getIntAttribute("schema");if(fileSchema<1||fileSchema>schema)return false;
  bm::Patch p;for(auto& m:p.modules)m=bm::make("constant");
  p.left=unsigned(x->getIntAttribute("left"));p.right=unsigned(x->getIntAttribute("right"));p.master=x->getDoubleAttribute("master",0.12);
  for(auto* child=x->getFirstChildElement();child;child=child->getNextElement()){
   if(child->hasTagName("Module")){int i=child->getIntAttribute("slot",-1);if(i<0||i>=int(bm::slots))continue;
    auto id=child->getStringAttribute("type").toStdString();if(id!=bm::registry[bm::kind(id)].id)return false;auto m=bm::make(id);m.policy=static_cast<bm::Policy>(child->getIntAttribute("policy"));m.params={child->getDoubleAttribute("p",m.params.p),child->getDoubleAttribute("q",m.params.q),child->getDoubleAttribute("r",m.params.r),child->getDoubleAttribute("s",m.params.s)};p.modules[unsigned(i)]=m;
   }else if(child->hasTagName("Route")){int i=child->getIntAttribute("index",-1);if(i>=0&&i<(fileSchema==1?256:int(bm::routeCount))){auto idx=fileSchema==1?bm::Patch::legacyIndex(unsigned(i)):unsigned(i);p.gains[idx]=child->getDoubleAttribute("gain");if(fileSchema>=3)p.modulation[idx]={unsigned(child->getIntAttribute("modSlot")),unsigned(child->getIntAttribute("modPort")),child->getDoubleAttribute("depth")};}}
  }
  if(host){drone.store(false);std::lock_guard lock(editMutex);history.clear();gesture=false;gestureRecorded=false;p.reset=patch.reset+1;patch=p;publishLocked();}
  else edit([&](auto& old){p.reset=old.reset+1;old=p;});return true;
 }
};
juce::AudioProcessorEditor* Processor::createEditor(){return new bm::LabEditor<Processor>(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}

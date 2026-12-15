#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.hpp"
#include <mutex>
#include <atomic>
#include <cstdint>

namespace {
constexpr int schema=1;
constexpr float ceiling=0.25f;
const std::array<const char*,6> policies{"Propagate","Zero","Hold","Saturate","Noise","Reset"};
class Processor final : public juce::AudioProcessor {
 bm::Engine engine;
 bm::Mailbox mailbox;
 mutable std::mutex editMutex; // UI/state producers only; never acquired in processBlock
 bm::Patch patch=bm::preset(0);
 std::atomic<unsigned> revision{0};
 std::atomic<bool> drone{false}, panic{false};
 std::atomic<float> meter{0};
 std::atomic<uint64_t> eventCount{0};
 bm::Context context;
 std::array<bool,128> held{};
 std::array<unsigned,128> recency{};
 unsigned serial=0;
 int note=-1;
 double fade=0, fadeStep=0, patchFade=0, patchStep=0;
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
 template<class F> void edit(F f){std::lock_guard lock(editMutex);f(patch);publishLocked();}
 void loadPreset(unsigned n){edit([n](auto& p){auto next=p.reset+1;p=bm::preset(n);p.reset=next;});}
 void resetGraph(){edit([](auto& p){++p.reset;});}
 bool isDrone()const noexcept{return drone.load();}
 void setDrone(bool on)noexcept{drone.store(on);}
 bool isPanic()const noexcept{return panic.load();}
 void setPanic(bool on)noexcept{panic.store(on);}
 float peak()const noexcept{return meter.load();}
 uint64_t events()const noexcept{return eventCount.load();}
 void prepareToPlay(double rate,int)override{
  context={};context.rate=std::isfinite(rate)&&rate>0?rate:48000;
  held.fill(false);recency.fill(0);serial=0;note=-1;fade=0;patchFade=0;
  fadeStep=1/(5*context.rate);patchStep=1/(0.25*context.rate);
  auto p=snapshot();engine={};engine.apply(p);appliedReset=p.reset;
  meter.store(0);eventCount.store(0);
 }
 void releaseResources()override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainInputChannelSet().isDisabled()&&l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& messages)override{
  juce::ScopedNoDenormals noDenormals;
  bm::Patch next;if(mailbox.consume(next)){if(next.reset!=appliedReset){patchFade=0;appliedReset=next.reset;}engine.apply(next);}
  auto it=messages.begin();auto end=messages.end();float blockPeak=0;
  for(int i=0;i<buffer.getNumSamples();++i){
   while(it!=end&&(*it).samplePosition<=i){auto m=*it;midi(m.data,m.numBytes);++it;}
   bool muted=panic.load(std::memory_order_relaxed);
   context.gate=(note>=0||drone.load(std::memory_order_relaxed))?1:0;
   auto a=engine.render(context,muted);
   if(muted)fade=0;
   // Final, independent startup/unmute fade and hard finite ceiling.
   double g=fade*patchFade;
   for(int c=0;c<buffer.getNumChannels();++c){
    double x=a[unsigned(c)&1]*g;
    float y=muted||!std::isfinite(x)?0:static_cast<float>(std::clamp(x,-double(ceiling),double(ceiling)));
    buffer.setSample(c,i,y);blockPeak=std::max(blockPeak,std::abs(y));
   }
   if(!muted)fade=std::min(1.0,fade+fadeStep);
   patchFade=std::min(1.0,patchFade+patchStep);
  }
  meter.store(blockPeak,std::memory_order_relaxed);eventCount.store(engine.events(),std::memory_order_relaxed);messages.clear();
 }
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 void getStateInformation(juce::MemoryBlock& b)override{
  auto p=snapshot();juce::XmlElement x("BrokenMathematics");x.setAttribute("schema",schema);
  x.setAttribute("left",int(p.left));x.setAttribute("right",int(p.right));x.setAttribute("master",p.master);
  // Drone and panic intentionally not restored: opening a session should not enable unattended audio.
  for(unsigned i=0;i<bm::slots;++i){auto* m=x.createNewChildElement("Module");m->setAttribute("slot",int(i));m->setAttribute("type",bm::registry[p.modules[i].type].id);m->setAttribute("policy",int(p.modules[i].policy));m->setAttribute("p",p.modules[i].params.p);m->setAttribute("q",p.modules[i].params.q);}
  for(unsigned i=0;i<bm::routeCount;++i)if(p.gains[i]!=0){auto* r=x.createNewChildElement("Route");r->setAttribute("index",int(i));r->setAttribute("gain",p.gains[i]);}
  copyXmlToBinary(x,b);
 }
 void setStateInformation(const void* data,int bytes)override{
  auto x=getXmlFromBinary(data,bytes);if(!x||!x->hasTagName("BrokenMathematics")||x->getIntAttribute("schema")!=schema)return;
  bm::Patch p;for(auto& m:p.modules)m=bm::make("constant");
  p.left=unsigned(x->getIntAttribute("left"));p.right=unsigned(x->getIntAttribute("right"));p.master=x->getDoubleAttribute("master",0.12);
  for(auto* child=x->getFirstChildElement();child;child=child->getNextElement()){
   if(child->hasTagName("Module")){int i=child->getIntAttribute("slot",-1);if(i<0||i>=int(bm::slots))continue;
    auto id=child->getStringAttribute("type").toStdString();auto m=bm::make(id);m.policy=static_cast<bm::Policy>(child->getIntAttribute("policy"));m.params={child->getDoubleAttribute("p"),child->getDoubleAttribute("q")};p.modules[unsigned(i)]=m;
   }else if(child->hasTagName("Route")){int i=child->getIntAttribute("index",-1);if(i>=0&&i<int(bm::routeCount))p.gains[unsigned(i)]=child->getDoubleAttribute("gain");}
  }
  drone.store(false);edit([&](auto& old){p.reset=old.reset+1;old=p;});
 }
};
class Editor final:public juce::AudioProcessorEditor,private juce::Timer {
 Processor& proc;
 struct Panel {juce::Label name;juce::ComboBox type,policy;juce::Slider p,q;juce::Label pl,ql;};
 std::array<Panel,bm::slots> panels;
 std::array<juce::Slider,bm::slots*bm::slots> matrix;
 std::array<juce::Label,bm::slots> rows,cols;
 juce::ComboBox presets,sourcePort,destPort,left,right;
 juce::ToggleButton drone{"Drone"},panic{"PANIC / MUTE"};
 juce::TextButton reset{"Reset DSP"};
 juce::Slider master;
 juce::Label title,monitor,legend,masterLabel,outLabel;
 unsigned seen=0;
 bool refreshing=false;
 static void setupSlider(juce::Slider& s,double lo,double hi,double step){s.setSliderStyle(juce::Slider::LinearHorizontal);s.setTextBoxStyle(juce::Slider::TextBoxRight,false,64,20);s.setRange(lo,hi,step);}
 unsigned fromPort()const{return unsigned(std::max(0,sourcePort.getSelectedId()-1));}
 unsigned toPort()const{return unsigned(std::max(0,destPort.getSelectedId()-1));}
 void refreshMatrix(const bm::Patch& p){for(unsigned t=0;t<bm::slots;++t)for(unsigned f=0;f<bm::slots;++f)matrix[t*bm::slots+f].setValue(p.gains[bm::Patch::index(f,fromPort(),t,toPort())],juce::dontSendNotification);}
 void refresh(){
  refreshing=true;auto p=proc.snapshot();
  for(unsigned i=0;i<bm::slots;++i){auto& a=panels[i];auto& m=p.modules[i];auto& d=bm::registry[m.type];
   a.type.setSelectedId(int(m.type)+1,juce::dontSendNotification);a.policy.setSelectedId(int(m.policy)+1,juce::dontSendNotification);
   a.pl.setText(d.p.name,juce::dontSendNotification);a.ql.setText(d.q.name,juce::dontSendNotification);
   a.p.setRange(d.p.min,d.p.max,0);a.q.setRange(d.q.min,d.q.max,0);a.p.setValue(m.params.p,juce::dontSendNotification);a.q.setValue(m.params.q,juce::dontSendNotification);
  }
  master.setValue(p.master,juce::dontSendNotification);left.setSelectedId(int(p.left)+1,juce::dontSendNotification);right.setSelectedId(int(p.right)+1,juce::dontSendNotification);
  refreshMatrix(p);seen=proc.version();refreshing=false;
 }
 void timerCallback()override{
  if(seen!=proc.version())refresh();
  drone.setToggleState(proc.isDrone(),juce::dontSendNotification);panic.setToggleState(proc.isPanic(),juce::dontSendNotification);
  monitor.setText("Peak "+juce::String(juce::Decibels::gainToDecibels(proc.peak(),-100.f),1)+" dBFS   |   Exceptions "+juce::String(static_cast<juce::int64>(proc.events())),juce::dontSendNotification);
 }
public:
 explicit Editor(Processor& p):AudioProcessorEditor(p),proc(p){
  auto add=[this](juce::Component& c){addAndMakeVisible(c);};
  for(auto* c:std::array<juce::Component*,15>{&title,&monitor,&legend,&masterLabel,&outLabel,&presets,&sourcePort,&destPort,&left,&right,&drone,&panic,&reset,&master,&panels[0].name})add(*c);
  title.setText("BROKEN MATHEMATICS  /  TEST LAB 0.2",juce::dontSendNotification);title.setFont(juce::Font(20.f,juce::Font::bold));
  legend.setText("Routing: columns = source slot, rows = destination slot. Signed gain; 0 = disconnected.",juce::dontSendNotification);
  masterLabel.setText("Master",juce::dontSendNotification);outLabel.setText("Output L / R",juce::dontSendNotification);
  for(unsigned i=0;i<bm::names.size();++i)presets.addItem(bm::names[i],int(i)+1);
  presets.setTextWhenNothingSelected("Load factory patch");presets.onChange=[this]{int n=presets.getSelectedId();if(n>0){proc.loadPreset(unsigned(n-1));refresh();presets.setSelectedId(0,juce::dontSendNotification);}};
  sourcePort.addItem("Signal output",1);sourcePort.addItem("Exception output",2);destPort.addItem("Input A",1);destPort.addItem("Input B",2);
  sourcePort.setSelectedId(1);destPort.setSelectedId(1);sourcePort.onChange=destPort.onChange=[this]{refresh();};
  for(unsigned i=0;i<bm::slots;++i){
   auto& a=panels[i];for(auto* c:std::array<juce::Component*,7>{&a.name,&a.type,&a.policy,&a.p,&a.q,&a.pl,&a.ql})add(*c);
   a.name.setText(juce::String(int(i+1)),juce::dontSendNotification);
   for(unsigned k=0;k<bm::registry.size();++k)a.type.addItem(bm::registry[k].name,int(k)+1);
   for(unsigned k=0;k<policies.size();++k)a.policy.addItem(policies[k],int(k)+1);
   setupSlider(a.p,0,1,0);setupSlider(a.q,0,1,0);
   a.type.onChange=[this,i]{if(!refreshing){int k=panels[i].type.getSelectedId()-1;if(k>=0){proc.edit([&](auto& p){p.modules[i]=bm::make(bm::registry[unsigned(k)].id);});refresh();}}};
   a.policy.onChange=[this,i]{if(!refreshing)proc.edit([&](auto& p){p.modules[i].policy=static_cast<bm::Policy>(std::max(0,panels[i].policy.getSelectedId()-1));});};
   a.p.onValueChange=[this,i]{if(!refreshing)proc.edit([&](auto& p){p.modules[i].params.p=panels[i].p.getValue();});};
   a.q.onValueChange=[this,i]{if(!refreshing)proc.edit([&](auto& p){p.modules[i].params.q=panels[i].q.getValue();});};
   add(rows[i]);add(cols[i]);rows[i].setText(juce::String(int(i+1)),juce::dontSendNotification);cols[i].setText(juce::String(int(i+1)),juce::dontSendNotification);cols[i].setJustificationType(juce::Justification::centred);
   left.addItem(juce::String(int(i+1)),int(i)+1);right.addItem(juce::String(int(i+1)),int(i)+1);
  }
  for(unsigned t=0;t<bm::slots;++t)for(unsigned f=0;f<bm::slots;++f){
   auto& s=matrix[t*bm::slots+f];add(s);s.setSliderStyle(juce::Slider::LinearHorizontal);s.setTextBoxStyle(juce::Slider::TextBoxAbove,false,55,18);s.setRange(-8,8,0.01);s.setDoubleClickReturnValue(true,0);
   s.onValueChange=[this,t,f]{if(!refreshing)proc.edit([&](auto& p){p.connect(f,fromPort(),t,toPort(),matrix[t*bm::slots+f].getValue());});};
  }
  setupSlider(master,0,0.5,0.001);master.onValueChange=[this]{if(!refreshing)proc.edit([&](auto& p){p.master=master.getValue();});};
  left.onChange=[this]{if(!refreshing)proc.edit([&](auto& p){p.left=unsigned(std::max(0,left.getSelectedId()-1));});};
  right.onChange=[this]{if(!refreshing)proc.edit([&](auto& p){p.right=unsigned(std::max(0,right.getSelectedId()-1));});};
  drone.onClick=[this]{proc.setDrone(drone.getToggleState());};panic.onClick=[this]{proc.setPanic(panic.getToggleState());};reset.onClick=[this]{proc.resetGraph();};
  refresh();setSize(1060,790);startTimerHz(15);
 }
 void paint(juce::Graphics& g)override{g.fillAll(juce::Colour(0xff171b21));}
 void resized()override{
  auto a=getLocalBounds().reduced(12);auto bar=a.removeFromTop(34);title.setBounds(bar.removeFromLeft(470));monitor.setBounds(bar);
  bar=a.removeFromTop(32);presets.setBounds(bar.removeFromLeft(230).reduced(2));drone.setBounds(bar.removeFromLeft(85));panic.setBounds(bar.removeFromLeft(145));reset.setBounds(bar.removeFromLeft(100).reduced(2));masterLabel.setBounds(bar.removeFromLeft(55));master.setBounds(bar.removeFromLeft(170));
  for(auto& p:panels){bar=a.removeFromTop(30);p.name.setBounds(bar.removeFromLeft(28));p.type.setBounds(bar.removeFromLeft(175).reduced(2));p.policy.setBounds(bar.removeFromLeft(120).reduced(2));p.pl.setBounds(bar.removeFromLeft(110));p.p.setBounds(bar.removeFromLeft(180).reduced(2));p.ql.setBounds(bar.removeFromLeft(110));p.q.setBounds(bar.reduced(2));}
  bar=a.removeFromTop(32);sourcePort.setBounds(bar.removeFromLeft(180).reduced(2));destPort.setBounds(bar.removeFromLeft(130).reduced(2));outLabel.setBounds(bar.removeFromLeft(100));left.setBounds(bar.removeFromLeft(60).reduced(2));right.setBounds(bar.removeFromLeft(60).reduced(2));legend.setBounds(a.removeFromTop(25));
  auto header=a.removeFromTop(22);header.removeFromLeft(30);int w=header.getWidth()/int(bm::slots);
  for(auto& c:cols)c.setBounds(header.removeFromLeft(w));
  for(unsigned t=0;t<bm::slots;++t){bar=a.removeFromTop(44);rows[t].setBounds(bar.removeFromLeft(30));for(unsigned f=0;f<bm::slots;++f)matrix[t*bm::slots+f].setBounds(bar.removeFromLeft(w).reduced(4,1));}
 }
};
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}

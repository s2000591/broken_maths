#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.hpp"
#include "Telemetry.hpp"
#include "GraphView.hpp"
#include <memory>
namespace bm {
class ScopeView final:public juce::Component{
public:
 ScopeBuffer::Frame frame{};
 bool raw=false;
 void paint(juce::Graphics& g)override{
  auto b=getLocalBounds().toFloat();
  g.setColour(juce::Colour(0xff202932));g.fillRoundedRectangle(b,5);
  g.setColour(juce::Colour(0xffd5e0e5));g.setFont(12.f);
  g.drawText(raw?"03  /  INTERNAL TAP    signal teal / exception amber    display +/-1":"03  /  POST-SAFETY STEREO SCOPE     L teal / R amber     scale +/-0.25",getLocalBounds().removeFromTop(20).reduced(8,0),juce::Justification::centredLeft);
  auto plot=b.reduced(8);plot.removeFromTop(17);
  g.setColour(juce::Colour(0xff42515b));g.drawHorizontalLine(int(plot.getCentreY()),plot.getX(),plot.getRight());
  for(unsigned ch=0;ch<2;++ch){
   juce::Path line;for(unsigned i=0;i<ScopeBuffer::length;++i){float x=plot.getX()+plot.getWidth()*float(i)/float(ScopeBuffer::length-1);float y=plot.getCentreY()-std::clamp(frame[ch][i]/(raw?1.f:0.25f),-1.f,1.f)*plot.getHeight()*0.5f;if(i==0)line.startNewSubPath(x,y);else line.lineTo(x,y);}
   g.setColour(ch?juce::Colour(0xffdf9865).withAlpha(0.75f):juce::Colour(0xff63c2b5));g.strokePath(line,juce::PathStrokeType(1.f));
  }
 }
};
template<class Processor> class LabEditor final:public juce::AudioProcessorEditor,private juce::Timer {
 Processor& proc;
 struct Panel {juce::TextButton help{"?"};juce::Label name,diag;juce::ComboBox type,policy;juce::Slider p,q;juce::Label pl,ql;};
 std::array<Panel,bm::slots> panels;
 std::array<juce::Rectangle<int>,bm::slots> cards{};
 static constexpr std::array<const char*,6> policies{"Propagate","Zero","Hold","Saturate","Noise","Reset"};
 std::array<juce::Slider,bm::slots*bm::slots> matrix;
 std::array<juce::Label,bm::slots> rows,cols;
 juce::ComboBox presets,sourcePort,destPort,left,right,paramPage,scopeSelect;
 juce::ToggleButton drone{"Drone"},panic{"PANIC / MUTE"};
 juce::TextButton reset{"Reset DSP"},save{"Save patch"},load{"Open patch"},clear{"Clear page"},undo{"Undo"},redo{"Redo"},mutate{"Mutate"};
 juce::TextEditor routesView,guideView;
 GraphView graph;
 juce::TextButton graphToggle{"Graph"},exampleButton{"Load example"};
 juce::ComboBox guideSlot;
 juce::ToggleButton focusRoutes{"Focus routes"};
 Patch shownPatch{};Analysis relevance{};
 bool graphMode=false;
 juce::ComboBox inspectFrom,inspectTo,modSource;
 juce::Slider modDepth;
 juce::Label modTitle;
 juce::TextButton removeRoute{"Disconnect"};
 juce::Label patchName,section1,section2;
 std::unique_ptr<juce::FileChooser> chooser;
 ScopeView scope;
 juce::Slider master;
 juce::Label title,monitor,legend,masterLabel,outLabel;
 unsigned seen=0;
 bool refreshing=false;
 static void setupSlider(juce::Slider& s,double lo,double hi,double step){s.setSliderStyle(juce::Slider::LinearHorizontal);s.setTextBoxStyle(juce::Slider::TextBoxRight,false,64,20);s.setRange(lo,hi,step);}
 unsigned selectedSlot()const{return unsigned(std::max(0,guideSlot.getSelectedId()-1));}
 void showGraph(bool on){graphMode=on;graphToggle.setButtonText(on?"Matrix":"Graph");resized();repaint();}
 void inspect(unsigned i){guideSlot.setSelectedId(int(i)+1,juce::dontSendNotification);graph.selected=i;scopeSelect.setSelectedId(int(i)+2,juce::dontSendNotification);proc.setScopeSlot(i);showGraph(true);refresh();}
 void updateGuide(){
  unsigned i=selectedSlot();auto type=shownPatch.modules[i].type;const auto& d=registry[type];
  juce::String s=juce::String(d.name)+" / "+guide(type).category+"\n"+guide(type).description+"\n";
  s+=relevance.reachable[i]?"Potential path to output.":"No effective route to output.";
  s+="   Peak "+juce::String(proc.slotPeak(i),3)+" / span "+juce::String(proc.slotSpan(i),3);
  if(proc.slotBad(i))s+=" / NaN or Inf";
  else if(proc.slotPeak(i)<1e-7f)s+=" / zero in last block";
  else if(proc.slotSpan(i)<1e-6f)s+=" / nearly static in last block";
  s+="\n";
  for(unsigned k=0;k<inputs;++k)if(usesInput(type,k)){s+=juce::String::charToString(juce::juce_wchar('A'+k))+" "+portName(type,k)+": "+juce::String(int(relevance.incoming[i][k]))+" route(s), peak "+juce::String(proc.portPeak(i,k),3)+"   ";}
  if(guideView.getText()!=s)guideView.setText(s,false);
 }
 unsigned pageBase()const{return paramPage.getSelectedId()==2?2u:0u;}
 void bindGesture(juce::Slider& s){s.onDragStart=[this]{proc.beginGesture();};s.onDragEnd=[this]{proc.endGesture();};}
 unsigned selectedRoute()const{return bm::Patch::index(unsigned(std::max(0,inspectFrom.getSelectedId()-1)),fromPort(),unsigned(std::max(0,inspectTo.getSelectedId()-1)),toPort());}
 void refreshMod(const bm::Patch& p){auto i=selectedRoute();auto m=p.modulation[i];bool enabled=toPort()<bm::registry[p.modules[unsigned(std::max(0,inspectTo.getSelectedId()-1))].type].inputCount;modSource.setEnabled(enabled);modDepth.setEnabled(enabled&&modSource.getSelectedId()>1);removeRoute.setEnabled(enabled);modSource.setSelectedId(m.depth==0?1:int(2+m.slot*2+m.port),juce::dontSendNotification);modDepth.setValue(m.depth,juce::dontSendNotification);modDepth.setEnabled(enabled&&m.depth!=0);}
 unsigned fromPort()const{return unsigned(std::max(0,sourcePort.getSelectedId()-1));}
 unsigned toPort()const{return unsigned(std::max(0,destPort.getSelectedId()-1));}
 void refreshMatrix(const bm::Patch& p){
  unsigned active=0;
  for(unsigned t=0;t<bm::slots;++t)for(unsigned f=0;f<bm::slots;++f){
   auto& cell=matrix[t*bm::slots+f];double g=p.gains[bm::Patch::index(f,fromPort(),t,toPort())];
   auto idx=bm::Patch::index(f,fromPort(),t,toPort());active+=p.active(idx);cell.setValue(g,juce::dontSendNotification);
   cell.setColour(juce::Slider::trackColourId,p.modulation[idx].depth!=0?juce::Colour(0xffb49be2):g==0?juce::Colour(0xff303840):g<0?juce::Colour(0xffdf9865):juce::Colour(0xff63c2b5));
   auto from=juce::String(bm::registry[p.modules[f].type].name);
   const auto& d=bm::registry[p.modules[t].type];
   cell.setEnabled(toPort()<d.inputCount&&usesInput(p.modules[t].type,toPort()));
   cell.setAlpha(!focusRoutes.getToggleState()?1.f:relevance.relevant[idx]?1.f:p.active(idx)?0.55f:0.22f);
   cell.setColour(juce::Slider::textBoxBackgroundColourId,relevance.relevant[idx]?juce::Colour(0xff354b46):juce::Colour(0xff202932));
   cell.setTooltip(from+" "+(fromPort()==0?"Signal":"Exception")+" -> "+d.name+" / "+portName(p.modules[t].type,toPort())+(relevance.relevant[idx]?" [output path]":" [not on output path]")+(p.modulation[idx].depth!=0?" [MOD]":""));
  }
  legend.setText("Columns: source  /  rows: target   |   "+juce::String(int(active))+" active on this page",juce::dontSendNotification);
 }
 void refresh(){
  refreshing=true;auto p=proc.snapshot();shownPatch=p;relevance=analyze(p);graph.patch=p;graph.analysis=relevance;graph.selected=selectedSlot();graph.repaint();
  for(unsigned i=0;i<bm::slots;++i){auto& a=panels[i];auto& m=p.modules[i];auto& d=bm::registry[m.type];
   a.type.setSelectedId(int(m.type)+1,juce::dontSendNotification);a.policy.setSelectedId(int(m.policy)+1,juce::dontSendNotification);
   unsigned b=pageBase();auto dp=d.parameter(b),dq=d.parameter(b+1);
   a.pl.setText(dp.name,juce::dontSendNotification);a.ql.setText(dq.name,juce::dontSendNotification);
   a.p.setEnabled(d.hasParameter(b));a.q.setEnabled(d.hasParameter(b+1));
   juce::String tip;for(unsigned j=0;j<d.inputCount;++j)if(usesInput(m.type,j))tip+=juce::String(char('A'+j))+": "+portName(m.type,j)+"  ";
   a.type.setTooltip(juce::String(guide(m.type).description)+"\n"+tip);a.help.setTooltip(guide(m.type).description);a.name.setText("SLOT "+juce::String(int(i+1))+(p.left==i?" L":"")+(p.right==i?" R":""),juce::dontSendNotification);
   a.p.setAlpha(relevance.reachable[i]?1.f:0.48f);a.q.setAlpha(relevance.reachable[i]?1.f:0.48f);a.policy.setAlpha(relevance.reachable[i]?1.f:0.48f);
   a.p.setRange(dp.min,dp.max,0);a.q.setRange(dq.min,dq.max,0);a.p.setValue(m.params.at(b),juce::dontSendNotification);a.q.setValue(m.params.at(b+1),juce::dontSendNotification);
  }
  master.setValue(p.master,juce::dontSendNotification);left.setSelectedId(int(p.left)+1,juce::dontSendNotification);right.setSelectedId(int(p.right)+1,juce::dontSendNotification);
  refreshMatrix(p);refreshMod(p);
  juce::String list;
  for(unsigned t=0;t<bm::slots;++t)for(unsigned i=0;i<bm::inputs;++i)for(unsigned f=0;f<bm::slots;++f)for(unsigned o=0;o<bm::outputs;++o){
   auto idx=bm::Patch::index(f,o,t,i);double g=p.gains[idx];if(!p.active(idx))continue;auto m=p.modulation[idx];
   list+=juce::String(int(f+1))+" "+bm::registry[p.modules[f].type].name+(o?" [EX]":"")+" -> "+juce::String(int(t+1))+" "+bm::registry[p.modules[t].type].name+" / "+portName(p.modules[t].type,i)+(relevance.relevant[idx]?"  ":" [OFF PATH]  ")+juce::String(g,2);if(m.depth!=0)list+="  MOD "+juce::String(int(m.slot+1))+(m.port?" EX":" SIG")+" x "+juce::String(m.depth,2);list+="\n";
  }
  if(list.isEmpty())list="No active routes";
  if(routesView.getText()!=list)routesView.setText(list,false);
  undo.setEnabled(proc.canUndo());redo.setEnabled(proc.canRedo());
  seen=proc.version();refreshing=false;updateGuide();
 }
 void timerCallback()override{
  if(seen!=proc.version())refresh();
  drone.setToggleState(proc.isDrone(),juce::dontSendNotification);panic.setToggleState(proc.isPanic(),juce::dontSendNotification);
  for(unsigned i=0;i<bm::slots;++i){auto pk=proc.slotPeak(i);auto bad=proc.slotBad(i);graph.peaks[i]=pk;graph.faults[i]=bad;
   auto status=bad?juce::String("FAULT"):!relevance.reachable[i]?juce::String("OFF PATH"):pk<1e-7f?juce::String("ZERO"):proc.slotSpan(i)<1e-6f?juce::String("STATIC"):juce::String("LIVE");
   panels[i].diag.setText(status,juce::dontSendNotification);panels[i].diag.setColour(juce::Label::textColourId,bad?juce::Colour(0xffef9c64):status=="LIVE"?juce::Colour(0xff63c2b5):juce::Colour(0xffa0a9af));}
  if(graphMode){graph.repaint();updateGuide();}
  scope.raw=scopeSelect.getSelectedId()>1;scope.frame=scope.raw?proc.rawScopeFrame():proc.scopeFrame();scope.repaint();
  monitor.setText((proc.isPanic()?juce::String("MUTED | "):!proc.isGateOpen()?juce::String("NO GATE | "):shownPatch.master==0?juce::String("MASTER 0 | "):juce::String())+"Peak "+juce::String(juce::Decibels::gainToDecibels(proc.peak(),-100.f),1)+" dBFS   |   Exceptions "+juce::String(static_cast<juce::int64>(proc.events())),juce::dontSendNotification);
 }
 void chooseFile(bool writing){
  if(chooser)return;
  auto folder=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
  chooser=std::make_unique<juce::FileChooser>(writing?"Save Broken Mathematics patch":"Open Broken Mathematics patch",writing?folder.getChildFile("New patch.bmpatch"):folder,"*.bmpatch");
  juce::Component::SafePointer<LabEditor> self(this);
  chooser->launchAsync(juce::FileBrowserComponent::canSelectFiles|(writing?juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting:juce::FileBrowserComponent::openMode),[self,writing](const juce::FileChooser& fc){
   if(!self)return;
   auto file=fc.getResult();if(file!=juce::File{}){
    bool ok=false;
    if(writing){juce::MemoryBlock b;self->proc.getStateInformation(b);file=file.withFileExtension(".bmpatch");ok=file.replaceWithData(b.getData(),b.getSize());}
    else if(file.getSize()>0&&file.getSize()<=1024*1024){juce::MemoryBlock b;if(file.loadFileAsData(b))ok=self->proc.restorePatch(b.getData(),int(b.getSize()),false);}
    self->patchName.setText(ok?file.getFileNameWithoutExtension():juce::String("Patch file error"),juce::dontSendNotification);
    if(ok&&!writing)self->refresh();
   }
   juce::MessageManager::callAsync([self]{if(self)self->chooser.reset();});
  });
 }
public:
 explicit LabEditor(Processor& p):AudioProcessorEditor(p),proc(p){
  auto add=[this](juce::Component& c){addAndMakeVisible(c);};
  for(auto* c:std::array<juce::Component*,39>{&title,&monitor,&legend,&masterLabel,&outLabel,&presets,&sourcePort,&destPort,&left,&right,&drone,&panic,&reset,&master,&save,&load,&clear,&patchName,&section1,&section2,&scope,&paramPage,&scopeSelect,&undo,&redo,&mutate,&routesView,&inspectFrom,&inspectTo,&modSource,&modDepth,&modTitle,&removeRoute,&graph,&guideView,&graphToggle,&exampleButton,&guideSlot,&focusRoutes})add(*c);
  guideView.setMultiLine(true);guideView.setReadOnly(true);guideView.setScrollbarsShown(true);guideView.setFont(juce::Font(13.f));
  for(unsigned i=0;i<slots;++i)guideSlot.addItem("Inspect "+juce::String(int(i+1)),int(i)+1);guideSlot.setSelectedId(1);guideSlot.onChange=[this]{inspect(selectedSlot());};
  graph.onSelect=[this](unsigned i){inspect(i);};graphToggle.onClick=[this]{showGraph(!graphMode);};
  focusRoutes.setToggleState(true,juce::dontSendNotification);focusRoutes.onClick=[this]{refresh();};
  exampleButton.setTooltip("Replace entire patch with a wiring example for selected module. Undo restores previous patch.");
  exampleButton.onClick=[this]{auto type=proc.snapshot().modules[selectedSlot()].type;proc.loadExample(type);patchName.setText("Module example",juce::dontSendNotification);inspect(5);};
  setColour(juce::Label::textColourId,juce::Colour(0xffd5e0e5));
  panic.setColour(juce::ToggleButton::textColourId,juce::Colour(0xffffad83));
  section1.setText("01  /  MODULE BANK",juce::dontSendNotification);section2.setText("02  /  ROUTING MATRIX",juce::dontSendNotification);
  patchName.setText("Current patch",juce::dontSendNotification);
  modTitle.setText("ROUTE MOD / selected matrix page",juce::dontSendNotification);
  modSource.addItem("No modulation",1);
  for(unsigned i=0;i<bm::slots;++i){inspectFrom.addItem("From "+juce::String(int(i+1)),int(i)+1);inspectTo.addItem("To "+juce::String(int(i+1)),int(i)+1);modSource.addItem("Slot "+juce::String(int(i+1))+" signal",int(2+i*2));modSource.addItem("Slot "+juce::String(int(i+1))+" EX",int(3+i*2));}
  inspectFrom.setSelectedId(1);inspectTo.setSelectedId(1);modSource.setSelectedId(1);
  inspectFrom.onChange=inspectTo.onChange=[this]{refresh();};
  setupSlider(modDepth,-8,8,0.01);bindGesture(modDepth);
  modDepth.setTooltip("Effective gain = base + depth x previous sample of mod source. Zero disables modulation.");
  modSource.onChange=[this]{if(refreshing)return;int n=modSource.getSelectedId()-2;auto idx=selectedRoute();proc.edit([&](auto& p){if(n<0)p.modulation[idx]={};else {auto& m=p.modulation[idx];m.slot=unsigned(n/2);m.port=unsigned(n%2);if(m.depth==0)m.depth=0.25;}});refresh();};
  modDepth.onValueChange=[this]{if(refreshing)return;int n=modSource.getSelectedId()-2;if(n<0)return;auto idx=selectedRoute();proc.edit([&](auto& p){p.modulation[idx]={unsigned(n/2),unsigned(n%2),modDepth.getValue()};});};
  removeRoute.onClick=[this]{auto idx=selectedRoute();proc.edit([&](auto& p){p.gains[idx]=0;p.modulation[idx]={};});refresh();};
  save.onClick=[this]{chooseFile(true);};load.onClick=[this]{chooseFile(false);};
  undo.onClick=[this]{proc.undo();patchName.setText("Edited patch",juce::dontSendNotification);refresh();};
  redo.onClick=[this]{proc.redo();patchName.setText("Edited patch",juce::dontSendNotification);refresh();};
  mutate.onClick=[this]{proc.mutatePatch(uint32_t(juce::Random::getSystemRandom().nextInt()));patchName.setText("Mutated patch",juce::dontSendNotification);refresh();};
  mutate.setTooltip("Small parameter and existing-route gain variations; Undo restores the previous patch.");
  paramPage.addItem("Params 1-2",1);paramPage.addItem("Params 3-4",2);paramPage.setSelectedId(1);paramPage.onChange=[this]{refresh();};
  scopeSelect.addItem("Output L/R",1);for(unsigned i=0;i<bm::slots;++i)scopeSelect.addItem("Slot "+juce::String(int(i+1)),int(i)+2);
  scopeSelect.setSelectedId(1);scopeSelect.onChange=[this]{if(scopeSelect.getSelectedId()>1)proc.setScopeSlot(unsigned(scopeSelect.getSelectedId()-2));};
  routesView.setMultiLine(true);routesView.setReadOnly(true);routesView.setScrollbarsShown(true);routesView.setFont(juce::Font(12.f));
  clear.onClick=[this]{proc.edit([&](auto& p){for(unsigned t=0;t<bm::slots;++t)for(unsigned f=0;f<bm::slots;++f)p.disconnect(f,fromPort(),t,toPort());});refresh();};
  title.setText("BROKEN MATHEMATICS  /  LAB 0.6",juce::dontSendNotification);title.setFont(juce::Font(20.f,juce::Font::bold));
  legend.setText("Routing: columns = source slot, rows = destination slot. Signed gain; 0 = disconnected.",juce::dontSendNotification);
  masterLabel.setText("Master",juce::dontSendNotification);outLabel.setText("Output L / R",juce::dontSendNotification);
  for(unsigned i=0;i<bm::names.size();++i)presets.addItem(bm::names[i],int(i)+1);
  presets.setTextWhenNothingSelected("Load factory patch");presets.onChange=[this]{int n=presets.getSelectedId();if(n>0){proc.loadPreset(unsigned(n-1));patchName.setText(bm::names[unsigned(n-1)],juce::dontSendNotification);refresh();presets.setSelectedId(0,juce::dontSendNotification);}};
  sourcePort.addItem("Signal output",1);sourcePort.addItem("Exception output",2);destPort.addItem("Input A",1);destPort.addItem("Input B",2);destPort.addItem("Input C",3);destPort.addItem("Input D",4);
  sourcePort.setSelectedId(1);destPort.setSelectedId(1);sourcePort.onChange=destPort.onChange=[this]{refresh();};
  for(unsigned i=0;i<bm::slots;++i){
   auto& a=panels[i];for(auto* c:std::array<juce::Component*,9>{&a.name,&a.type,&a.policy,&a.p,&a.q,&a.pl,&a.ql,&a.diag,&a.help})add(*c);
   a.name.setText("SLOT "+juce::String(int(i+1)),juce::dontSendNotification);a.name.setColour(juce::Label::textColourId,juce::Colour(0xff8fd8cc));a.diag.setColour(juce::Label::textColourId,juce::Colour(0xffef9c64));a.diag.setJustificationType(juce::Justification::centredRight);
   a.help.onClick=[this,i]{inspect(i);};
   for(auto cat:{"Source","Math","Chaos","Logic","Bits"}){a.type.addSectionHeading(cat);for(unsigned k=0;k<registry.size();++k)if(std::string_view(guide(k).category)==cat)a.type.addItem(registry[k].name,int(k)+1);}
   for(unsigned k=0;k<policies.size();++k)a.policy.addItem(policies[k],int(k)+1);
   setupSlider(a.p,0,1,0);setupSlider(a.q,0,1,0);bindGesture(a.p);bindGesture(a.q);
   a.type.onChange=[this,i]{if(!refreshing){int k=panels[i].type.getSelectedId()-1;if(k>=0){proc.edit([&](auto& p){p.modules[i]=bm::make(bm::registry[unsigned(k)].id);++p.reset;});inspect(i);}}};
   a.policy.onChange=[this,i]{if(!refreshing)proc.edit([&](auto& p){p.modules[i].policy=static_cast<bm::Policy>(std::max(0,panels[i].policy.getSelectedId()-1));});};
   a.p.onValueChange=[this,i]{if(!refreshing)proc.edit([&](auto& p){p.modules[i].params.at(pageBase())=panels[i].p.getValue();});};
   a.q.onValueChange=[this,i]{if(!refreshing)proc.edit([&](auto& p){p.modules[i].params.at(pageBase()+1)=panels[i].q.getValue();});};
   add(rows[i]);add(cols[i]);rows[i].setText(juce::String(int(i+1)),juce::dontSendNotification);cols[i].setText(juce::String(int(i+1)),juce::dontSendNotification);cols[i].setJustificationType(juce::Justification::centred);
   left.addItem(juce::String(int(i+1)),int(i)+1);right.addItem(juce::String(int(i+1)),int(i)+1);
  }
  for(unsigned t=0;t<bm::slots;++t)for(unsigned f=0;f<bm::slots;++f){
   auto& s=matrix[t*bm::slots+f];add(s);s.setSliderStyle(juce::Slider::LinearHorizontal);s.setTextBoxStyle(juce::Slider::TextBoxAbove,false,55,18);s.setRange(-8,8,0.01);s.setDoubleClickReturnValue(true,0);bindGesture(s);
   s.onValueChange=[this,t,f]{if(!refreshing){inspectFrom.setSelectedId(int(f)+1,juce::dontSendNotification);inspectTo.setSelectedId(int(t)+1,juce::dontSendNotification);proc.edit([&](auto& p){p.connect(f,fromPort(),t,toPort(),matrix[t*bm::slots+f].getValue());});}};
  }
  setupSlider(master,0,0.5,0.001);bindGesture(master);master.onValueChange=[this]{if(!refreshing)proc.edit([&](auto& p){p.master=master.getValue();});};
  left.onChange=[this]{if(!refreshing)proc.edit([&](auto& p){p.left=unsigned(std::max(0,left.getSelectedId()-1));});};
  right.onChange=[this]{if(!refreshing)proc.edit([&](auto& p){p.right=unsigned(std::max(0,right.getSelectedId()-1));});};
  drone.onClick=[this]{proc.setDrone(drone.getToggleState());};panic.onClick=[this]{proc.setPanic(panic.getToggleState());};reset.onClick=[this]{proc.resetGraph();};
  refresh();setResizable(true,true);setResizeLimits(1180,800,1600,1100);setSize(1240,850);startTimerHz(25);
 }
 void paint(juce::Graphics& g)override{
  g.fillAll(juce::Colour(0xff10151b));
  for(auto b:cards){g.setColour(juce::Colour(0xff202932));g.fillRoundedRectangle(b.toFloat(),5);g.setColour(juce::Colour(0xff37444e));g.drawRoundedRectangle(b.toFloat(),5,1);}
 }
 void resized()override{
  auto a=getLocalBounds().reduced(12);auto bar=a.removeFromTop(34);
  title.setBounds(bar.removeFromLeft(390));undo.setBounds(bar.removeFromLeft(60).reduced(2));redo.setBounds(bar.removeFromLeft(60).reduced(2));mutate.setBounds(bar.removeFromLeft(85).reduced(2));monitor.setBounds(bar);
  bar=a.removeFromTop(32);presets.setBounds(bar.removeFromLeft(200).reduced(2));load.setBounds(bar.removeFromLeft(90).reduced(2));save.setBounds(bar.removeFromLeft(90).reduced(2));patchName.setBounds(bar.removeFromLeft(170));
  drone.setBounds(bar.removeFromLeft(80));panic.setBounds(bar.removeFromLeft(135));reset.setBounds(bar.removeFromLeft(100).reduced(2));masterLabel.setBounds(bar.removeFromLeft(50));master.setBounds(bar.reduced(2));
  a.removeFromTop(6);auto bottom=a.removeFromBottom(115);auto rt=bottom.removeFromRight(bottom.getWidth()*36/100);routesView.setBounds(rt.reduced(3));auto sc=bottom.removeFromLeft(115);scopeSelect.setBounds(sc.removeFromTop(28).reduced(2));scope.setBounds(bottom.reduced(2));
  a.removeFromBottom(5);auto bank=a.removeFromLeft(a.getWidth()*46/100);a.removeFromLeft(12);
  auto bankHead=bank.removeFromTop(25);paramPage.setBounds(bankHead.removeFromRight(112).reduced(1));section1.setBounds(bankHead);auto rightHead=a.removeFromTop(25);graphToggle.setBounds(rightHead.removeFromRight(76).reduced(1));focusRoutes.setBounds(rightHead.removeFromRight(125));section2.setBounds(rightHead);
  int h=bank.getHeight()/4;
  for(unsigned i=0;i<bm::slots;++i){
   int w=bank.getWidth()/2;auto b=juce::Rectangle<int>(bank.getX()+int(i%2)*w,bank.getY()+int(i/2)*h,w,h).reduced(3);cards[i]=b;auto inner=b.reduced(7);auto& p=panels[i];
   auto top=inner.removeFromTop(19);p.help.setBounds(top.removeFromRight(21));p.name.setBounds(top.removeFromLeft(100));p.diag.setBounds(top);
   auto row=inner.removeFromTop(25);p.type.setBounds(row.removeFromLeft(row.getWidth()*60/100).reduced(1));p.policy.setBounds(row.reduced(1));
   row=inner.removeFromTop(24);p.pl.setBounds(row.removeFromLeft(94));p.p.setBounds(row);
   row=inner.removeFromTop(24);p.ql.setBounds(row.removeFromLeft(94));p.q.setBounds(row);
  }
  bar=a.removeFromTop(30);sourcePort.setBounds(bar.removeFromLeft(140).reduced(2));destPort.setBounds(bar.removeFromLeft(105).reduced(2));clear.setBounds(bar.removeFromLeft(85).reduced(2));outLabel.setBounds(bar.removeFromLeft(85));left.setBounds(bar.removeFromLeft(45).reduced(2));right.setBounds(bar.removeFromLeft(45).reduced(2));
  auto graphArea=a;modTitle.setBounds(a.removeFromTop(21));auto mb=a.removeFromTop(29);inspectFrom.setBounds(mb.removeFromLeft(75).reduced(1));inspectTo.setBounds(mb.removeFromLeft(75).reduced(1));modSource.setBounds(mb.removeFromLeft(135).reduced(1));removeRoute.setBounds(mb.removeFromRight(85).reduced(1));modDepth.setBounds(mb.reduced(2));
  legend.setBounds(a.removeFromTop(23));auto header=a.removeFromTop(20);header.removeFromLeft(24);int w=header.getWidth()/int(bm::slots);
  for(auto& c:cols)c.setBounds(header.removeFromLeft(w));
  int rh=a.getHeight()/int(bm::slots);
  for(unsigned t=0;t<bm::slots;++t){bar=a.removeFromTop(rh);rows[t].setBounds(bar.removeFromLeft(24));for(unsigned f=0;f<bm::slots;++f)matrix[t*bm::slots+f].setBounds(bar.removeFromLeft(w).reduced(2,1));}
  for(auto* c:std::array<juce::Component*,9>{&modTitle,&inspectFrom,&inspectTo,&modSource,&modDepth,&removeRoute,&legend,&sourcePort,&destPort})c->setVisible(!graphMode);
  clear.setVisible(!graphMode);focusRoutes.setVisible(!graphMode);
  for(auto& c:matrix)c.setVisible(!graphMode);for(auto& c:rows)c.setVisible(!graphMode);for(auto& c:cols)c.setVisible(!graphMode);
  for(auto* c:std::array<juce::Component*,4>{&graph,&guideView,&guideSlot,&exampleButton})c->setVisible(graphMode);
  auto controls=graphArea.removeFromTop(30);guideSlot.setBounds(controls.removeFromLeft(120).reduced(2));exampleButton.setBounds(controls.removeFromLeft(130).reduced(2));
  guideView.setBounds(graphArea.removeFromBottom(145).reduced(2));graph.setBounds(graphArea.reduced(2));section2.setText(graphMode?"02 / PATCH GRAPH":"02 / ROUTING MATRIX",juce::dontSendNotification);
  repaint();
 }
};
}

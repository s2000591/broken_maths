#include <juce_audio_utils/juce_audio_utils.h>
#include "Core.hpp"
class Processor final : public juce::AudioProcessor {
 bm::Graph graph;
 int note=-1;
 float envelope=0;
public:
 Processor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)) {}
 const juce::String getName() const override {return "Broken Mathematics";}
 bool acceptsMidi() const override{return true;}
 bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 0.1;}
 int getNumPrograms() override{return 1;}
 int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{}
 const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void prepareToPlay(double rate,int) override {
  graph={}; graph.rate=rate; note=-1; envelope=0;
  graph.modules[0].kind=bm::Kind::oscillator; graph.modules[0].parameter=220;
  graph.modules[1].kind=bm::Kind::logistic; graph.modules[1].parameter=3.91;
  graph.modules[2].kind=bm::Kind::multiply;
  graph.routes[0]={0,2,0,1,true}; graph.routes[1]={1,2,1,1,true};
 }
 void releaseResources() override{}
 bool isBusesLayoutSupported(const BusesLayout& l) const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer& midi) override {
  juce::ScopedNoDenormals noDenormals;
  auto it=midi.begin(); auto end=midi.end();
  for(int i=0;i<buffer.getNumSamples();++i){
   while(it!=end && (*it).samplePosition<=i){
    auto m=(*it).getMessage(); ++it;
    if(m.isNoteOn()){note=m.getNoteNumber();graph.modules[0].parameter=juce::MidiMessage::getMidiNoteInHertz(note);}
    else if((m.isNoteOff() && m.getNoteNumber()==note)||m.isAllNotesOff()||m.isAllSoundOff())note=-1;
   }
   envelope+=static_cast<float>(((note>=0?1.0:0.0)-envelope)*(1-std::exp(-1/(0.01*graph.rate))));
   graph.tick(); auto y=bm::Graph::safe(graph.outputs[2]*0.1*envelope);
   for(int c=0;c<buffer.getNumChannels();++c)buffer.setSample(c,i,y);
  }
  midi.clear();
 }
 bool hasEditor() const override{return false;}
 juce::AudioProcessorEditor* createEditor() override{return nullptr;}
 void getStateInformation(juce::MemoryBlock& b) override{b.reset();}
 void setStateInformation(const void*,int) override{}
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Processor();}

#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "ModuleGuide.hpp"
#include <functional>
namespace bm {
class GraphView final:public juce::Component {
 juce::Rectangle<float> node(unsigned i)const{
  auto b=getLocalBounds().toFloat().reduced(12);float w=b.getWidth()/4.f,h=b.getHeight()/2.f;
  return {b.getX()+float(i%4)*w+5,b.getY()+float(i/4)*h+h*0.25f,w-10,std::min(62.f,h*0.6f)};
 }
public:
 Patch patch{};
 Analysis analysis{};
 unsigned selected=0;
 std::array<float,slots> peaks{};
 std::array<bool,slots> faults{};
 std::function<void(unsigned)> onSelect;
 void mouseDown(const juce::MouseEvent& e)override{for(unsigned i=0;i<slots;++i)if(node(i).contains(e.position)){if(onSelect)onSelect(i);return;}}
 void paint(juce::Graphics& g)override{
  g.fillAll(juce::Colour(0xff151e26));
  for(unsigned t=0;t<slots;++t)for(unsigned i=0;i<inputs;++i)for(unsigned f=0;f<slots;++f)for(unsigned o=0;o<outputs;++o){
   auto k=Patch::index(f,o,t,i);if(!patch.active(k))continue;
   auto a=node(f).getCentre(),b=node(t).getCentre();
   float offset=float(i*3+o*2)-5.f;a.y+=offset;b.y+=offset;
   auto colour=analysis.relevant[k]?(o?juce::Colour(0xffdf9865):juce::Colour(0xff63c2b5)):juce::Colour(0xff45515c);
   g.setColour(colour.withAlpha(0.75f));juce::Path line;
   if(f==t){auto n=node(f);line.startNewSubPath(n.getRight()-5,n.getY());line.cubicTo(n.getRight()+22,n.getY()-30,n.getX()-22,n.getY()-30,n.getX()+5,n.getY());}
   else{line.startNewSubPath(a);line.lineTo(b);}
   g.strokePath(line,juce::PathStrokeType(analysis.relevant[k]?1.7f:0.8f));
   if(f!=t){auto v=b-a;float len=std::sqrt(v.x*v.x+v.y*v.y);if(len>1){auto end=a+v*0.76f;auto d=v/len;auto q=juce::Point<float>(-d.y,d.x);juce::Path arrow;arrow.addTriangle(end,end-d*8.f+q*4.f,end-d*8.f-q*4.f);g.fillPath(arrow);}}
   auto m=patch.modulation[k];if(m.depth!=0){g.setColour(juce::Colour(0xffb49be2).withAlpha(0.8f));float dash[]={4,4};g.drawDashedLine(juce::Line<float>(node(m.slot).getCentre(),(a+b)*0.5f),dash,2,1.3f);}
  }
  for(unsigned i=0;i<slots;++i){auto n=node(i);g.setColour(juce::Colour(0xff25313a));g.fillRoundedRectangle(n,5);g.setColour(i==selected?juce::Colour(0xfff0ce84):analysis.reachable[i]?juce::Colour(0xff63c2b5):juce::Colour(0xff4b5660));g.drawRoundedRectangle(n,5,i==selected?2.f:1.f);
   auto text=n.toNearestInt().reduced(5);g.setFont(11.f);g.drawText(juce::String(int(i+1))+(patch.left==i?" L":"")+(patch.right==i?" R":""),text.removeFromTop(15),juce::Justification::centredLeft);
   g.setColour(juce::Colour(0xffd5e0e5));g.drawFittedText(registry[patch.modules[i].type].name,text.removeFromTop(20),juce::Justification::centredLeft,1);
   g.setColour(faults[i]?juce::Colour(0xffef9c64):juce::Colour(0xff63c2b5));float level=std::clamp(std::log10(1.f+peaks[i])/2.f,0.f,1.f);g.fillRect(text.toFloat().removeFromLeft(text.getWidth()*level).removeFromTop(4));
  }
 }
};
}

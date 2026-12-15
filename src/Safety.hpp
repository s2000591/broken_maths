#pragma once
#include <algorithm>
#include <cmath>
namespace bm {
// Last stage, separate from experimental graph. Unit-testable without JUCE.
class OutputGuard {
 double startup=0,patch=0,step=0,patchStep=0;
 bool armed=true;
public:
 static constexpr float ceiling=0.25f;
 void prepare(double rate) noexcept {rate=std::isfinite(rate)&&rate>0?rate:48000;step=1/(5*rate);patchStep=1/(0.25*rate);startup=patch=0;armed=true;}
 void patchChanged() noexcept {patch=0;}
 double gain(bool active,bool mute) noexcept {
  if(mute){startup=0;armed=true;return 0;}
  // Silence before the first note/drone does not consume startup fade.
  if(armed&&active)armed=false;
  double g=startup*patch;
  if(!armed)startup=std::min(1.0,startup+step);
  patch=std::min(1.0,patch+patchStep);
  return g;
 }
 static float sample(double x,double gain) noexcept {
  if(!std::isfinite(x)||!std::isfinite(gain)||gain<=0)return 0;
  auto y=x*gain;
  return std::isfinite(y)?static_cast<float>(std::clamp(y,-double(ceiling),double(ceiling))):0.f;
 }
};
}

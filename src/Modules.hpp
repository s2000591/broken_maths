#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string_view>
namespace bm {
constexpr unsigned inputs=2, outputs=2;
using In=std::array<double,inputs>;
enum class Policy:unsigned { propagate,zero,hold,saturate,noise,reset, count };
struct Context { double rate=48000, pitch=220, gate=0, velocity=0, externalL=0, externalR=0; };
struct State {
 double x=0.25,y=0.1,z=0, last=0;
 uint32_t rng=0x9e3779b9u;
 uint64_t events=0;
 double random() noexcept {rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return double(rng)/4294967295.0*2-1;}
};
struct Params {double p=0,q=0;};
using Fn=double(*)(State&,In,Params,const Context&) noexcept;
struct Param {const char* name; double min,max,def;};
struct Descriptor {const char* id;const char* name;Param p,q;Fn tick; const char* inputA="A"; const char* inputB="B";};
inline double nan() noexcept {return std::numeric_limits<double>::quiet_NaN();}
inline double phase(double x) noexcept {return x-std::floor(x);}
inline constexpr Param unused{"Unused",0,1,0};
inline const std::array registry{
 Descriptor{"constant","Constant",{"Value",-8,8,1},unused,[](State&,In,Params p,const Context&) noexcept{return p.p;}},
 Descriptor{"pitch","MIDI Pitch",{"Ratio",0.125,8,1},unused,[](State&,In,Params p,const Context& c) noexcept{return c.pitch*p.p;}},
 Descriptor{"gate","MIDI Gate",unused,unused,[](State&,In,Params,const Context& c) noexcept{return c.gate;}},
 Descriptor{"sine","Sine",{"Frequency",0,16000,220},{"Phase mod",0,8,1},[](State& s,In a,Params p,const Context& c) noexcept{s.x=phase(s.x+(p.p+a[0])/c.rate);return std::sin(2*std::numbers::pi*(s.x+p.q*a[1]));}},
 Descriptor{"noise","Noise",{"Level",0,4,1},unused,[](State& s,In,Params p,const Context&) noexcept{return s.random()*p.p;}},
 Descriptor{"add","Add",{"Bias",-4,4,0},unused,[](State&,In a,Params p,const Context&) noexcept{return a[0]+a[1]+p.p;}},
 Descriptor{"multiply","Multiply",{"Gain",-4,4,1},{"Bias",-4,4,0},[](State&,In a,Params p,const Context&) noexcept{return a[0]*(a[1]+p.q)*p.p;}},
 Descriptor{"divide","Divide",{"Numerator bias",-4,4,0},{"Denominator bias",-4,4,0},[](State&,In a,Params p,const Context&) noexcept{return (a[0]+p.p)/(a[1]+p.q);}},
 Descriptor{"modulo","Modulo",{"Divisor bias",-4,4,1},unused,[](State&,In a,Params p,const Context&) noexcept{return std::fmod(a[0],a[1]+p.p);}},
 Descriptor{"power","Power",{"Exponent",-4,4,2},unused,[](State&,In a,Params p,const Context&) noexcept{return std::pow(a[0],a[1]+p.p);}},
 Descriptor{"log","Logarithm",{"Bias",-4,4,0},unused,[](State&,In a,Params p,const Context&) noexcept{return std::log(a[0]+p.p);}},
 Descriptor{"fold","Fold",{"Drive",0,32,4},unused,[](State&,In a,Params p,const Context&) noexcept{return 1-std::abs(std::fmod(std::fmod(a[0]*p.p+a[1]+1,4.0)+4,4.0)-2);}},
 Descriptor{"quantize","Quantize",{"Steps",1,128,8},unused,[](State&,In a,Params p,const Context&) noexcept{return std::round(a[0]*p.p)/p.p;}},
 Descriptor{"logistic","Logistic Map",{"R",2.5,4,3.91},{"Rate Hz",1,24000,3000},[](State& s,In a,Params p,const Context& c) noexcept{s.z+=std::clamp(p.q/c.rate,0.0,1.0);if(s.z>=1){s.z-=1;s.x=(p.p+a[0])*s.x*(1-s.x);}return 2*s.x-1;}},
 Descriptor{"henon","Henon Map",{"A",0,2,1.4},{"Rate Hz",1,24000,1000},[](State& s,In a,Params p,const Context& c) noexcept{s.z+=std::clamp(p.q/c.rate,0.0,1.0);if(s.z>=1){s.z-=1;double n=1-(p.p+a[0])*s.x*s.x+s.y;s.y=0.3*s.x;s.x=n;}return s.x;}},
 Descriptor{"hold","Sample & Hold",unused,unused,[](State& s,In a,Params,const Context&) noexcept{if(a[1]>0 && s.y<=0)s.x=a[0];s.y=a[1];return s.x;}},
 Descriptor{"accumulate","Accumulator",{"Step",0,1,0.01},{"Leak",0,1,0.999},[](State& s,In a,Params p,const Context&) noexcept{if(a[1]>0)s.x=0;else s.x=s.x*p.q+a[0]*p.p;return s.x;}},
 Descriptor{"compare","Comparator",{"Threshold",-4,4,0},unused,[](State&,In a,Params p,const Context&) noexcept{return a[0]>a[1]+p.p?1.0:0.0;}},
 Descriptor{"xor","16-bit XOR",{"Drive",0,8,1},unused,[](State&,In a,Params p,const Context&) noexcept{if(!std::isfinite(a[0])||!std::isfinite(a[1]))return nan();auto cv=[p](double v){return uint32_t((std::clamp(v*p.p,-1.0,1.0)+1)*32767.5);};return double(cv(a[0])^cv(a[1]))/32767.5-1;}},
 Descriptor{"event","Exception Decay",{"Decay ms",1,2000,50},unused,[](State& s,In a,Params p,const Context& c) noexcept{s.x=a[0]>0?1:s.x*std::exp(-1000/(p.p*c.rate));return s.x;}},
 Descriptor{"external","External Audio",{"Channel",0,1,0},unused,[](State&,In,Params p,const Context& c) noexcept{return p.p<0.5?c.externalL:c.externalR;}},
 Descriptor{"circle","Circle Map",{"Omega",0,1,0.2},{"Coupling",0,8,2.4},[](State& s,In a,Params p,const Context&) noexcept{s.x=phase(s.x+p.p+a[0]-p.q/(2*std::numbers::pi)*std::sin(2*std::numbers::pi*s.x)+a[1]);return 2*s.x-1;},"Omega mod","Phase offset"},
 Descriptor{"tent","Tent Map",{"Slope",0,3,1.98},{"Rate Hz",1,24000,1800},[](State& s,In a,Params p,const Context& c) noexcept{s.z+=std::clamp(p.q/c.rate,0.0,1.0);if(s.z>=1){s.z-=1;s.x=(p.p+a[0])*(s.x<0.5?s.x:1-s.x)+a[1];}return 2*s.x-1;},"Slope mod","State injection"},
 Descriptor{"chebyshev","Chebyshev",{"Order",1,16,5},{"Drive",0,4,1},[](State&,In a,Params p,const Context&) noexcept{double x=a[0]*p.q+a[1];double u=1,v=x;unsigned n=unsigned(std::round(p.p));for(unsigned i=1;i<n;++i){double next=2*x*v-u;u=v;v=next;}return v;},"Signal","Bias"},
 Descriptor{"rotate","16-bit Rotate",{"Bits",0,15,3},{"Drive",0,8,1},[](State&,In a,Params p,const Context&) noexcept{if(!std::isfinite(a[0])||!std::isfinite(a[1]))return nan();uint32_t x=uint32_t((std::clamp(a[0]*p.q,-1.0,1.0)+1)*32767.5);unsigned n=unsigned(std::clamp(std::round(p.p+a[1]),0.0,15.0));return double(((x<<n)|(x>>(16-n)))&65535u)/32767.5-1;},"Signal","Rotation mod"},
 Descriptor{"clockdivide","Clock Divider",{"Division",1,32,4},unused,[](State& s,In a,Params p,const Context&) noexcept{if(a[1]>0)s.z=0;bool edge=a[0]>0&&s.y<=0;s.y=a[0];if(edge){s.z+=1;if(s.z>=std::round(p.p)){s.z=0;return 1.0;}}return 0.0;},"Clock","Reset"},
 Descriptor{"slew","Slew",{"Rise ms",0.05,2000,5},{"Fall ms",0.05,2000,80},[](State& s,In a,Params p,const Context& c) noexcept{double target=a[0]+a[1];double t=target>s.x?p.p:p.q;s.x+=(target-s.x)*(-std::expm1(-1000/(t*c.rate)));return s.x;},"Target","Offset"},
 Descriptor{"singularity","Singularity Scanner",{"Bias",-2,2,0},{"Scale",0,4,1},[](State&,In a,Params p,const Context&) noexcept{return p.q*std::sin(a[0]/(a[1]+p.p));},"Phase","Denominator"},
 Descriptor{"residue","Residue Machine",{"Modulus",2,257,17},{"Multiplier",1,256,7},[](State& s,In a,Params p,const Context&) noexcept{if(!std::isfinite(a[0])||!std::isfinite(a[1]))return nan();if(a[1]>0)s.x=1;else if(a[0]>0&&s.y<=0)s.x=std::fmod(std::round(s.x*p.q)+1,std::round(p.p));s.y=a[0];return 2*s.x/(std::round(p.p)-1)-1;},"Clock","Reset"}
};
inline unsigned kind(std::string_view id) noexcept {for(unsigned i=0;i<registry.size();++i)if(id==registry[i].id)return i;return 0;}
struct ModuleConfig {unsigned type=0;Policy policy=Policy::propagate;Params params{};};
inline ModuleConfig make(std::string_view id) noexcept {auto i=kind(id);return {i,Policy::propagate,{registry[i].p.def,registry[i].q.def}};}
inline std::array<double,outputs> tick(State& s,const ModuleConfig& m,In a,const Context& c) noexcept {
 double y=registry[m.type].tick(s,a,m.params,c);
 bool bad=!std::isfinite(y);
 if(bad){++s.events;switch(m.policy){
 case Policy::propagate: break;
 case Policy::zero:y=0;break;
 case Policy::hold:y=s.last;break;
 case Policy::saturate:y=std::isnan(y)?0:std::copysign(8.0,y);break;
 case Policy::noise:y=s.random();break;
 case Policy::reset:{auto n=s.events;auto rng=s.rng;s={};s.events=n;s.rng=rng;y=0;break;}
 default:y=0;break;
 }}
 if(std::isfinite(y))s.last=y;
 return {y,bad?1.0:0.0};
}
}

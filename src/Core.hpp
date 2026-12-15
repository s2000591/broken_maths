#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <numbers>
namespace bm {
enum class Kind { constant, oscillator, add, multiply, divide, logistic };
enum class Policy { propagate, zero, hold };
struct Module {
 Kind kind=Kind::constant;
 Policy policy=Policy::propagate;
 double parameter=0, state=0.25, previous=0;
 uint64_t events=0;
 double tick(double a,double b,double rate) noexcept {
  double y=0;
  switch(kind) {
   case Kind::constant: y=parameter; break;
   case Kind::oscillator: y=std::sin(state*2*std::numbers::pi); state+=parameter/rate; state-=std::floor(state); break;
   case Kind::add: y=a+b; break;
   case Kind::multiply: y=a*b; break;
   case Kind::divide: y=a/b; break;
   case Kind::logistic: state=parameter*state*(1-state); y=state*2-1; break;
  }
  if(!std::isfinite(y)) { ++events; if(policy==Policy::zero)y=0; else if(policy==Policy::hold)y=previous; }
  previous=y; return y;
 }
};
struct Route { unsigned from=0,to=0,port=0; double gain=1; bool active=false; };
struct Graph {
 static constexpr unsigned slots=8;
 std::array<Module,slots> modules{};
 std::array<Route,64> routes{};
 std::array<double,slots> outputs{};
 double rate=48000;
 void tick() noexcept {
  std::array<std::array<double,2>,slots> inputs{};
  for(const auto& r:routes) if(r.active && r.from<slots && r.to<slots && r.port<2) inputs[r.to][r.port]+=outputs[r.from]*r.gain;
  for(unsigned i=0;i<slots;++i) outputs[i]=modules[i].tick(inputs[i][0],inputs[i][1],rate);
 }
 static float safe(double x) noexcept { return std::isfinite(x)?static_cast<float>(std::clamp(x,-1.0,1.0)):0.f; }
};
}

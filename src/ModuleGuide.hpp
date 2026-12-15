#pragma once
#include "Core.hpp"
namespace bm {
struct Guide {const char* id;const char* category;unsigned used;const char* a;const char* b;const char* description;};
inline constexpr std::array guides{
 Guide{"constant","Source",0,"","","Fixed DC value. Useful as a bias or modulation source; direct audio output is removed by the DC blocker."},
 Guide{"pitch","Source",0,"","","MIDI note frequency in Hz multiplied by Ratio. Connect to oscillator frequency, not directly to audio."},
 Guide{"gate","Source",0,"","","1 while a note or Drone is active, otherwise 0. Use as a control signal."},
 Guide{"sine","Source",3,"Frequency Hz","Phase","Sine oscillator. A adds Hz to Frequency; B adds phase in cycles scaled by Phase mod. Works without inputs."},
 Guide{"noise","Source",0,"","","Bipolar pseudorandom white noise. Level scales amplitude; no inputs required."},
 Guide{"add","Math",3,"Signal A","Signal B","Adds A, B and Bias. Needs a changing input for sustained audible output."},
 Guide{"multiply","Math",3,"Signal","Multiplier","A times (B + Bias) times Gain. Missing B with zero Bias makes it silent."},
 Guide{"divide","Math",3,"Numerator","Denominator","Divides A plus numerator bias by B plus denominator bias. Zero denominator creates an exception."},
 Guide{"modulo","Math",3,"Signal","Divisor","Floating-point remainder of A divided by B plus divisor bias. Zero divisor faults."},
 Guide{"power","Math",3,"Base","Exponent mod","Raises A to Exponent plus B. Negative base with fractional exponent can produce NaN."},
 Guide{"log","Math",1,"Signal","","Natural logarithm of A plus Bias. Zero gives negative infinity; negative argument gives NaN."},
 Guide{"fold","Math",3,"Signal","Offset","Triangle-like wave folding of driven A plus B. Needs a varying input."},
 Guide{"quantize","Math",1,"Signal","","Rounds A to increments of 1/Steps. Small inputs may round entirely to zero."},
 Guide{"logistic","Chaos",1,"R mod","","Clocked logistic map. R sets behavior, A modulates R, Rate sets update frequency."},
 Guide{"henon","Chaos",1,"A mod","","Clocked Henon map. A parameter and input A change the attractor; Rate sets update frequency."},
 Guide{"hold","Logic",3,"Signal","Clock","Samples A on a positive transition of B. Without clock edges it holds a fixed value."},
 Guide{"accumulate","Logic",3,"Signal","Reset","Leaky accumulator of A. Positive B resets it. Step sets integration gain; Leak sets memory."},
 Guide{"compare","Logic",3,"Signal","Reference","Outputs 1 if A exceeds B plus Threshold, else 0. Usually use as gate or modulator."},
 Guide{"xor","Bits",3,"Word A","Word B","Converts A and B to unsigned 16-bit words and XORs them. Drive controls scaling."},
 Guide{"event","Logic",1,"Trigger","","Positive A sets output to 1; otherwise decays exponentially. Useful for exception or clock pulses."},
 Guide{"external","Source",0,"","","External L/R input placeholder; always silent in the instrument build."},
 Guide{"circle","Chaos",3,"Omega mod","Phase offset","Iterates a nonlinear circle map every sample. Omega controls rotation; Coupling controls nonlinearity."},
 Guide{"tent","Chaos",3,"Slope mod","State injection","Clocked tent map; Slope and input A control expansion, B injects state."},
 Guide{"chebyshev","Math",3,"Signal","Bias","Chebyshev polynomial of driven A plus B. Order changes harmonic structure; no input means DC."},
 Guide{"rotate","Bits",3,"Signal","Rotation mod","Rotates a 16-bit word from A. Bits plus B chooses the rotation."},
 Guide{"clockdivide","Logic",3,"Clock","Reset","Emits a one-sample pulse every Division rising edges of A. Positive B resets the counter."},
 Guide{"slew","Logic",3,"Target","Offset","Asymmetric smoothing of A plus B with separate rise and fall times."},
 Guide{"singularity","Math",3,"Phase","Denominator","sin(A/(B+Bias)) times Scale. A zero denominator can fault; missing inputs may be silent."},
 Guide{"residue","Bits",3,"Clock","Reset","Clocked modular integer-like recurrence. A rising edges advance; B resets; Modulus and Multiplier define sequence."},
 Guide{"lorenz","Chaos",15,"Sigma mod","Rho mod","Three-state Lorenz flow. Sigma, Rho, Beta and Speed set the dynamics; D adds force."},
 Guide{"coupled","Chaos",15,"R1 mod","R2 mod","Two coupled logistic maps; output is their difference. Full synchronization may make it silent."},
 Guide{"rational","Math",15,"Signal","Denominator","Sine of a rational expression with quadratic denominator. C injects numerator; D offsets phase."},
 Guide{"mix4","Math",15,"Signal A","Signal B","Weighted sum of four inputs. Each gain affects only its corresponding input."},
 Guide{"lfsr","Bits",15,"Clock","Reset","Clocked 16-bit Galois shift register. Taps and Seed define sequence; C modulates taps, D injects signal."},
 Guide{"standard","Chaos",15,"K mod","Momentum","Clocked kicked rotor; K changes nonlinearity, C changes angle, D modulates output phase."},
 Guide{"rossler","Chaos",15,"A mod","B mod","Three-state Rossler flow. A/B/C set attractor; Speed scales integration; D applies force."},
 Guide{"duffing","Chaos",15,"Damping","Drive","Nonlinear driven oscillator. Drive frequency and Speed shape dynamics; D applies force."},
 Guide{"complex","Chaos",15,"Real mod","Imag mod","Clocked complex recurrence z^2+c. Escape radius resets to C/D inputs; output is real part."},
 Guide{"euclid","Logic",15,"Clock","Reset","Distributes Hits over Steps clock edges. Rotation offsets pattern; C/D modulate steps/hits."},
 Guide{"switch4","Logic",15,"Signal A","Signal B","Selects A/B/C by Select; if D exceeds Threshold, adds Switch offset. Gain scales selected signal."},
 Guide{"deadzone","Math",15,"Signal","Width mod","Removes the central region of driven signal, applies signed power law. C is bias, D output offset."},
 Guide{"faultgate","Logic",15,"Signal","Fault trigger","Produces NaN or Inf when B+D exceeds Threshold. Otherwise passes scaled A plus bias. EX output flags faults."},
 Guide{"reciprocal","Source",15,"Frequency mod","Curvature","Oscillator using sine of reciprocal phase. C shifts denominator and D offsets phase."}
};
static_assert(guides.size()==registry.size());
inline const Guide& guide(unsigned type) noexcept{return guides[std::min<unsigned>(type,unsigned(guides.size()-1))];}
inline bool usesInput(unsigned type,unsigned input) noexcept{return (guide(type).used&(1u<<input))!=0;}
inline const char* portName(unsigned type,unsigned input) noexcept {
 if(input==0)return guide(type).a[0]?guide(type).a:"Unused";
 if(input==1)return guide(type).b[0]?guide(type).b:"Unused";
 return registry[type].input(input);
}
struct Analysis {
 std::array<bool,slots> reachable{};
 std::array<bool,routeCount> relevant{};
 std::array<std::array<unsigned,inputs>,slots> incoming{};
 std::array<unsigned,slots> outgoing{};
};
inline Analysis analyze(const Patch& p) noexcept {
 Analysis a;
 for(unsigned t=0;t<slots;++t)for(unsigned i=0;i<inputs;++i)for(unsigned f=0;f<slots;++f)for(unsigned o=0;o<outputs;++o){
  auto k=Patch::index(f,o,t,i);if(!p.active(k)||!usesInput(p.modules[t].type,i))continue;++a.incoming[t][i];++a.outgoing[f];if(p.modulation[k].depth!=0)++a.outgoing[p.modulation[k].slot];
 }
 a.reachable[p.left]=a.reachable[p.right]=true;
 for(unsigned pass=0;pass<slots;++pass)for(unsigned t=0;t<slots;++t)if(a.reachable[t])for(unsigned i=0;i<inputs;++i)if(usesInput(p.modules[t].type,i))for(unsigned f=0;f<slots;++f)for(unsigned o=0;o<outputs;++o){
  auto k=Patch::index(f,o,t,i);if(!p.active(k))continue;a.relevant[k]=true;a.reachable[f]=true;if(p.modulation[k].depth!=0)a.reachable[p.modulation[k].slot]=true;
 }
 return a;
}
// A separate example patch, never rewires the user's patch implicitly.
// Pitch and signal generators remain available; choose practical input levels.
inline Patch example(unsigned type) noexcept {
 Patch p;for(auto& m:p.modules)m=make("constant");
 p.modules[0]=make("sine");p.modules[0].params.p=220;
 p.modules[1]=make("sine");p.modules[1].params.p=13;
 p.modules[2]=make("sine");p.modules[2].params.p=330;
 p.modules[3]=make("constant");p.modules[3].params.p=0.5;
 p.modules[4]=make("constant");p.modules[4].params.p=0.7;
 p.modules[5]=make(registry[type].id);auto& m=p.modules[5];auto id=std::string_view(registry[type].id);
 auto a=[&](unsigned f,unsigned i,double gain=1){p.connect(f,0,5,i,gain);};
 if(id=="constant"||id=="pitch"||id=="gate"){p.modules[6]=make("sine");p.modules[6].params={220,1};p.connect(5,0,6,id=="pitch"?0:1,id=="pitch"?0.25:0.1);p.connect(1,0,6,1,0.2);p.left=p.right=6;}
 else if(id=="external"){p.left=p.right=5;}
 else {p.left=p.right=5;
  if(id=="multiply"){a(0,0);a(3,1);}
  else if(id=="divide"||id=="modulo"||id=="singularity"){a(0,0);a(1,1,0.5);if(id=="divide"||id=="singularity")m.params.q=id=="divide"?0.6:1;if(id=="singularity")m.params.p=0.6;}
  else if(id=="log"){a(0,0,0.5);m.params.p=1;}
  else if(id=="power"){a(0,0);m.params.p=2;}
  else if(id=="hold"){a(0,0);a(2,1);}
  else if(id=="clockdivide"||id=="residue"||id=="lfsr"||id=="euclid"){a(2,0);if(id=="clockdivide"||id=="euclid"){p.modules[6]=make("event");p.modules[6].params.p=8;p.connect(5,0,6,0);p.modules[7]=make("multiply");p.connect(0,0,7,0);p.connect(6,0,7,1);p.left=p.right=7;}}
  else if(id=="event"){a(1,0);}
  else if(id=="faultgate"){a(0,0);a(1,1);m.policy=Policy::zero;}
  else if(id=="switch4"){a(0,0);a(2,1);a(1,3);}
  else if(id=="rational"){a(0,0);a(1,1,0.1);}
  else if(id=="xor"||id=="add"||id=="mix4"||id=="rotate"||id=="compare"){a(0,0);a(2,1,0.5);}
  else if(id=="fold"||id=="quantize"||id=="chebyshev"||id=="slew"||id=="accumulate"||id=="deadzone"){a(0,0);}
 }
 p.master=0.08;return sanitize(p);
}
}

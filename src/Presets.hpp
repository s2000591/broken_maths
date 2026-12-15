#pragma once
#include "Core.hpp"
namespace bm {
inline constexpr std::array names{"Reference Sine","Logistic Radio","Broken Division","Exception Telegraph","Folded Geometry","Henon Dust","XOR Transmission","Feedback Arithmetic","Staircase FM","Sampled Chaos","Circle Interference","Tent Transmissions","Polynomial Organ","Bit Rotation","Residue Clockwork","Singularity Sweep","Lorenz Weather","Coupled Oscillations","Rational Interference","Shift Register Broadcast","Standard Map Drift","Four-way Collision"};
inline Patch preset(unsigned n) noexcept {
 Patch p;for(auto& m:p.modules)m=make("constant");
 auto set=[&](unsigned i,const char* id,double a,double b=0,double c=0,double d=0){p.modules[i]=make(id);p.modules[i].params={a,b,c,d};};
 auto wire=[&](unsigned f,unsigned t,unsigned i=0,double g=1,unsigned o=0){p.connect(f,o,t,i,g);};
 set(0,"pitch",1);set(1,"sine",0,1);wire(0,1);p.left=p.right=1;
 switch(n){
 case 1:set(2,"logistic",3.91,3500);set(3,"multiply",1,0);wire(1,3);wire(2,3,1);p.left=3;p.right=2;break;
 case 2:set(2,"sine",17,0);set(3,"divide",0,0.015);wire(1,3);wire(2,3,1);p.left=p.right=3;break;
 case 3:set(2,"compare",0,0);wire(1,2);set(3,"divide",0,0);wire(1,3);wire(2,3,1);p.modules[3].policy=Policy::zero;set(4,"event",12);wire(3,4,0,1,1);set(5,"multiply",1,0);wire(1,5);wire(4,5,1);p.left=5;p.right=3;break;
 case 4:set(2,"fold",6);wire(1,2);set(3,"sine",3,0);wire(3,2,1,2);p.left=p.right=2;break;
 case 5:set(2,"henon",1.4,1800);set(3,"multiply",1,0);wire(1,3);wire(2,3,1);p.left=3;p.right=2;break;
 case 6:set(2,"sine",93,1);set(3,"xor",1);wire(1,3);wire(2,3,1);p.left=p.right=3;break;
 case 7:set(2,"add",0);set(3,"fold",1.7);wire(1,2);wire(3,2,1,0.82);wire(2,3);p.left=p.right=3;break;
 case 8:set(2,"sine",37,0);set(3,"quantize",5);wire(2,3);wire(3,1,1,2.2);p.left=p.right=1;break;
 case 9:set(2,"logistic",3.98,1900);set(3,"sine",420,0);set(4,"hold",0);wire(2,4);wire(3,4,1);wire(4,1,1,0.8);p.left=1;p.right=4;break;
 case 10:set(2,"circle",0.21,2.7);set(3,"multiply",1,0);wire(1,3);wire(2,3,1);p.left=3;p.right=2;break;
 case 11:set(2,"tent",1.98,1800);set(3,"slew",0.2,0.8);wire(2,3);wire(3,1,1,0.6);p.left=1;p.right=3;break;
 case 12:set(2,"chebyshev",5,0.95);wire(1,2);set(3,"chebyshev",7,0.95);wire(1,3);p.left=2;p.right=3;break;
 case 13:set(2,"sine",2,0);set(3,"rotate",4,1);wire(1,3);wire(2,3,1,4);p.left=3;p.right=1;break;
 case 14:set(2,"sine",680,0);set(3,"clockdivide",4);wire(2,3);set(4,"residue",17,7);wire(3,4);wire(4,1,1,0.6);p.left=1;p.right=4;break;
 case 15:set(2,"sine",13,0);set(3,"singularity",0.02,1);wire(1,3);wire(2,3,1);p.modules[3].policy=Policy::hold;p.left=p.right=3;break;
 case 16:set(2,"lorenz",10,28,2.6666667,160);set(3,"multiply",1,0);wire(1,3);wire(2,3,1);p.left=3;p.right=2;break;
 case 17:set(2,"coupled",3.81,3.96,0.06,1800);set(3,"sine",2.7,0);wire(3,2,2,0.025);wire(2,1,1,0.8);p.left=1;p.right=2;break;
 case 18:set(2,"sine",37,0);set(3,"rational",2,0.08,0.2,1);wire(1,3);wire(2,3,1);set(4,"logistic",3.87,400);wire(4,3,2,0.4);p.left=p.right=3;break;
 case 19:set(2,"sine",2300,0);set(3,"lfsr",46080,1,44257,0);wire(2,3);set(4,"multiply",1,0);wire(1,4);wire(3,4,1);p.left=4;p.right=3;break;
 case 20:set(2,"standard",1.9,2200,0.01,1);set(3,"sine",0.8,0);wire(3,2,1,0.1);wire(2,1,1,0.7);p.left=1;p.right=2;break;
 case 21:set(2,"sine",113,0);set(3,"circle",0.18,2.6);set(4,"fold",3);wire(1,4);set(5,"mix4",0.4,0.2,0.15,0.25);wire(1,5);wire(2,5,1);wire(3,5,2);wire(4,5,3);p.left=5;p.right=4;break;
 default:break;
 }
 return sanitize(p);
}
}

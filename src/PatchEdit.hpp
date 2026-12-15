#pragma once
#include "Core.hpp"
#include <vector>
#include <random>
namespace bm {
// Producer-side only: no history allocation on audio thread.
class History {
 std::vector<Patch> undoStack,redoStack;
 static void push(std::vector<Patch>& stack,const Patch& p){if(stack.size()>=64)stack.erase(stack.begin());stack.push_back(p);}
public:
 void record(const Patch& p){push(undoStack,p);redoStack.clear();}
 void clear(){undoStack.clear();redoStack.clear();}
 bool canUndo()const{return !undoStack.empty();}
 bool canRedo()const{return !redoStack.empty();}
 bool undo(Patch& p){if(!canUndo())return false;push(redoStack,p);auto n=p.reset+1;p=undoStack.back();undoStack.pop_back();p.reset=n;return true;}
 bool redo(Patch& p){if(!canRedo())return false;push(undoStack,p);auto n=p.reset+1;p=redoStack.back();redoStack.pop_back();p.reset=n;return true;}
};
inline Patch mutate(Patch p,uint32_t seed,double amount=0.08) {
 std::mt19937 rng(seed);std::uniform_real_distribution<double> d(-1,1);
 amount=std::clamp(amount,0.0,0.2);
 for(auto& m:p.modules){const auto& desc=registry[m.type];for(unsigned i=0;i<parameterCapacity;++i)if(desc.hasParameter(i)){
  auto param=desc.parameter(i);auto& v=m.params.at(i);double span=param.max-param.min;
  // Scale by current magnitude for wide frequency ranges; still move zero values.
  double scale=std::min(span,std::max(std::abs(v),span*0.015));
  v+=d(rng)*amount*scale;
 }}
 for(auto& g:p.gains)if(g!=0)g*=1+d(rng)*amount;
 for(auto& m:p.modulation)if(m.depth!=0)m.depth*=1+d(rng)*amount;
 ++p.reset;return sanitize(p);
}
}

#include "Core.hpp"
#include <catch2/catch_test_macros.hpp>
#include <limits>
TEST_CASE("Invalid values can propagate but never escape host guard"){
 bm::Module m; m.kind=bm::Kind::divide;
 REQUIRE(std::isinf(m.tick(1,0,48000)));
 REQUIRE(m.events==1);
 REQUIRE(bm::Graph::safe(m.previous)==0);
 m.policy=bm::Policy::zero;
 REQUIRE(m.tick(0,0,48000)==0);
}
TEST_CASE("Weighted fan-in and feedback use previous sample"){
 bm::Graph g; g.modules[0].parameter=2; g.modules[1].kind=bm::Kind::add;
 g.routes[0]={0,1,0,2,true};g.routes[1]={1,1,1,1,true};
 g.tick(); REQUIRE(g.outputs[1]==0);
 g.tick(); REQUIRE(g.outputs[1]==4);
 g.tick(); REQUIRE(g.outputs[1]==8);
}

#include "../main/ReceiverCore.h"
#include <cassert>
#include <iostream>
using namespace rc20;
int main(){
    Config c=defaults();assert(valid(c));Engine e;Pad pad{};
    auto& p=c.profiles[0];assert(Engine::safe(p)[0]==1500);assert(Engine::safe(p)[2]==0);
    pad.v[RT]=1;auto o=e.step(p,pad,20,20,false);assert(o[0]==1500);
    for(int i=0;i<30;i++)o=e.step(p,pad,40+i*20,20,true);
    assert(o[0]==1750);
    o=e.step(p,pad,700,20,false);assert(o[0]==1500); // no ramp on failsafe
    assert(fresh(true,true,999,900));assert(!fresh(true,true,1000,900));assert(!fresh(false,true,1,1));
    assert(fresh(true,true,5,UINT32_MAX-10)); // wrap
    pad={};o=e.step(p,pad,800,20,true);pad.v[A]=1;o=e.step(p,pad,820,20,true);assert(o[4]==2000);
    o=e.step(p,pad,840,20,true);assert(o[4]==2000);
    e.step(p,pad,860,20,false);o=e.step(p,pad,880,20,true);assert(o[4]==1500); // held toggle not active
    pad={};p.ch[9]=make("test",DIRECT,LX);p.ch[10]=make("test",DIRECT,LY);
    p.mix[0]={true,9,10,50,NONE};pad.v[LX]=1;
    o=e.step(p,pad,1000,20,true);assert(o[9]==2000&&o[10]==1750);
    p.ch[9].safe=9999;assert(!valid(c));
    std::cout<<"Core tests passed\n";
}

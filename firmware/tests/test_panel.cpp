#include "../main/LightPanel.h"
#include <cassert>
#include <iostream>
using namespace rc20;
int main(){
 Config c=defaults();auto& p=c.profiles[0];LightPanel l;
 assert(!l.command(0,true,0,l.available(p)));
 for(int i=9;i<20;i++){p.ch[i].mode=PHONE;p.ch[i].safe=1500;}
 assert(valid(c));auto allowed=l.available(p);assert(allowed==4095);
 Engine e;Pad pad;pad.v[LX]=1;auto out=e.step(p,pad,0,10,true);auto base=out;
 l.command(0,true,100,allowed);l.overlay(p,out,100);assert(out[9]==2000&&out[10]==1500);
 l.command(11,true,200,allowed);assert(l.mask==2048);l.overlay(p,out,200);assert(out[9]==2000&&out[10]==2000);
 l.overlay(p,out,550);assert(out[9]==1500&&out[10]==1500);
 l.command(1,true,700,allowed);assert(l.mask==2);
 l.command(10,true,800,allowed);l.tick(1199);assert(l.mask&1024);l.tick(1200);assert(!(l.mask&1024));
 for(int i=0;i<9;i++)assert(out[i]==base[i]);
 l.command(12,false,1300,allowed);assert(!l.mask);
 p.ch[0].mode=PHONE;assert(!valid(c));p.ch[0].mode=OFF;
 p.mix[0]={true,9,0,100,NONE};assert(!valid(c));
 std::cout<<"Light panel OK\n";
}

#pragma once
#include "ReceiverCore.h"
namespace rc20 {
// CH10..20. Bit 11 selects synchronized hazards on bits 0/1.
struct LightPanel {
    uint16_t mask=0;
    uint32_t hornAt=0, blinkAt=0;
    static constexpr int FIRST=9, HORN=10, HAZARD=11;
    static uint16_t available(const Profile& p){
        uint16_t m=0;
        for(int i=0;i<11;++i)if(p.ch[FIRST+i].mode==PHONE)m|=1u<<i;
        return (m&3)==3 ? m|2048 : m;
    }
    void tick(uint32_t now){
        if(uint32_t(now-hornAt)>=400)mask &= ~(1u<<HORN);
    }
    bool command(int key,bool on,uint32_t now,uint16_t allowed){
        if(key==12){mask=0;return true;}
        if(key<0||key>11||!(allowed&(1u<<key)))return false;
        if(on&&(key<2||key==HAZARD)){mask&=~2051u;blinkAt=now;}
        if(on&&key==HORN)hornAt=now;
        if(on)mask|=1u<<key;else mask&=~(1u<<key);
        return true;
    }
    void overlay(const Profile& p,std::array<uint16_t,N>& out,uint32_t now) const {
        for(int i=0;i<11;i++){
            const Channel& c=p.ch[FIRST+i];if(c.mode!=PHONE)continue;
            bool high=mask&(1u<<i);
            if(i<2)high=(high||(mask&2048))&&uint32_t(now-blinkAt)%700<350;
            out[FIRST+i]=high?c.max:c.safe;
        }
    }
};
}

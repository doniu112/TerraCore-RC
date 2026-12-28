#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace rc20 {
constexpr int N=20, P=4, M=8;
constexpr uint32_t FAILSAFE_MS=100;
enum Input : uint8_t { NONE,LX,LY,RX,RY,LT,RT,A,B,X,Y,LB,RB,UP,DOWN,LEFT,RIGHT,L3,R3,INPUT_COUNT };
enum Mode : uint8_t { OFF,DIRECT,OPPOSING,SWITCH,TOGGLE,FR_TOGGLE,INCREMENT,PHONE,MODE_COUNT };
struct Channel {
    char name[25]{};
    uint8_t mode=OFF, a=NONE,b=NONE,shift=NONE;
    bool reverse=false;
    uint16_t min=1000,center=1500,max=2000,safe=0;
    uint8_t scale=100,dead=5,expo=0;
    uint16_t rampMs=0,timerMs=0,blinkMs=0,incrementMs=2000;
};
struct Mix {
    bool enabled=false;
    uint8_t source=0,dest=1;
    int16_t weight=100;
    uint8_t shift=NONE;
};
struct Profile {
    char name[25]{};
    std::array<Channel,N> ch{};
    std::array<Mix,M> mix{};
};
struct Config {
    uint8_t active=0;
    std::array<Profile,P> profiles{};
};
struct Pad {
    std::array<float,INPUT_COUNT> v{};
    bool on(uint8_t i) const {return i<INPUT_COUNT && v[i]>.5f;}
    float get(uint8_t i) const {return i<INPUT_COUNT?v[i]:0;}
    bool neutral() const {
        for(int i=LX;i<=RY;i++) if(std::abs(v[i])>.10f)return false;
        return v[LT]<.05f && v[RT]<.05f;
    }
};
inline float clamp(float x,float low=-1,float high=1){return std::max(low,std::min(high,x));}
inline bool validPulse(int p){return p==0||(p>=900&&p<=2100);}
inline bool valid(const Config& c) {
    if(c.active>=P)return false;
    for(const auto& p:c.profiles){
        if(!std::memchr(p.name,0,sizeof p.name))return false;
        for(const auto& x:p.ch){
            if(!std::memchr(x.name,0,sizeof x.name)||x.mode>=MODE_COUNT||x.a>=INPUT_COUNT||x.b>=INPUT_COUNT||x.shift>=INPUT_COUNT)return false;
            if(x.mode==PHONE&&(&x-p.ch.data()<9||x.safe>=x.max))return false;
            if(x.min<900||x.max>2100||x.min>=x.center||x.center>=x.max||!validPulse(x.safe))return false;
            if(x.scale>100||x.dead>50||x.expo>100||x.rampMs>10000||x.timerMs>60000||
               (x.blinkMs!=0&&x.blinkMs<200)||x.blinkMs>10000||x.incrementMs<100||x.incrementMs>10000)return false;
        }
        for(const auto& m:p.mix)if(m.source>=N||m.dest>=N||m.source==m.dest||m.weight< -100||m.weight>100||m.shift>=INPUT_COUNT||(m.enabled&&(p.ch[m.source].mode==PHONE||p.ch[m.dest].mode==PHONE)))return false;
    }
    return true;
}
inline void name(char (&dest)[25],const char* s){std::strncpy(dest,s,24);dest[24]=0;}
inline Channel make(const char* label,Mode mode,Input a,Input b=NONE,uint16_t safe=1500){
    Channel x{};name(x.name,label);x.mode=mode;x.a=a;x.b=b;x.safe=safe;return x;
}
inline Config defaults(){
    Config c{};
    name(c.profiles[0].name,"Volvo A60J - test");
    name(c.profiles[1].name,"Unimog - test");
    name(c.profiles[2].name,"Profil 3");
    name(c.profiles[3].name,"Profil 4");
    auto& a=c.profiles[0].ch;
    a[0]=make("Naped",OPPOSING,RT,LT);a[0].scale=50;a[0].expo=30;a[0].rampMs=300;
    a[1]=make("Skret",DIRECT,LX);a[1].scale=50;
    a[2]=make("Pompa - OFF",OFF,NONE,NONE,0); // enabled only after ESC-specific calibration
    a[3]=make("Wywrot",DIRECT,RY);a[3].scale=35;a[3].reverse=true;
    a[4]=make("Swiatla",TOGGLE,A);
    a[5]=make("Robocze",TOGGLE,X);
    a[6]=make("Kogut",TOGGLE,Y);
    a[7]=make("Awaryjne",TOGGLE,B);a[7].blinkMs=600;
    a[8]=make("Klakson",SWITCH,UP);
    auto& u=c.profiles[1].ch;
    u[0]=a[0];u[1]=a[1];u[2]=a[4];u[3]=a[5];u[4]=a[6];u[5]=a[7];
    return c;
}
struct Runtime {
    bool prevA=false,prevB=false,toggle=false,fr=false,edgeReady=false;
    float current=0,increment=0,runValue=0;
    uint32_t runStart=0;
    bool timer=false;
};
class Engine {
    std::array<Runtime,N> state{};
public:
    void reset(){state={};}
    static std::array<uint16_t,N> safe(const Profile& p){
        std::array<uint16_t,N> out{};
        for(int i=0;i<N;i++)out[i]=p.ch[i].mode==OFF?0:p.ch[i].safe;
        return out;
    }
    std::array<uint16_t,N> step(const Profile& p,const Pad& pad,uint32_t now,uint32_t dtMs,bool armed){
        if(!armed){reset();return safe(p);}
        std::array<float,N> base{},combined{};
        std::array<bool,N> gated{};
        auto result=safe(p);
        for(int i=0;i<N;i++){
            const auto& c=p.ch[i];auto& r=state[i];
            if(c.mode==OFF||c.mode==PHONE)continue;
            bool shift=c.shift==NONE||pad.on(c.shift);
            if(!shift){r=Runtime{};continue;}
            gated[i]=true;
            bool a=pad.on(c.a), b=pad.on(c.b);
            bool riseA=r.edgeReady&&a&&!r.prevA, riseB=r.edgeReady&&b&&!r.prevB;
            // Held buttons at arm/re-entry do not trigger toggles or timers.
            if(!a&&!b)r.edgeReady=true;
            r.prevA=a;r.prevB=b;
            float v=0;
            switch(c.mode){
                case DIRECT:v=pad.get(c.a);break;
                case OPPOSING:v=pad.get(c.a)-pad.get(c.b);break;
                case SWITCH:v=a?1:0;break;
                case TOGGLE:if(riseA)r.toggle=!r.toggle;v=r.toggle?1:0;break;
                case FR_TOGGLE:if(riseA){r.fr=!r.fr;r.toggle=true;}v=r.toggle?(r.fr?1:-1):0;break;
                case INCREMENT:r.increment=clamp(r.increment+pad.get(c.a)*std::min<uint32_t>(dtMs,50u)/c.incrementMs
                                            -pad.get(c.b)*std::min<uint32_t>(dtMs,50u)/c.incrementMs);v=r.increment;break;
                default:break;
            }
            if(c.timerMs&&(c.mode==OPPOSING||c.mode==SWITCH||c.mode==FR_TOGGLE)){
                if(riseA||riseB){r.runStart=now;r.timer=true;r.runValue=riseB?-1:v;}
                if(r.timer&&uint32_t(now-r.runStart)>=c.timerMs)r.timer=false;
                v=r.timer?r.runValue:0;
            }
            if(c.blinkMs&&v>.5f)v=(now%c.blinkMs)<c.blinkMs/2? v:0;
            v=clamp(v);
            float dz=c.dead/100.f;
            if(std::abs(v)<=dz)v=0;
            else v=std::copysign((std::abs(v)-dz)/(1-dz),v);
            const float ex=c.expo/100.f;
            v=((1-ex)*v+ex*v*v*v)*c.scale/100.f;
            if(c.reverse)v=-v;
            base[i]=v;
        }
        combined=base;
        for(const auto& m:p.mix)if(m.enabled&&gated[m.source]&&gated[m.dest]&&(m.shift==NONE||pad.on(m.shift)))
            combined[m.dest]+=base[m.source]*m.weight/100.f; // non-recursive
        for(int i=0;i<N;i++){
            if(!gated[i])continue;
            const auto& c=p.ch[i];auto& r=state[i];float target=clamp(combined[i]);
            if(c.rampMs){float d=2.f*std::min<uint32_t>(dtMs,50u)/c.rampMs;r.current+=clamp(target-r.current,-d,d);}
            else r.current=target;
            float v=clamp(r.current);
            result[i]=uint16_t(std::lround(c.center+(v<0?v*(c.center-c.min):v*(c.max-c.center))));
        }
        return result;
    }
};

inline bool fresh(bool connected,bool gotReport,uint32_t now,uint32_t last){
    return connected&&gotReport&&uint32_t(now-last)<FAILSAFE_MS;
}
} // namespace rc20

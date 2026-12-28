#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "ReceiverCore.h"

class Pca9685Pair {
public:
    static constexpr int SDA_PIN=21,SCL_PIN=22,OE_PIN=26;
    static constexpr uint8_t ADDR0=0x40,ADDR1=0x41;
    static constexpr float OSC0_HZ=25000000,OSC1_HZ=25000000;
    bool init(){
        // External pull-up on OE is mandatory: disabled when ESP32 resets.
        pinMode(OE_PIN,INPUT_PULLUP);
        digitalWrite(OE_PIN,HIGH);pinMode(OE_PIN,OUTPUT);
        disable();
        if(!Wire.begin(SDA_PIN,SCL_PIN,400000))return false;
        Wire.setTimeOut(5);
        if(!beginChip(ADDR0,OSC0_HZ)||!beginChip(ADDR1,OSC1_HZ))return false;
        std::array<uint16_t,rc20::N> zero{};
        return send(zero);
    }
    void disable(){digitalWrite(OE_PIN,HIGH);}
    void enable(){digitalWrite(OE_PIN,LOW);}
    bool send(const std::array<uint16_t,rc20::N>& pulses){
        // Four channels per transaction; unused channels 21..32 forced FULL_OFF.
        for(int bank=0;bank<2;bank++){
            uint8_t addr=bank?ADDR1:ADDR0;
            float clock=bank?OSC1_HZ:OSC0_HZ;
            int prescale=std::lround(clock/(4096*50.f))-1;
            float ticksPerUs=clock/(prescale+1)/1000000.f;
            for(int start=0;start<16;start+=4){
                Wire.beginTransmission(addr);Wire.write(uint8_t(0x06+4*start));
                for(int j=0;j<4;j++){
                    int i=bank*16+start+j;
                    int us=i<rc20::N?pulses[i]:0;
                    uint16_t ticks=us?uint16_t(std::lround(us*ticksPerUs)):0;
                    Wire.write(uint8_t(0));Wire.write(uint8_t(0));
                    Wire.write(uint8_t(ticks&0xff));Wire.write(uint8_t(us?(ticks>>8)&0xf:0x10));
                }
                if(Wire.endTransmission()!=0){disable();return false;}
            }
        }
        return true;
    }
private:
    bool reg(uint8_t address,uint8_t r,uint8_t v){
        Wire.beginTransmission(address);Wire.write(r);Wire.write(v);
        return Wire.endTransmission()==0;
    }
    bool beginChip(uint8_t a,float oscillator){
        uint8_t prescale=uint8_t(std::lround(oscillator/(4096*50.f))-1);
        if(!reg(a,0x00,0x30)||!reg(a,0xFE,prescale)||!reg(a,0x01,0x04)||!reg(a,0x00,0x20))return false;
        delay(1);
        return reg(a,0x00,0xA0);
    }
};

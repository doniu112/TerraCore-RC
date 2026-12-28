#pragma once
#include "ReceiverCore.h"
#include <cJSON.h>
#include <cstdlib>

namespace rc20 {
inline cJSON* item(cJSON* o,const char* k){return cJSON_GetObjectItemCaseSensitive(o,k);}
inline bool integer(cJSON* o,const char* k,int lo,int hi,int& v){
    cJSON* j=item(o,k);if(!cJSON_IsNumber(j)||!std::isfinite(j->valuedouble)||
        j->valuedouble<lo||j->valuedouble>hi||std::floor(j->valuedouble)!=j->valuedouble)return false;
    v=int(j->valuedouble);return true;
}
inline bool boolean(cJSON* o,const char* k,bool& v){
    auto j=item(o,k);if(!cJSON_IsBool(j))return false;v=cJSON_IsTrue(j);return true;
}
inline bool str(cJSON* o,const char* k,char (&s)[25]){
    auto j=item(o,k);if(!cJSON_IsString(j)||!j->valuestring||std::strlen(j->valuestring)>24)return false;
    name(s,j->valuestring);return true;
}
inline bool parseConfig(const char* body,Config& out){
    cJSON* root=cJSON_ParseWithOpts(body,nullptr,true);
    if(!root)return false;
    bool ok=[&](){
        int v=0;
        if(!integer(root,"schema",1,1,v)||!integer(root,"active",0,P-1,v))return false;
        out.active=v;
        auto profiles=item(root,"profiles");
        if(!cJSON_IsArray(profiles)||cJSON_GetArraySize(profiles)!=P)return false;
        for(int p=0;p<P;p++){
            auto obj=cJSON_GetArrayItem(profiles,p);auto& prof=out.profiles[p];
            if(!str(obj,"name",prof.name))return false;
            auto channels=item(obj,"channels"),mixes=item(obj,"mixes");
            if(!cJSON_IsArray(channels)||cJSON_GetArraySize(channels)!=N||!cJSON_IsArray(mixes)||cJSON_GetArraySize(mixes)!=M)return false;
            for(int i=0;i<N;i++){
                auto j=cJSON_GetArrayItem(channels,i);auto& x=prof.ch[i];
                if(!str(j,"name",x.name)||!boolean(j,"reverse",x.reverse))return false;
#define READ(field,lo,hi) if(!integer(j,#field,lo,hi,v))return false; x.field=v
                READ(mode,0,MODE_COUNT-1);READ(a,0,INPUT_COUNT-1);READ(b,0,INPUT_COUNT-1);READ(shift,0,INPUT_COUNT-1);
                READ(min,900,2100);READ(center,900,2100);READ(max,900,2100);READ(safe,0,2100);
                READ(scale,0,100);READ(dead,0,50);READ(expo,0,100);READ(rampMs,0,10000);
                READ(timerMs,0,60000);READ(blinkMs,0,10000);READ(incrementMs,100,10000);
#undef READ
            }
            for(int i=0;i<M;i++){
                auto j=cJSON_GetArrayItem(mixes,i);auto& x=prof.mix[i];
                if(!boolean(j,"enabled",x.enabled))return false;
#define READ(field,lo,hi) if(!integer(j,#field,lo,hi,v))return false; x.field=v
                READ(source,0,N-1);READ(dest,0,N-1);READ(weight,-100,100);READ(shift,0,INPUT_COUNT-1);
#undef READ
            }
        }
        return valid(out);
    }();
    cJSON_Delete(root);return ok;
}
inline cJSON* encode(const Config& cfg){
    auto root=cJSON_CreateObject();if(!root)return nullptr;
    cJSON_AddNumberToObject(root,"schema",1);cJSON_AddNumberToObject(root,"active",cfg.active);
    auto profiles=cJSON_AddArrayToObject(root,"profiles");
    for(const auto& p:cfg.profiles){
        auto o=cJSON_CreateObject();cJSON_AddItemToArray(profiles,o);cJSON_AddStringToObject(o,"name",p.name);
        auto ch=cJSON_AddArrayToObject(o,"channels");
        for(const auto& x:p.ch){
            auto j=cJSON_CreateObject();cJSON_AddItemToArray(ch,j);cJSON_AddStringToObject(j,"name",x.name);
            cJSON_AddBoolToObject(j,"reverse",x.reverse);
#define ADD(field) cJSON_AddNumberToObject(j,#field,x.field)
            ADD(mode);ADD(a);ADD(b);ADD(shift);ADD(min);ADD(center);ADD(max);ADD(safe);
            ADD(scale);ADD(dead);ADD(expo);ADD(rampMs);ADD(timerMs);ADD(blinkMs);ADD(incrementMs);
#undef ADD
        }
        auto mix=cJSON_AddArrayToObject(o,"mixes");
        for(const auto& x:p.mix){
            auto j=cJSON_CreateObject();cJSON_AddItemToArray(mix,j);cJSON_AddBoolToObject(j,"enabled",x.enabled);
#define ADD(field) cJSON_AddNumberToObject(j,#field,x.field)
            ADD(source);ADD(dest);ADD(weight);ADD(shift);
#undef ADD
        }
    }
    return root;
}
}

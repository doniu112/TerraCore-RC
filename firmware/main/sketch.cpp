#include <Arduino.h>
#include <Bluepad32.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include "ReceiverCore.h"
#include "Pca9685.h"
#include "ConfigJson.h"
#include "WebUi.h"
#include "LightPanel.h"

using namespace rc20;
namespace {
constexpr uint32_t MAGIC=0x52433230, VERSION=1;
constexpr int CONTROL_PERIOD=10;
struct Saved {uint32_t magic=MAGIC,version=VERSION;Config cfg{};};
struct Status {
    bool connected=false, fresh=false, armed=false, fault=false, dirty=true, pending=false,saving=false;
    uint8_t active=0,controllerCount=0;
    uint32_t age=0;
    std::array<uint16_t,N> pulses{};
    Pad pad{};
};
Config cfg,visibleCfg,pendingCfg;
Status status{};
LightPanel lights;
uint32_t session=0,revision=0;
bool sessionOpen=false;
void take();void give();
void invalidatePanel(){
    take();lights.mask=0;sessionOpen=false;give();
}
SemaphoreHandle_t lock=nullptr;
bool pending=false,savedAck=false,saving=false;
bool dirty=true,fault=false,armed=false,gotReport=false;
uint32_t lastReport=0,lastTick=0,armStart=0;
bool armTiming=false,armRelease=false,armReady=false;
Pad pad{};
ControllerPtr pads[BP32_MAX_GAMEPADS]{};
Engine engine;
Pca9685Pair pwm;
WebServer server(80);

void take(){xSemaphoreTake(lock,portMAX_DELAY);}
void give(){xSemaphoreGive(lock);}
void disarm(){if(armed)invalidatePanel();armed=false;engine.reset();armTiming=false;armRelease=false;armReady=false;}
void onConnect(ControllerPtr c){
    for(auto& slot:pads)if(!slot){slot=c;break;}
    gotReport=false;pad={};disarm();
}
void onDisconnect(ControllerPtr c){
    for(auto& slot:pads)if(slot==c)slot=nullptr;
    gotReport=false;pad={};disarm();
}
Pad sample(ControllerPtr c){
    Pad p{};
    p.v[LX]=clamp(c->axisX()/512.f);p.v[LY]=clamp(c->axisY()/512.f);
    p.v[RX]=clamp(c->axisRX()/512.f);p.v[RY]=clamp(c->axisRY()/512.f);
    p.v[LT]=clamp(c->brake()/1023.f,0,1);p.v[RT]=clamp(c->throttle()/1023.f,0,1);
    p.v[A]=c->a();p.v[B]=c->b();p.v[X]=c->x();p.v[Y]=c->y();p.v[LB]=c->l1();p.v[RB]=c->r1();
    auto d=c->dpad();p.v[UP]=(d&0x01)!=0;p.v[DOWN]=(d&0x02)!=0;
    p.v[RIGHT]=(d&0x04)!=0;p.v[LEFT]=(d&0x08)!=0;
    p.v[L3]=(c->buttons()&0x0100)!=0;p.v[R3]=(c->buttons()&0x0200)!=0;
    return p;
}
bool loadConfig(){
    Preferences nvs;
    if(!nvs.begin("rc20",true))return false;
    Saved blob{};
    bool good=nvs.getBytesLength("config")==sizeof(blob)&&
              nvs.getBytes("config",&blob,sizeof(blob))==sizeof(blob)&&
              blob.magic==MAGIC&&blob.version==VERSION&&valid(blob.cfg);
    nvs.end();if(good)cfg=blob.cfg;return good;
}
bool persist(const Config& config){
    Preferences nvs;if(!nvs.begin("rc20",false))return false;
    Saved blob{};blob.cfg=config;
    bool good=nvs.putBytes("config",&blob,sizeof(blob))==sizeof(blob);
    nvs.end();return good;
}
void json(int code,const char* body){server.sendHeader("Cache-Control","no-store");server.send(code,"application/json",body);}
void sendObject(cJSON* o){
    char* s=o?cJSON_PrintUnformatted(o):nullptr;
    if(s){json(200,s);cJSON_free(s);}else json(503,"{\"error\":\"Brak pamieci\"}");
    cJSON_Delete(o);
}
void webTask(void*){
    server.on("/",HTTP_GET,[]{server.sendHeader("Cache-Control","no-store");server.send_P(200,"text/html; charset=utf-8",WEB_UI);});
    server.on("/api/config",HTTP_GET,[]{
        static Config copy;take();copy=visibleCfg;give();sendObject(encode(copy));
    });
    server.on("/api/config",HTTP_POST,[]{
        String body=server.arg("plain");
        if(body.length()>48000){json(413,"{\"error\":\"Za duzy JSON\"}");return;}
        static Config candidate;
        if(!parseConfig(body.c_str(),candidate)){json(400,"{\"error\":\"Nieprawidlowy format lub zakres parametrow\"}");return;}
        take();bool allowed=!sessionOpen&&!status.armed&&!pending&&!saving&&!savedAck;
        if(allowed){pendingCfg=candidate;pending=true;}give();
        if(!allowed){json(409,"{\"error\":\"Najpierw rozbroj odbiornik i poczekaj\"}");return;}
        json(202,"{\"queued\":true}");
    });
    server.on("/api/save",HTTP_POST,[]{
        static Config copy;
        take();bool allowed=!sessionOpen&&!status.armed&&status.dirty&&!pending&&!saving&&!savedAck;
        if(allowed){saving=true;copy=visibleCfg;}give();
        if(!allowed){json(409,"{\"error\":\"Zapis tylko po zmianie, po rozbrojeniu i zastosowaniu konfiguracji\"}");return;}
        bool good=persist(copy);
        take();saving=false;if(good)savedAck=true;give();
        if(good)json(200,"{\"saved\":true}");else json(500,"{\"error\":\"Nie zapisano NVS\"}");
    });
    server.on("/api/light",HTTP_POST,[]{
        String body=server.arg("plain");
        if(body.length()>160){json(413,"{}");return;}
        cJSON* j=cJSON_ParseWithOpts(body.c_str(),nullptr,true);
        int key=0,token=0,rev=0,profile=0;bool on=false;
        bool ok=j&&integer(j,"key",0,12,key)&&integer(j,"session",1,2147483647,token)
            &&integer(j,"revision",0,2147483647,rev)&&integer(j,"profile",0,3,profile)&&boolean(j,"on",on);
        cJSON_Delete(j);
        if(!ok){json(400,"{}");return;}
        take();
        bool accepted=sessionOpen&&session==uint32_t(token)&&revision==uint32_t(rev)
            &&status.armed&&status.fresh&&!status.fault&&!pending&&!saving&&!savedAck
            &&status.active==profile&&!status.dirty&&
            lights.command(key,on,millis(),LightPanel::available(visibleCfg.profiles[profile]));
        if(accepted)revision=(revision+1)&0x7fffffff;
        give();
        if(accepted)json(200,"{\"ok\":true}");else json(409,"{}");
    });
    server.on("/api/state",HTTP_GET,[]{
        Status s;take();
        uint32_t token=sessionOpen?session:0,rev=revision;
        uint16_t mask=lights.mask,allowed=LightPanel::available(visibleCfg.profiles[visibleCfg.active]);
        s=status;s.pending=pending;s.saving=saving||savedAck;give();
        auto o=cJSON_CreateObject();
        cJSON_AddNumberToObject(o,"panel",2);cJSON_AddNumberToObject(o,"lights",mask);
        cJSON_AddNumberToObject(o,"available",allowed);cJSON_AddNumberToObject(o,"session",token);
        cJSON_AddNumberToObject(o,"revision",rev);
        cJSON_AddBoolToObject(o,"connected",s.connected);cJSON_AddBoolToObject(o,"fresh",s.fresh);
        cJSON_AddBoolToObject(o,"armed",s.armed);cJSON_AddBoolToObject(o,"fault",s.fault);
        cJSON_AddBoolToObject(o,"dirty",s.dirty);cJSON_AddBoolToObject(o,"pending",s.pending);cJSON_AddBoolToObject(o,"saving",s.saving);
        cJSON_AddNumberToObject(o,"active",s.active);cJSON_AddNumberToObject(o,"controllerCount",s.controllerCount);
        cJSON_AddNumberToObject(o,"age",s.age);
        auto a=cJSON_AddArrayToObject(o,"pulses");for(auto v:s.pulses)cJSON_AddItemToArray(a,cJSON_CreateNumber(v));
        auto b=cJSON_AddArrayToObject(o,"inputs");for(float v:s.pad.v)cJSON_AddItemToArray(b,cJSON_CreateNumber(v));
        sendObject(o);
    });
    server.onNotFound([](){json(404,"{\"error\":\"Nie znaleziono\"}");});
    server.begin();for(;;){server.handleClient();vTaskDelay(pdMS_TO_TICKS(5));}
}
} // namespace

void setup(){
    Serial.begin(115200);
    fault=!pwm.init();
    lock=xSemaphoreCreateMutex();
    if(!lock){pwm.disable();while(true)delay(100);}
    cfg=defaults();dirty=!loadConfig();visibleCfg=cfg;status.dirty=dirty;status.fault=fault;
    BP32.setup(&onConnect,&onDisconnect);
    BP32.enableVirtualDevice(false);
    // Allow re-pairing when needed; never forget bonding automatically.
    WiFi.mode(WIFI_AP);
    char password[17];snprintf(password,sizeof password,"RC20-%08lX",(unsigned long)esp_random());
    if(WiFi.softAP("RC20-CONFIG",password)){
        Serial.printf("\nRC20 WiFi: RC20-CONFIG\nPassword: %s\nIP: %s\n",password,WiFi.softAPIP().toString().c_str());
        if(xTaskCreatePinnedToCore(webTask,"rc20web",32768,nullptr,1,nullptr,0)!=pdPASS)
            Serial.println("Web task failed; use serial diagnostics.");
    }
    Serial.printf("RC20 boot: %s / %s\n",fault?"I2C FAULT":"PWM OK",dirty?"UNSAVED - OE HIGH":"CONFIG LOADED");
}

void loop(){
    bool updated=BP32.update();
    uint32_t now=millis();
    int count=0;ControllerPtr chosen=nullptr;
    for(auto c:pads)if(c&&c->isConnected()){count++;if(c->isGamepad())chosen=c;}
    bool connected=count==1&&chosen;
    if(armed&&!fresh(connected,gotReport,now,lastReport))disarm();
    if(updated&&connected&&chosen->hasData()){pad=sample(chosen);lastReport=now;gotReport=true;}
    if(!connected){gotReport=false;pad={};}
    bool live=fresh(connected,gotReport,now,lastReport);
    if(!live&&armed)disarm();
    if(!live){armTiming=false;armRelease=false;armReady=false;pad={};}
    take();
    if(pending&&!armed){cfg=pendingCfg;visibleCfg=cfg;pending=false;dirty=true;disarm();pwm.disable();}
    if(savedAck&&!armed){savedAck=false;dirty=false;disarm();}
    bool saveBusy=saving;
    give();
    // L1+R1+B (DualSense L1+R1+Circle) is an immediate software stop.
    bool shoulders=pad.on(LB)&&pad.on(RB);
    bool stop=shoulders&&pad.on(B);
    bool armCombo=shoulders&&pad.on(Y);
    bool other=false;for(int i=A;i<INPUT_COUNT;i++)if(i!=LB&&i!=RB&&i!=Y&&pad.on(i))other=true;
    if(stop||!live||dirty||fault||saveBusy)disarm();
    else if(!armed){
        if(!armCombo&&!shoulders&&!pad.on(Y)&&!other&&pad.neutral()&&!armRelease)armReady=true;
        if(armReady&&armCombo&&pad.neutral()&&!other){
            if(!armTiming){armTiming=true;armStart=now;}
            if(uint32_t(now-armStart)>=1000)armRelease=true;
        }else if(!armRelease)armTiming=false;
        if(armRelease){
            if(!pad.neutral()||other||uint32_t(now-armStart)>3000){disarm();}
            else if(!pad.on(LB)&&!pad.on(RB)&&!pad.on(Y)){
                engine.reset();
                take();
                if(!pending&&!saving&&!savedAck&&!dirty&&!fault){
                    armed=true;sessionOpen=true;session=(esp_random()&0x7ffffffe)+1;revision=0;lights.mask=0;
                }
                give();armTiming=false;armRelease=false;armReady=false;
            }
        }
    }
    uint32_t dt=now-lastTick;
    if(dt>=CONTROL_PERIOD){
        lastTick=now;auto output=engine.step(cfg.profiles[cfg.active],pad,now,dt,armed);
        if(armed){
            take();lights.tick(now);lights.overlay(cfg.profiles[cfg.active],output,now);give();
        }
        if(dirty||fault||saveBusy){pwm.disable();output.fill(0);}
        else if(!pwm.send(output)){fault=true;disarm();pwm.disable();output.fill(0);}
        else pwm.enable();
        take();
        status.connected=connected;status.fresh=live;status.armed=armed;status.fault=fault;status.dirty=dirty;
        status.active=cfg.active;status.controllerCount=count;status.age=gotReport?now-lastReport:0;
        status.pulses=output;status.pad=pad;
        give();
    }
    delay(1);
}

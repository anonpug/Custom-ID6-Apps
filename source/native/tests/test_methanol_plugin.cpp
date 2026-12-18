// SPDX-License-Identifier: MIT
// Exercise the real PluginApp handlers with the upstream host dispatcher.
// No socket, worker, vehicle, SDK library or preference file is opened.
#include "bmw_list.h"
#include "methanol_ui.h"
#include <stdio.h>
#include <stdlib.h>

uint64_t hmi_test_now=10000;
HmiTestWrite hmi_test_writes[4096];
unsigned hmi_test_write_count=0;
static uint64_t bd_mono_ms(){return hmi_test_now;}
static me_state *state;
static bool stationary;
static unsigned saves, ticks, ring, incoming;

#define METHANOL_NATIVE_H
class MEthanolNative {
public:
    me_state state;
    MEthanolNative(const char*,const char*,unsigned){me_init(&state);::state=&state;}
    void monitorPark(){}
    void invalidatePark(uint64_t){stationary=false;}
    bool readPark(uint64_t)const{return stationary;}
    bool verified(uint64_t)const{return stationary;}
    void init(){}
    void shutdown(){}
    void context(bool v,bool f,bool p,bool d,bool b,uint64_t now){me_context_mode(&state,v,f,p,d,b,now);}
    bool save(){++saves;return true;}
    void receive(uint64_t now){
        if(!incoming)return;
        me_sample e={(double)incoming,now,1},l={30,now,1};
        me_samples(&state,now,now,e,l);
        incoming=0;
    }
    void tick(uint64_t){++ticks;}
    bool needs_reap()const{return false;}
};

#define DASH_CTL_H
struct DashConfig {const char *name,*program,*pack;unsigned control,status,surface;};
class DashCtl {
    bool blocked;
public:
    void init(bmw::PluginApp*,const DashConfig&){blocked=false;}
    bool available()const{return true;}
    bool contextBlocked()const{return blocked;}
    void focus(bool in){if(in)blocked=false;}
    void pageShown(){}
    void pageHidden(){}
    void pageSwitched(){}
    void settings(bool){}
    bool reversing()const{return false;}
    void onGear(const char*){}
    void onPdc(const char*){}
    void onContext(const char* s){blocked=!strcmp(s,"outside");}
    void tick(){}
    void shutdown(){}
    bool wantsFastTick()const{return false;}
    void text(unsigned,const char*){}
    void image(unsigned model,unsigned value){if(value==56102)ring=model;}
};
static void dash_narrow(const bmw::BasicString<unsigned short>& v,char *out,size_t size){
    size_t i=0;for(;i+1<size&&v.raw()[i];++i)out[i]=(char)v.raw()[i];out[i]=0;
}
#define DEBUG_TRACE_H
static void trace_start(const char*){}
static void trace_stop(){}
struct HmiTraceCall {HmiTraceCall(const char*,const char*,void*,unsigned,bool){}};
template<class T>static void trace_update(bmw::PluginApp *app,const char*,unsigned id,const T& v){
    app->updateModel(id,v);
}
// A gear notification alone must never grant Park.
#define TEST_GEAR_EVENT "{\"gear\":3}"
#define ME_DRIVE_CDS_PAYLOAD "host-drive"
#define ME_COLLECTOR_PORT 61001
#define ME_SCREEN_CONTROL_PORT 61002
#define ME_SCREEN_STATUS_PORT 61003
#define ME_SCREEN_SURFACE 0
#include "../src/methanol.cpp"

int main(){
    const unsigned short nonAscii[]={0x100,0};
    const unsigned short extended[]={'P','X',0};
    assert(!cdsMatches(nonAscii,"?")&&!cdsMatches(extended,"P"));
    assert(!cdsMatches(extended,"")&&!cdsMatches(0,"P"));
    bmw::IDispatcher dispatcher;bmw::Bundle b;
    bmw::PluginApp& app=*pluginAppInfo.create(dispatcher,"host",b,b);
    assert(app.onInit());
    app.event(100,11,true);app.event(100,1,true);app.advance(10100);
    app.event(0,1000,false);app.advance(10200);assert(state->prefs.target==40);
    assert(app.cds("driving.gear",TEST_GEAR_EVENT)&&app.cds("sensors.PDCStatus","{\"PDCStatus\":2}"));
    assert(!state->parked&&!state->blocked);
    app.event(0,1000,false);
    assert(app.cds("sensors.fuel","{\"fuel\":{\"range\":512,\"reserve\":0,\"tanklevel\":45}}"));
    assert(!me_get(state,hmi_test_now).has_level);
    stationary=true;app.advance(10300);assert(state->parked);
    app.cds("driving.gear","{\"gear\":3}extra");assert(!state->parked&&!state->drive_view);
    app.cds("driving.gear",TEST_GEAR_EVENT);assert(!state->parked);stationary=true;app.advance(10400);assert(state->parked);
    app.event(0,1000,false);
    app.cds("sensors.PDCStatus","{\"PDCStatus\":1}");assert(state->blocked);
    app.cds("driving.gear","{\"gear\":2}");assert(!state->parked);
    app.cds("sensors.PDCStatus","{\"PDCStatus\":2}");assert(!state->blocked);
    app.event(0,1000,false);
    app.cds("driving.gear",TEST_GEAR_EVENT);
    stationary=true;app.advance(10500);
    const char *invalid[]={"", "{\"PDCStatus\":3}", "{\"error\":0}", "{\"PDCStatus\":2}x", "-0"};
    for(unsigned i=0;i<sizeof invalid/sizeof invalid[0];++i){
        app.cds("sensors.PDCStatus",invalid[i]);assert(state->blocked);
        app.cds("sensors.PDCStatus","{\"PDCStatus\":0}");assert(!state->blocked);
    }
    app.event(0,1104,false);app.advance(10700);assert(ring==354);
    assert(state->prefs.target==40);
    app.event(0,1000,false); // canceled when Plan takes focus before dispatch
    app.event(521,11,true);app.event(521,1,true);
    app.event(0,1008,false);app.event(100,1,false);app.event(100,11,false);
    app.event(0,1004,false); // wrong page
    app.advance(10800);assert(state->prefs.target==41&&!saves&&!hmi_test_write_count);
    app.advance(12400);assert(saves==1&&hmi_test_write_count==4);
    for(unsigned i=0;i<6;i++)app.event(0,1008,false);
    app.advance(12500);assert(state->prefs.target==45);
    app.cds("sensors.PDCStatus","1");app.advance(12600);
    assert(state->blocked&&state->prefs.target==45);
    app.cds("sensors.PDCStatus","0");app.event(0,1008,false);
    app.cds("hmi.graphicalContext","outside");app.event(0,1008,false);
    app.advance(12700);assert(state->blocked&&state->prefs.target==45);
    app.event(521,1,false);app.event(521,11,false);
    app.event(100,11,true);app.event(100,1,true);
    app.cds("driving.gear","host-drive");assert(state->drive_view);
    app.event(0,1000,false);app.advance(12800);assert(state->prefs.target==45);
    app.cds("hmi.graphicalContext","changed");assert(!state->drive_view);
    app.cds("sensors.PDCStatus","1");app.cds("sensors.PDCStatus","0");
    assert(!state->drive_view);
    app.event(100,1,true);assert(state->drive_view);
    // A page must publish only its own models and stop writing when stable.
    app.cds("driving.gear",TEST_GEAR_EVENT);
    stationary=true;app.advance(13100);
    app.event(100,11,false);
    const unsigned pages[]={520,522,523,524,525,526,527,528};
    const unsigned counts[]={1,4,5,4,3,3,1,14};
    for(unsigned i=0;i<sizeof pages/sizeof pages[0];++i){
        unsigned start=hmi_test_write_count;
        app.event(pages[i],11,true);app.event(pages[i],1,true);
        // Duplicate notifications must not indefinitely postpone the first labels.
        for(unsigned repeat=0;repeat<4;++repeat){
            app.advance(hmi_test_now+500);
            app.event(pages[i],11,true);app.event(pages[i],1,true);
        }
        app.advance(hmi_test_now+200);
        assert(hmi_test_write_count-start==counts[i]);
        for(unsigned j=start+3;j<hmi_test_write_count;++j)
            assert(hmi_test_writes[j].at>hmi_test_writes[j-3].at);
        app.advance(hmi_test_now+1000);
        assert(hmi_test_write_count-start==counts[i]);
        app.event(pages[i],11,false);
    }
    app.event(523,11,true);app.event(523,1,true);
    state->prefs.capacity=60;
    assert(app.cds("sensors.fuel","{\"fuel\":{\"range\":512,\"reserve\":0,\"tanklevel\":45}}"));
    assert(me_get(state,hmi_test_now).from_idrive);
    app.cds("sensors.fuel","{}");assert(!me_get(state,hmi_test_now).from_idrive);
    incoming=30;app.advance(hmi_test_now+100);
    app.event(0,1024,false);incoming=31;app.advance(hmi_test_now+100);
    assert(!state->active_confirmed);
    app.event(0,1024,false);app.event(0,1025,false);app.event(0,1026,false);
    app.advance(hmi_test_now+100);
    assert(me_get(state,hmi_test_now).phase==ME_READY);
    app.advance(hmi_test_now+2400);
    app.event(0,1024,false);app.event(0,1026,false);incoming=31;
    app.advance(hmi_test_now+100);
    assert(!state->active_confirmed&&!state->tank_confirmed);
    app.event(0,1024,false);app.event(0,1026,false);app.advance(hmi_test_now+100);
    assert(me_get(state,hmi_test_now).phase==ME_READY);
    app.event(521,11,true);app.event(521,1,true);
    app.event(0,1005,false);incoming=32;app.advance(hmi_test_now+100);
    assert(!state->locked&&!state->active_confirmed&&!state->prefs.history_count);
    app.event(0,1008,false);
    double previous=state->prefs.target;
    stationary=false;app.advance(hmi_test_now+100);
    assert(!state->parked&&!state->drive_view&&state->prefs.target==previous);
    stationary=true;app.advance(hmi_test_now+100);
    assert(state->parked&&!state->tank_confirmed);
    // Alternate focus-first and visibility-first handoffs under controller load.
    // No queued action may cross a handoff or camera interruption.
    app.event(523,11,false);app.event(521,11,false);
    const double target=state->prefs.target;
    const unsigned writes=hmi_test_write_count;
    for(unsigned cycle=0;cycle<1000;++cycle){
        if(cycle%2)app.event(100,1,true);
        app.event(100,11,true);
        if(!(cycle%2))app.event(100,1,true);
        app.event(0,1100+cycle%6,false);
        app.advance(hmi_test_now+100);
        assert(ring==350+cycle%6);
        app.event(0,1000,false);
        app.event(521,11,true);app.event(521,1,true);
        app.event(100,1,false);app.event(100,11,false);
        for(unsigned j=0;j<20;++j)app.event(0,1008,false);
        app.cds("sensors.PDCStatus","1");
        app.advance(hmi_test_now+100);
        app.cds("sensors.PDCStatus","2");
        app.event(521,11,false);
        assert(!state->locked&&state->prefs.target==target);
    }
    assert(hmi_test_write_count==writes);
    unsigned before=ticks;app.onFinalize();app.advance(hmi_test_now+3000);assert(ticks==before);
    pluginAppInfo.destroy(&app);
    puts("MEthanol dispatcher, rotary focus, write budget and preemption passed");
}

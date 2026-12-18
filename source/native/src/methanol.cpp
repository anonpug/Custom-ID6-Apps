/* SPDX-License-Identifier: MIT */
/* Native PluginApp candidate for CalgonDD/Custom-ID6-Apps. Requires verified
 * transmission Park and zero speed plus maintainer-reserved ports before a target build. */
#ifndef HMI_RESCUE_APP
#define HMI_RESCUE_APP "MEthanol"
#endif
#include "plugin_factory.h"
#include "methanol_native.h"
#include "debug_trace.h"
#include "hmi_deadline.h"
#include "dash_models_MEthanol.h"
#include "dash_ctl.h"
#include <stdlib.h>
#ifdef ME_TARGET_CONFIG
#include ME_TARGET_CONFIG
#endif
#ifdef ME_TARGET_CONFIG
#if !defined(__QNXNTO__) || !defined(__arm__) || __GNUC__ != 4 || __GNUC_MINOR__ != 4 || __GNUC_PATCHLEVEL__ != 2 || defined(__clang__)
#error The reviewed target build requires QNX ARM GCC 4.4.2
#endif
#if ME_SCREEN_SURFACE <= 0 || ME_SCREEN_SURFACE > 2147483647
#error dash-screen requires a nonzero surface representable by atoi
#endif
#endif
#ifndef ME_COLLECTOR_PORT
#error Reserve a nonconflicting ME_COLLECTOR_PORT with upstream first
#endif
#if !defined(ME_SCREEN_CONTROL_PORT) || !defined(ME_SCREEN_STATUS_PORT) || !defined(ME_SCREEN_SURFACE)
#error Reserve ME_SCREEN_CONTROL_PORT, ME_SCREEN_STATUS_PORT and ME_SCREEN_SURFACE with upstream first
#endif
#if ME_COLLECTOR_PORT < 1024 || ME_COLLECTOR_PORT > 65535 || ME_SCREEN_CONTROL_PORT < 1024 || ME_SCREEN_CONTROL_PORT > 65535 || ME_SCREEN_STATUS_PORT < 1024 || ME_SCREEN_STATUS_PORT > 65535
#error MEthanol UDP ports must be in the nonprivileged range
#endif
#if ME_COLLECTOR_PORT == ME_SCREEN_CONTROL_PORT || ME_COLLECTOR_PORT == ME_SCREEN_STATUS_PORT || ME_SCREEN_CONTROL_PORT == ME_SCREEN_STATUS_PORT
#error MEthanol UDP ports must be distinct
#endif
// Known assignments from test_upstream_ports.py, the diagnostic lease, AirPlay
// and screen_control.h. Passing this check does not reserve an unused number.
#define ME_PORT_IN_USE(p) (((p)>=42860 && (p)<=42866) || (p)==42868 || (p)==42869 || \
    ((p)>=42871 && (p)<=42886) || ((p)>=42889 && (p)<=42897) || (p)==42903 || \
    ((p)>=42905 && (p)<=42916) || ((p)>=42920 && (p)<=42928) || (p)==56311)
#if ME_PORT_IN_USE(ME_COLLECTOR_PORT) || ME_PORT_IN_USE(ME_SCREEN_CONTROL_PORT) || ME_PORT_IN_USE(ME_SCREEN_STATUS_PORT)
#error MEthanol port conflicts with an existing service
#endif
#undef ME_PORT_IN_USE
#if ME_SCREEN_SURFACE == 256 || (ME_SCREEN_SURFACE >= 1280 && ME_SCREEN_SURFACE <= 1282) || \
    (ME_SCREEN_SURFACE >= 1301 && ME_SCREEN_SURFACE <= 1306) || \
    (ME_SCREEN_SURFACE >= 1308 && ME_SCREEN_SURFACE <= 1315) || ME_SCREEN_SURFACE == 1317
#error MEthanol surface conflicts with an existing display
#endif
namespace {
// dash_narrow uses a 160-byte buffer. Never allow a truncated prefix or an
// empty CDS event to stand in for a verified gear.
#ifdef ME_DRIVE_CDS_PAYLOAD
typedef char DrivePayloadFits[(sizeof(ME_DRIVE_CDS_PAYLOAD)>1 && sizeof(ME_DRIVE_CDS_PAYLOAD)<=160)?1:-1];
#endif
static bool cdsMatches(const unsigned short *raw,const char *expected){
    if(!raw||!*expected)return false;
    for(;*expected;++expected,++raw)
        if(*raw!=static_cast<unsigned char>(*expected))return false;
    return *raw==0;
}
const unsigned kPoll=0x4d455448u,kDataUpdate=0x40000003u;
const char kRootWorker[]="/var/opt/hmi/data/ID5/Plugins/MEthanol/mboost-collector-qnx";
const char kPrefs[]="/var/opt/hmi/data/ID5/MEthanol.prefs";
const DashConfig kDash={"MEthanol","/var/opt/hmi/data/ID5/Plugins/MEthanol/dash-screen-qnx","/var/opt/hmi/data/ID5/Plugins/MEthanol/MEthanol_screen.pak",ME_SCREEN_CONTROL_PORT,ME_SCREEN_STATUS_PORT,ME_SCREEN_SURFACE};
const unsigned kPreset[]={30,40,50,60,85};
const unsigned kPages[]={100,520,521,522,523,524,525,526,527,528,529};
// Bit positions follow kPages. Confirm ethanol belongs to both Sources and Verify.
const unsigned kActionPages[]={
    1,1,1,1,1, 4,4,4,4, 32,32,32,32, 8,8, 16,16,16,16, 4,4,
    8,16,16,144,16,16,8,8, 4,4,4,4,4,4, 32,32,32,32,32,32,
    64,64,64,64,64,64, 128,128,128, 256,256,8
};
const unsigned kActions=sizeof kActionPages/sizeof kActionPages[0];
const unsigned kPageCount=sizeof kPages/sizeof kPages[0];
const unsigned kSettingsCount=29;
static double bound(double v,double lo,double hi){return v<lo?lo:v>hi?hi:v;}
// Upstream MHD uses 0 for clear. The dashboard and AirPlay use 2.
// Don't release camera priority on an unknown status or an unrelated number.
static bool pdcClear(const bmw::BasicString<unsigned short>&value){
    const unsigned short *p=value.raw();
    return cdsMatches(p,"0")||cdsMatches(p,"2")||
           cdsMatches(p,"{\"PDCStatus\":0}")||cdsMatches(p,"{\"PDCStatus\":2}");
}
}
class MEthanol:public bmw::PluginApp {
    MEthanolNative native_;DashCtl dash_;unsigned generation_,visible_,focused_;bool park_,drive_,pdc_,drive_paused_,registered_,scheduled_,save_pending_,save_failed_;uint64_t settle_,quiet_;unsigned pending_[16],pending_count_,knob_,history_;char shown_[kSettingsCount][96];unsigned chart_shown_[12];
    bool main()const{return (visible_&1u)!=0;}
    bool settings()const{return (visible_&~1u)!=0;}
    bool active()const{return (visible_&focused_)!=0;}
    bool editable()const{return active()&&park_&&native_.verified(bd_mono_ms())&&!pdc_&&!dash_.contextBlocked();}
    // Forward-gear observation only on the dashboard or Live Data page (state 528).
    void context(){const bool view=drive_&&!drive_paused_&&((visible_&focused_)&(1u|(1u<<9)));native_.context(visible_!=0,active(),park_,view,pdc_||dash_.contextBlocked(),bd_mono_ms());}
    void schedule(){if(scheduled_)return;scheduled_=true;bmw::Parcel d;d.writeUInt32(kPoll);d.writeUInt32(generation_);post(bmw::Message(kDataUpdate,d),100u);}
    void invalidate(){pending_count_=0;context();}
    template<unsigned I>bool show(const bmw::Parcel&e){
        bool b;if(!PAGE_BOOL(e,b))return true;
        const unsigned bit=1u<<I;
        if(b&&(visible_&bit)&&!(drive_paused_&&focused_==bit))return true;
        if(!b&&!(visible_&bit)&&focused_!=bit)return true;
        if(b){visible_|=bit;if(focused_==bit)drive_paused_=false;}
        else{
            visible_&=~bit;
            if(focused_==bit){focused_=0;pending_count_=0;}
        }
        if(I==0){if(b)dash_.pageShown();else{dash_.focus(false);dash_.pageHidden();}}
        dash_.settings(settings());settle_=bd_mono_ms()+1500u;context();schedule();return true;
    }
    template<unsigned I>bool focus(const bmw::Parcel&e){
        bool b;if(!PAGE_BOOL(e,b))return true;
        const unsigned bit=1u<<I;
        // A late focus-out from the previous page must not cancel a new press.
        if(!b&&focused_!=bit)return true;
        if(b&&focused_==bit&&!drive_paused_&&!dash_.contextBlocked())return true;
        if(!b||focused_!=bit)pending_count_=0;
        if(focused_==1u&&I!=0)dash_.focus(false);
        focused_=b?bit:0;
        if(I==0)dash_.focus(b&&!pdc_);
        if(b){drive_paused_=false;dash_.pageSwitched();settle_=bd_mono_ms()+1500u;}
        context();schedule();return true;
    }
    template<unsigned A>bool action(const bmw::Parcel&){
        if(editable()&&(focused_&kActionPages[A])&&pending_count_<16u){
            pending_[pending_count_++]=A;quiet_=bd_mono_ms()+400u;schedule();
        }
        return true;
    }
    template<unsigned I>bool select(const bmw::Parcel&){
        if(main()&&focused_==1u&&!pdc_&&!dash_.contextBlocked()&&knob_!=I){knob_=I;schedule();}
        return true;
    }
    bool onGear(const bmw::BasicString<unsigned short>&v){
      char t[160];dash_narrow(v,t,sizeof t);dash_.onGear(t);
      bool drive=false;
#ifdef ME_DRIVE_CDS_PAYLOAD
      drive=cdsMatches(v.raw(),ME_DRIVE_CDS_PAYLOAD);
#endif
      // No CDS text grants Park. A gear event cancels queued changes until
      // a later pair of transmission and speed replies arrives.
      native_.invalidatePark(bd_mono_ms());
      native_.state.idrive.valid=0;
      park_=false;drive_=drive;invalidate();schedule();return true;
    }
    bool onPdc(const bmw::BasicString<unsigned short>&v){char t[160];dash_narrow(v,t,sizeof t);dash_.onPdc(t);const bool p=!pdcClear(v);if(p!=pdc_){
        pdc_=p;
        if(p)dash_.focus(false);
        else if(main()&&focused_==1u&&!dash_.contextBlocked())dash_.focus(true);
        invalidate();schedule();
      }return true;}
    bool onContext(const bmw::BasicString<unsigned short>&v){char t[300];dash_narrow(v,t,sizeof t);dash_.onContext(t);pending_count_=0;
      // On a context transition, stop non-Park observation until a new focus/visibility event.
      if(!park_&&drive_)drive_paused_=true;
      context();
      schedule();return true;}
    bool onFuel(const bmw::BasicString<unsigned short>&v){
        char t[256];dash_narrow(v,t,sizeof t);
        const uint64_t now=bd_mono_ms();
        const char *payload=cdsMatches(v.raw(),t)?t:"";
        me_state &s=native_.state;
        const me_view before=me_get(&s,now);
        me_idrive_fuel(&s,now,payload);
#if defined(ME_ENABLE_CDS_CAPACITY) && ME_ENABLE_CDS_CAPACITY
        me_capacity_observe(&s,now,payload);
#endif
        const me_view after=me_get(&s,now);
        if(before.from_idrive!=after.from_idrive||before.remaining!=after.remaining)discardTankActions();
        schedule();return true;
    }
    void discardTankActions(){
        unsigned n=0;
        for(unsigned i=0;i<pending_count_;++i)
            if(pending_[i]!=26&&pending_[i]!=5)pending_[n++]=pending_[i];
        pending_count_=n;
    }
    void registerData(){typedef bmw::Delegate<bool,const bmw::BasicString<unsigned short>&> D;D d;d.m_obj=this;d.m_exec=&D::execImpl<MEthanol,&MEthanol::onGear>;bmw::BasicString<char> gear("driving.gear");cdsAddPropertyChangedEventHandler(gear,0,d);d.m_exec=&D::execImpl<MEthanol,&MEthanol::onPdc>;bmw::BasicString<char> pdc("sensors.PDCStatus");cdsAddPropertyChangedEventHandler(pdc,0,d);d.m_exec=&D::execImpl<MEthanol,&MEthanol::onContext>;bmw::BasicString<char> ctx("hmi.graphicalContext");cdsAddPropertyChangedEventHandler(ctx,0,d);
      d.m_exec=&D::execImpl<MEthanol,&MEthanol::onFuel>;bmw::BasicString<char> fuel("sensors.fuel");cdsAddPropertyChangedEventHandler(fuel,0,d);
      registered_=true;}
    void applyOne(unsigned a,uint64_t now){if(!editable())return;me_state &s=native_.state;me_prefs p=s.prefs;double step=p.units?1.:0.3785411784;
      if(a<5)p.target=kPreset[a];else if(a==5){if(me_lock(&s,now))save_pending_=true;return;}else if(a==6){me_reset(&s,now);return;}
      else if(a==7||a==8)p.target=bound(p.target+(a==7?-1:1),0,100);
      else if(a==9||a==10)p.flex=bound(p.flex+(a==9?-1:1),p.gas+1,100);
      else if(a==11||a==12)p.gas=bound(p.gas+(a==11?-1:1),0,p.flex-1);
      else if(a==13||a==14||a==27||a==28){
        const double delta=(a==27||a==28)?(p.units?5.:3.785411784):step;
        p.capacity=bound(p.capacity+((a==13||a==27)?-delta:delta),0,200);
        if(p.capacity<1)p.capacity=(a==14||a==28)?1:0;
        if(p.fill>p.capacity)p.fill=p.capacity;
      }
      else if(a==15||a==16){me_manual(&s,0,bound((s.manual_remaining_set?s.manual_remaining:0)+(a==15?-step:step),0,p.capacity));return;}
      else if(a==17||a==18){me_manual(&s,1,bound((s.manual_ethanol_set?s.manual_ethanol:0)+(a==17?-1:1),0,100));return;}
      else if(a==19||a==20){if(p.capacity<=0)return;p.minimum=0;p.fill=bound(p.fill+(a==19?-step:step),p.capacity<step?p.capacity:step,p.capacity);}
      else if(a==21)p.units=!p.units;else if(a==22)p.ethanol_manual=!p.ethanol_manual;else if(a==23)p.level_manual=!p.level_manual;
      else if(a==24){me_confirm(&s,1,s.pump_confirmed,s.tank_confirmed,now);return;}
      else if(a==25){me_confirm(&s,s.active_confirmed,1,s.tank_confirmed,now);return;}
      else if(a==26){me_confirm(&s,s.active_confirmed,s.pump_confirmed,1,now);return;}
      else if(a==29){p.minimum=0;p.fill=0;} // full
      else if(a==30){p.minimum=0;if(p.fill==0&&p.capacity>0)p.fill=p.capacity<step?p.capacity:step;} // partial
      else if(a==31)p.minimum=1;
      else if(a==32||a==33)p.tolerance=(unsigned)bound((double)p.tolerance+(a==32?-1:1),0,10);
      else if(a==34){if(me_smart_target(&s,now))save_pending_=true;return;}
      else if(a>=35&&a<=40){if(me_profile(&s,(a-35)/2,(a-35)%2))save_pending_=true;return;}
      else if(a>=41&&a<=46){if(me_saved_target(&s,(a-41)/2,(a-41)%2))save_pending_=true;return;}
      else if(a==47){if(me_begin_verify(&s,now))save_pending_=true;return;}
      else if(a==48){if(me_verify_fill(&s,now))save_pending_=true;return;}
      else if(a==49){if(me_discard_fill(&s,now))save_pending_=true;return;}
      else if(a==50){if(history_>0)--history_;return;}
      else if(a==51){if(history_+1<p.history_count)++history_;return;}
      else if(a==52){if(me_capacity_accept(&s,now))save_pending_=true;return;}
      if(me_update_prefs(&s,&p))save_pending_=true;
    }
    void apply(uint64_t now){
      // Keep a bounded FIFO: rapid rotary/push events never overwrite a pending change.
      if(!editable()){pending_count_=0;return;}
      unsigned n=pending_count_>4u?4u:pending_count_;
      for(unsigned i=0;i<n;i++)applyOne(pending_[i],now);
      pending_count_-=n;memmove(pending_,pending_+n,pending_count_*sizeof pending_[0]);
    }
    template<unsigned N>
    void sendSettings(const unsigned (&ids)[N],const char values[][96],unsigned &budget){
        for(unsigned i=0;i<N&&budget;++i){
            char *cached=shown_[ids[i]-400u];
            if(!strcmp(values[i],cached))continue;
            trace_update(this,"MEthanol",ids[i],bmw::BasicString<char>(values[i]));
            memcpy(cached,values[i],sizeof values[i]);
            --budget;
        }
    }
    void settingsText(uint64_t now){
        const me_state &s=native_.state;
        const me_prefs &p=s.prefs;
        const double f=p.units?1.:1./3.785411784;
        const char *u=p.units?"L":"gal";
        unsigned budget=3;
        // Only format the focused page. Sources has the most labels (five).
        char v[5][96]={{0}};
        const me_view view=me_get(&s,now);
        switch(visible_&focused_){
        case 2: {
            const unsigned ids[]={410};
            snprintf(v[0],96,"%s",save_failed_?"Could not save preferences":(view.phase==ME_LOCKED?"Plan locked - reset to edit":"Parked only - check measured pump composition"));
            sendSettings(ids,v,budget);
            break;
        }
        case 4: {
            const unsigned ids[]={400, 405, 411, 412};
            snprintf(v[0],96,"Target E%.0f",p.target);
            if(p.minimum)snprintf(v[1],96,"Mode: minimum fill");else if(p.fill>0)snprintf(v[1],96,"Partial fill: %.1f %s",p.fill*f,u);else snprintf(v[1],96,"Mode: full tank");
            snprintf(v[2],96,"Tolerance: +/- %u pp",p.tolerance);
            if(view.phase==ME_READY||view.phase==ME_IMPOSSIBLE||view.phase==ME_ALREADY_IN_BAND)snprintf(v[3],96,"Achievable E%.1f - E%.1f",view.result.min_pct,view.result.max_pct);else snprintf(v[3],96,"Confirm inputs to see achievable range");
            sendSettings(ids,v,budget);
            break;
        }
        case 8: {
            const unsigned ids[]={402, 406, 427, 428};
            if(p.capacity>0)snprintf(v[0],96,"Tank %.1f %s",p.capacity*f,u);else snprintf(v[0],96,"Tank capacity not set");
            snprintf(v[1],96,"Units: %s",u);
            if(view.has_level&&p.capacity>0)snprintf(v[2],96,"Est. tank %.0f%% | %.1f %s",100*view.remaining/p.capacity,view.remaining*f,u);else snprintf(v[2],96,"Estimated tank level unavailable");
            double suggested=0;
#if defined(ME_ENABLE_CDS_CAPACITY) && ME_ENABLE_CDS_CAPACITY
            if(me_capacity_suggest(&s,now,&suggested))snprintf(v[3],96,"Suggested %.1f %s - check vehicle spec",suggested*f,u);else snprintf(v[3],96,"Auto estimate waiting - manual adjustment available");
#else
            (void)suggested;snprintf(v[3],96,"Auto estimate unavailable - enter capacity manually");
#endif
            sendSettings(ids,v,budget);
            break;
        }
        case 16: {
            const unsigned ids[]={403, 404, 407, 408, 409};
            if(s.manual_remaining_set)snprintf(v[0],96,"Manual level %.1f %s",s.manual_remaining*f,u);else snprintf(v[0],96,"Manual level not entered");
            if(s.manual_ethanol_set)snprintf(v[1],96,"Manual ethanol E%.0f",s.manual_ethanol);else snprintf(v[1],96,"Manual ethanol not entered");
            if(p.ethanol_manual||!view.has_ethanol)snprintf(v[2],96,"Ethanol: %s",p.ethanol_manual?"manual":"Live ethanol - waiting/unavailable");
            else snprintf(v[2],96,"Live ethanol E%.1f - check for override",view.ethanol);
            if(p.level_manual||!view.has_level)snprintf(v[3],96,"Fuel level: %s",p.level_manual?"manual":"waiting/unavailable");
            else snprintf(v[3],96,"%s %.1f / %.1f %s",view.from_idrive?"iDrive":"OBD estimate",view.remaining*f,p.capacity*f,u);
            snprintf(v[4],96,"Confirm active %s / pump %s / tank %s",s.active_confirmed?"yes":"no",s.pump_confirmed?"yes":"no",s.tank_confirmed?"yes":"no");
            sendSettings(ids,v,budget);
            break;
        }
        case 32: {
            const unsigned ids[]={401, 413, 414, 415};
            snprintf(v[0],96,"Flex E%.0f / gas E%.0f",p.flex,p.gas);
            for(unsigned i=0;i<3;i++){
                if(p.profile_mask&(1u<<i))snprintf(v[1+i],96,"Profile %u: gas E%u / flex E%u",i+1,p.profile_gas[i],p.profile_flex[i]);else snprintf(v[1+i],96,"Profile %u: empty",i+1);
            }
            sendSettings(ids,v,budget);
            break;
        }
        case 64: {
            const unsigned ids[]={416, 417, 418};
            for(unsigned i=0;i<3;i++){
                if(p.saved_mask&(1u<<i))snprintf(v[i],96,"Target %u: E%u",i+1,p.saved_target[i]);else snprintf(v[i],96,"Target %u: empty",i+1);
            }
            sendSettings(ids,v,budget);
            break;
        }
        case 128: {
            const unsigned ids[]={419, 420, 421};
            if(p.history_count){const me_fill_record &r=p.history[0];snprintf(v[0],96,"Predicted E%.1f (%s)",r.predicted_mp/1000.,r.status==ME_FILL_VERIFIED?"verified":r.status==ME_FILL_UNVERIFIED?"unverified":r.status==ME_FILL_MATCHED?"awaiting verification":"planned");if(r.status==ME_FILL_VERIFIED)snprintf(v[1],96,"Measured E%.1f | Delta %+.1f pp%s",r.measured_mp/1000.,((double)r.measured_mp-r.predicted_mp)/1000.,(r.measured_mp>r.predicted_mp?r.measured_mp-r.predicted_mp:r.predicted_mp-r.measured_mp)>p.tolerance*1000u?" - outside band":"");else snprintf(v[1],96,"Measured: %s",view.has_ethanol?"confirm fresh reading":"unavailable");}else{snprintf(v[0],96,"No saved plan");snprintf(v[1],96,"Lock a plan before refueling");}
            if(s.verifying&&view.has_ethanol)snprintf(v[1],96,"Measured E%.1f - %s",view.ethanol,s.active_confirmed?"confirmed":"confirm reading");
            snprintf(v[2],96,"Verification: %s",s.verifying?(p.ethanol_manual?"confirm measured manual value":me_stable(&s,now)?"stable - confirm measured value":"waiting for stable samples"):"start after refueling");
            sendSettings(ids,v,budget);
            break;
        }
        case 256: {
            const unsigned ids[]={422, 423, 424};
            if(p.history_count){if(history_>=p.history_count)history_=p.history_count-1;const me_fill_record &r=p.history[history_];snprintf(v[0],96,"Plan %u of %u | Predicted E%.1f",history_+1,p.history_count,r.predicted_mp/1000.);snprintf(v[1],96,"Flex %.1f %s / gas %.1f %s (planned)",r.flex_ml/1000.*f,u,r.gas_ml/1000.*f,u);if(r.status==ME_FILL_VERIFIED)snprintf(v[2],96,"Verified E%.1f | Delta %+.1f pp",r.measured_mp/1000.,((double)r.measured_mp-r.predicted_mp)/1000.);else snprintf(v[2],96,"%s",r.status==ME_FILL_UNVERIFIED?"Unverified":r.status==ME_FILL_MATCHED?"Awaiting verification":"Planned");}else snprintf(v[0],96,"No saved refueling plans");
            sendSettings(ids,v,budget);
            break;
        }
        case 512: {
            const unsigned ids[]={425, 426};
            snprintf(v[0],96,"Sensor: %s",p.ethanol_manual?"manual":me_stable(&s,now)?"stable":"waiting for stable samples");
            unsigned at=0;for(unsigned i=0;view.has_ethanol&&!p.ethanol_manual&&i<s.trend_count&&at<90;i++){int n=snprintf(v[1]+at,96-at,"%s%.0f",i?" / ":"E",s.trend[i]);if(n<0||(unsigned)n>=96-at)break;at+=(unsigned)n;}if(!at)snprintf(v[1],96,"No fresh live trend samples");
            sendSettings(ids,v,budget);
            break;
        }
        }
      if(visible_&focused_&512u){for(unsigned i=0;i<12&&budget;i++){
        const unsigned value=(!p.ethanol_manual&&view.has_ethanol&&i<s.trend_count)?58011u+(unsigned)(s.trend[i]/5.+.5):58010u;
        if(chart_shown_[i]!=value){trace_update(this,"MEthanol",450u+i,bmw::ImageID(value));chart_shown_[i]=value;--budget;}
      }}
    }
    void tick(){HmiTraceCall scope("MEthanol","tick",this,generation_,!dash_.available());const uint64_t now=bd_mono_ms();if(!registered_)registerData();
      if(native_.state.idrive.valid&&now>=native_.state.idrive.at&&now-native_.state.idrive.at>=15000)discardTankActions();
      me_expire_live(&native_.state,now);
      const me_sample ethanol=native_.state.ethanol;
      const me_view before=me_get(&native_.state,now);
      native_.receive(now);
      const bool parked=native_.readPark(now)&&!drive_&&!dash_.reversing()&&!pdc_&&
                        !dash_.contextBlocked()&&active();
      if(parked!=park_){park_=parked;invalidate();}
      const me_view after=me_get(&native_.state,now);
      // A confirm press belongs to the value the user saw before this tick.
      unsigned kept=0;
      for(unsigned i=0;i<pending_count_;++i){
          if((pending_[i]==24&&!native_.state.prefs.ethanol_manual&&
              (!ethanol.valid||ethanol.value!=native_.state.ethanol.value))||
             (pending_[i]==26&&!native_.state.prefs.level_manual&&
              (!before.has_level||before.from_idrive!=after.from_idrive||before.remaining!=after.remaining))){
              continue;
          }
          pending_[kept++]=pending_[i];
      }
      pending_count_=kept;
      apply(now);native_.tick(now);
      if(save_pending_&&now>=quiet_&&now>=settle_){save_pending_=false;save_failed_=!native_.save();}
      if(main()&&focused_==1u&&!settings()&&dash_.available()){me_ui ui;me_render(&native_.state,now,&ui);for(unsigned i=0;i<ME_UI_COUNT;i++)dash_.text(300u+i,ui.label[i]);dash_.image(320u,56000u+ui.gauge);for(unsigned i=0;i<6;i++){dash_.image(330u+i,i==ui.preset?56101u:56100u);dash_.image(350u+i,i==knob_?56102u:56100u);}}
      if(!pdc_&&!dash_.contextBlocked()&&(visible_&focused_&~1u)&&now>=settle_)settingsText(now);
      dash_.tick();if(visible_||save_pending_||native_.needs_reap()||dash_.wantsFastTick())schedule();}
    void close(){++generation_;scheduled_=false;visible_=focused_=0;pending_count_=0;native_.shutdown();dash_.shutdown();}
public:
    MEthanol(bmw::IDispatcher&d,bmw::BasicString<char>n,unsigned maj,unsigned min,bmw::RHMIInterfaceVersion rhmi,const bmw::Bundle&cfg,const bmw::Bundle&res):bmw::PluginApp(d,n,maj,min,rhmi,cfg,res),native_(kRootWorker,kPrefs,ME_COLLECTOR_PORT),generation_(1),visible_(0),focused_(0),park_(false),drive_(false),pdc_(true),drive_paused_(false),registered_(false),scheduled_(false),save_pending_(false),save_failed_(false),settle_(0),quiet_(0),pending_count_(0),knob_(1),history_(0){memset(shown_,0,sizeof shown_);memset(chart_shown_,0,sizeof chart_shown_);}
    virtual ~MEthanol(){close();
#ifdef HMI_RESCUE
      rescue_stop();
#endif
      trace_stop();}
    virtual bool onFinalize(){close();
#ifdef HMI_RESCUE
      rescue_stop();
#endif
      trace_stop();return true;}
    virtual bool invokeDataUpdate(unsigned key,const bmw::Parcel&d){if(key!=kPoll)return bmw::PluginApp::invokeDataUpdate(key,d);unsigned g;if(!d.readUInt32(g)||g!=generation_)return true;scheduled_=false;tick();return true;}
    virtual bool onInit(){trace_start(kRootWorker);
#ifdef HMI_RESCUE
      rescue_start();
#endif
      native_.monitorPark();native_.init();dash_.init(this,kDash);dash_.focus(false);typedef bmw::Delegate<bool,const bmw::Parcel&> A;typedef bool(*H)(void*,const bmw::Parcel&);A a;a.m_obj=this;
      #define SHOW(i) &A::execImpl<MEthanol,&MEthanol::show<i> >
#define FOCUS(i) &A::execImpl<MEthanol,&MEthanol::focus<i> >
      static const H shows[]={SHOW(0),SHOW(1),SHOW(2),SHOW(3),SHOW(4),SHOW(5),SHOW(6),SHOW(7),SHOW(8),SHOW(9),SHOW(10)};static const H focuses[]={FOCUS(0),FOCUS(1),FOCUS(2),FOCUS(3),FOCUS(4),FOCUS(5),FOCUS(6),FOCUS(7),FOCUS(8),FOCUS(9),FOCUS(10)};
#undef SHOW
#undef FOCUS
      for(unsigned i=0;i<kPageCount;i++){a.m_exec=shows[i];addHandler(kPages[i],11u,a);a.m_exec=focuses[i];addHandler(kPages[i],1u,a);}
#define ACT(i) &A::execImpl<MEthanol,&MEthanol::action<i> >
      static const H h[]={ACT(0),ACT(1),ACT(2),ACT(3),ACT(4),ACT(5),ACT(6),ACT(7),ACT(8),ACT(9),ACT(10),ACT(11),ACT(12),ACT(13),ACT(14),ACT(15),ACT(16),ACT(17),ACT(18),ACT(19),ACT(20),ACT(21),ACT(22),ACT(23),ACT(24),ACT(25),ACT(26),ACT(27),ACT(28),ACT(29),ACT(30),ACT(31),ACT(32),ACT(33),ACT(34),ACT(35),ACT(36),ACT(37),ACT(38),ACT(39),ACT(40),ACT(41),ACT(42),ACT(43),ACT(44),ACT(45),ACT(46),ACT(47),ACT(48),ACT(49),ACT(50),ACT(51),ACT(52)};
#undef ACT
      for(unsigned i=0;i<kActions;i++){a.m_exec=h[i];addHandler(1000u+i,a);}
#define SEL(i) &A::execImpl<MEthanol,&MEthanol::select<i> >
      static const H sel[]={SEL(0),SEL(1),SEL(2),SEL(3),SEL(4),SEL(5)};
#undef SEL
      for(unsigned i=0;i<6;i++){a.m_exec=sel[i];addHandler(1100u+i,a);}schedule();return true;}
};
extern "C" {PluginAppInfo pluginAppInfo={1,"MEthanol","community-development",1,create_app<MEthanol>,destroy_app};}

/* SPDX-License-Identifier: MIT */
/* Native PluginApp candidate for CalgonDD/Custom-ID6-Apps. Requires verified
 * CDS Park payload and maintainer-reserved ports before a target build. */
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
#ifndef ME_PARK_CDS_PAYLOAD
#error Define ME_PARK_CDS_PAYLOAD from verified target CDS data; never guess gear codes
#endif
#ifndef ME_COLLECTOR_PORT
#error Reserve a nonconflicting ME_COLLECTOR_PORT with upstream first
#endif
#if !defined(ME_SCREEN_CONTROL_PORT) || !defined(ME_SCREEN_STATUS_PORT) || !defined(ME_SCREEN_SURFACE)
#error Reserve ME_SCREEN_CONTROL_PORT, ME_SCREEN_STATUS_PORT and ME_SCREEN_SURFACE with upstream first
#endif
#if defined(ME_COLLECTOR_PORT) && defined(ME_SCREEN_CONTROL_PORT) && defined(ME_SCREEN_STATUS_PORT)
#if ME_COLLECTOR_PORT < 1024 || ME_COLLECTOR_PORT > 65535 || ME_SCREEN_CONTROL_PORT < 1024 || ME_SCREEN_CONTROL_PORT > 65535 || ME_SCREEN_STATUS_PORT < 1024 || ME_SCREEN_STATUS_PORT > 65535
#error MEthanol UDP ports must be in the nonprivileged range
#endif
#if ME_COLLECTOR_PORT == ME_SCREEN_CONTROL_PORT || ME_COLLECTOR_PORT == ME_SCREEN_STATUS_PORT || ME_SCREEN_CONTROL_PORT == ME_SCREEN_STATUS_PORT
#error MEthanol UDP ports must be distinct
#endif
#endif
namespace {
const unsigned kPoll=0x4d455448u,kDataUpdate=0x40000003u;
const char kRootWorker[]="/var/opt/hmi/data/ID5/Plugins/MEthanol/mboost-collector-qnx";
const char kPrefs[]="/var/opt/hmi/data/ID5/MEthanol.prefs";
const DashConfig kDash={"MEthanol","/var/opt/hmi/data/ID5/Plugins/MEthanol/dash-screen-qnx","/var/opt/hmi/data/ID5/Plugins/MEthanol/MEthanol_screen.pak",ME_SCREEN_CONTROL_PORT,ME_SCREEN_STATUS_PORT,ME_SCREEN_SURFACE};
const unsigned kPreset[]={30,40,50,60,85};
const unsigned kPages[]={100,520,521,522,523};
const unsigned kActions=29;
static double bound(double v,double lo,double hi){return v<lo?lo:v>hi?hi:v;}
static int first_number(const char *p){for(;*p;p++)if(*p>='0'&&*p<='9')return atoi(p);return -1;}
}
class MEthanol:public bmw::PluginApp {
    MEthanolNative native_;DashCtl dash_;unsigned generation_,visible_,focused_;bool park_,pdc_,registered_,scheduled_,save_pending_,save_failed_;uint64_t settle_,quiet_;int pending_;unsigned knob_;char shown_[11][96];
    bool main()const{return (visible_&1u)!=0;}
    bool settings()const{return (visible_&~1u)!=0;}
    bool active()const{return (visible_&focused_)!=0;}
    bool editable()const{return active()&&park_&&!pdc_;}
    void context(){native_.context(visible_!=0,active(),park_,pdc_,bd_mono_ms());}
    void schedule(){if(scheduled_)return;scheduled_=true;bmw::Parcel d;d.writeUInt32(kPoll);d.writeUInt32(generation_);post(bmw::Message(kDataUpdate,d),100u);}
    void invalidate(){pending_=-1;context();}
    template<unsigned I>bool show(const bmw::Parcel&e){bool b;if(!PAGE_BOOL(e,b))return true;unsigned bit=1u<<I;if(b){visible_|=bit;}else{visible_&=~bit;focused_&=~bit;pending_=-1;}if(I==0){if(b)dash_.pageShown();else dash_.pageHidden();}dash_.settings(settings());settle_=bd_mono_ms()+1500u;context();schedule();return true;}
    template<unsigned I>bool focus(const bmw::Parcel&e){bool b;if(!PAGE_BOOL(e,b))return true;unsigned bit=1u<<I;if(b)focused_|=bit;else{focused_&=~bit;pending_=-1;}if(I==0)dash_.focus(b);if(b)settle_=bd_mono_ms()+1500u;context();schedule();return true;}
    template<unsigned A>bool action(const bmw::Parcel&){if(editable()){pending_=A;quiet_=bd_mono_ms()+400u;schedule();}return true;}
    template<unsigned I>bool select(const bmw::Parcel&){knob_=I;schedule();return true;}
    bool onGear(const bmw::BasicString<unsigned short>&v){char t[160];dash_narrow(v,t,sizeof t);dash_.onGear(t);const bool p=strcmp(t,ME_PARK_CDS_PAYLOAD)==0;if(p!=park_){park_=p;invalidate();schedule();}return true;}
    bool onPdc(const bmw::BasicString<unsigned short>&v){char t[160];dash_narrow(v,t,sizeof t);dash_.onPdc(t);const bool p=first_number(t)!=0;if(p!=pdc_){pdc_=p;invalidate();schedule();}return true;}
    bool onContext(const bmw::BasicString<unsigned short>&v){char t[300];dash_narrow(v,t,sizeof t);dash_.onContext(t);pending_=-1;schedule();return true;}
    void registerData(){typedef bmw::Delegate<bool,const bmw::BasicString<unsigned short>&> D;D d;d.m_obj=this;d.m_exec=&D::execImpl<MEthanol,&MEthanol::onGear>;bmw::BasicString<char> gear("driving.gear");cdsAddPropertyChangedEventHandler(gear,0,d);d.m_exec=&D::execImpl<MEthanol,&MEthanol::onPdc>;bmw::BasicString<char> pdc("sensors.PDCStatus");cdsAddPropertyChangedEventHandler(pdc,0,d);d.m_exec=&D::execImpl<MEthanol,&MEthanol::onContext>;bmw::BasicString<char> ctx("hmi.graphicalContext");cdsAddPropertyChangedEventHandler(ctx,0,d);registered_=true;}
    void apply(uint64_t now){int a=pending_;pending_=-1;if(a<0||!editable())return;me_state &s=native_.state;me_prefs p=s.prefs;double step=p.units?1.:0.3785411784;
      if(a<5)p.target=kPreset[a];else if(a==5){me_lock(&s,now);return;}else if(a==6){me_reset(&s,now);return;}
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
      else if(a==19||a==20)p.fill=bound(p.fill+(a==19?-step:step),0,p.capacity);
      else if(a==21)p.units=!p.units;else if(a==22)p.ethanol_manual=!p.ethanol_manual;else if(a==23)p.level_manual=!p.level_manual;
      else if(a==24){me_confirm(&s,1,s.pump_confirmed,s.tank_confirmed,now);return;}
      else if(a==25){me_confirm(&s,s.active_confirmed,1,s.tank_confirmed,now);return;}
      else if(a==26){me_confirm(&s,s.active_confirmed,s.pump_confirmed,1,now);return;}
      if(me_update_prefs(&s,&p))save_pending_=true;
    }
    void settingsText(uint64_t now){const me_state &s=native_.state;const me_prefs &p=s.prefs;const double f=p.units?1.:1./3.785411784;const char *u=p.units?"L":"gal";char v[11][96];unsigned budget=3;
      snprintf(v[0],96,"Target E%.0f",p.target);snprintf(v[1],96,"Flex E%.0f / gas E%.0f",p.flex,p.gas);if(p.capacity>0)snprintf(v[2],96,"Tank %.1f %s",p.capacity*f,u);else snprintf(v[2],96,"Tank capacity not set");
      if(s.manual_remaining_set)snprintf(v[3],96,"Manual level %.1f %s",s.manual_remaining*f,u);else snprintf(v[3],96,"Manual level not entered");
      if(s.manual_ethanol_set)snprintf(v[4],96,"Manual ethanol E%.0f",s.manual_ethanol);else snprintf(v[4],96,"Manual ethanol not entered");
      if(p.fill>0)snprintf(v[5],96,"Add %.1f %s",p.fill*f,u);else snprintf(v[5],96,"Fill to estimated capacity");
      snprintf(v[6],96,"Units: %s",u);snprintf(v[7],96,"Ethanol: %s",p.ethanol_manual?"manual":"MHD+ active");snprintf(v[8],96,"Fuel level: %s",p.level_manual?"manual":"OBD estimate");
      snprintf(v[9],96,"Confirm active %s / pump %s / tank %s",s.active_confirmed?"yes":"no",s.pump_confirmed?"yes":"no",s.tank_confirmed?"yes":"no");
      snprintf(v[10],96,"%s",save_failed_?"Could not save preferences":(me_get(&s,now).phase==ME_LOCKED?"Plan locked - reset to edit":"Parked only - check measured pump composition"));
      const unsigned masks[]={4u,4u,8u,8u,16u,8u,8u,16u,16u,16u,2u};
      for(unsigned i=0;i<11&&budget;i++)if((masks[i]&visible_&focused_)&&strcmp(v[i],shown_[i])){trace_update(this,"MEthanol",400u+i,bmw::BasicString<char>(v[i]));snprintf(shown_[i],96,"%s",v[i]);--budget;}
    }
    void tick(){HmiTraceCall scope("MEthanol","tick",this,generation_,!dash_.available());const uint64_t now=bd_mono_ms();if(!registered_)registerData();apply(now);native_.tick(now);
      if(save_pending_&&now>=quiet_&&now>=settle_){save_pending_=false;save_failed_=!native_.save();}
      if(main()&&dash_.available()){me_ui ui;me_render(&native_.state,now,&ui);for(unsigned i=0;i<ME_UI_COUNT;i++)dash_.text(300u+i,ui.label[i]);dash_.image(320u,56000u+ui.gauge);for(unsigned i=0;i<6;i++){dash_.image(330u+i,56100u+(i==ui.preset?1u:0u)+(i==knob_?2u:0u));}}
      if(settings()&&active()&&now>=settle_&&now>=quiet_)settingsText(now);
      dash_.tick();if(visible_||save_pending_||native_.needs_reap()||dash_.wantsFastTick())schedule();}
    void close(){++generation_;scheduled_=false;visible_=focused_=0;pending_=-1;native_.shutdown();dash_.shutdown();}
public:
    MEthanol(bmw::IDispatcher&d,bmw::BasicString<char>n,unsigned maj,unsigned min,bmw::RHMIInterfaceVersion rhmi,const bmw::Bundle&cfg,const bmw::Bundle&res):bmw::PluginApp(d,n,maj,min,rhmi,cfg,res),native_(kRootWorker,kPrefs,ME_COLLECTOR_PORT),generation_(1),visible_(0),focused_(0),park_(false),pdc_(true),registered_(false),scheduled_(false),save_pending_(false),save_failed_(false),settle_(0),quiet_(0),pending_(-1),knob_(1){memset(shown_,0,sizeof shown_);}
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
      native_.init();dash_.init(this,kDash);typedef bmw::Delegate<bool,const bmw::Parcel&> A;typedef bool(*H)(void*,const bmw::Parcel&);A a;a.m_obj=this;
      #define SHOW(i) &A::execImpl<MEthanol,&MEthanol::show<i> >
#define FOCUS(i) &A::execImpl<MEthanol,&MEthanol::focus<i> >
      static const H shows[]={SHOW(0),SHOW(1),SHOW(2),SHOW(3),SHOW(4)};static const H focuses[]={FOCUS(0),FOCUS(1),FOCUS(2),FOCUS(3),FOCUS(4)};
#undef SHOW
#undef FOCUS
      for(unsigned i=0;i<5;i++){a.m_exec=shows[i];addHandler(kPages[i],11u,a);a.m_exec=focuses[i];addHandler(kPages[i],1u,a);}
#define ACT(i) &A::execImpl<MEthanol,&MEthanol::action<i> >
      static const H h[]={ACT(0),ACT(1),ACT(2),ACT(3),ACT(4),ACT(5),ACT(6),ACT(7),ACT(8),ACT(9),ACT(10),ACT(11),ACT(12),ACT(13),ACT(14),ACT(15),ACT(16),ACT(17),ACT(18),ACT(19),ACT(20),ACT(21),ACT(22),ACT(23),ACT(24),ACT(25),ACT(26),ACT(27),ACT(28)};
#undef ACT
      for(unsigned i=0;i<kActions;i++){a.m_exec=h[i];addHandler(1000u+i,a);}
#define SEL(i) &A::execImpl<MEthanol,&MEthanol::select<i> >
      static const H sel[]={SEL(0),SEL(1),SEL(2),SEL(3),SEL(4),SEL(5)};
#undef SEL
      for(unsigned i=0;i<6;i++){a.m_exec=sel[i];addHandler(1100u+i,a);}schedule();return true;}
};
extern "C" {PluginAppInfo pluginAppInfo={1,"MEthanol","community-development",1,create_app<MEthanol>,destroy_app};}

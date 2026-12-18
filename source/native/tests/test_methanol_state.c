#include "methanol_ui.h"
#include "methanol_park.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static me_sample sample(double v,uint64_t t){me_sample s={v,t,1};return s;}
static void start(me_state *s){me_init(s);me_context(s,1,1,1,0,100);{me_prefs p=s->prefs;p.capacity=60;assert(me_update_prefs(s,&p));}}
static void feed(me_state *s,uint64_t t){me_samples(s,t,t,sample(30,t),sample(30,t));}
static void test_vehicle_inputs(void){
 const unsigned char park[]={0x62,0xda,0x2e,0,6}, other[]={0x62,0xda,0x2e,0,5};
 const unsigned char stopped[]={0x41,0x0d,0},moving[]={0x41,0x0d,1};
 assert(me_park_reply(park,5)&&!me_park_reply(other,5)&&!me_park_reply(park,4));
 assert(me_stopped_reply(stopped,3)&&!me_stopped_reply(moving,3)&&!me_stopped_reply(stopped,-1));
 assert(!me_park_fresh(0,1)&&!me_park_fresh(2,1)&&!me_park_fresh(1,1201));
 const char *fuel="{\"fuel\":{\"range\":512,\"reserve\":0,\"tanklevel\":45}}";
 me_state s;start(&s);feed(&s,200);
 assert(me_confirm(&s,1,1,1,200));
 me_idrive_fuel(&s,201,fuel);
 me_view v=me_get(&s,201);
 assert(v.from_idrive&&v.remaining==45&&!s.tank_confirmed);
 assert(me_confirm(&s,1,1,1,201));
 me_samples(&s,300,300,sample(30,300),sample(50,300));
 assert(s.tank_confirmed&&me_get(&s,300).input.remaining==45);
 me_idrive_fuel(&s,301,"{\"fuel\":{\"range\":0,\"reserve\":0,\"tanklevel\":0}}");
 assert(!s.tank_confirmed&&me_get(&s,301).remaining==30);
 me_idrive_fuel(&s,302,fuel);
 assert(me_confirm(&s,1,1,1,302));
 feed(&s,15301);
 assert(me_get(&s,15301).from_idrive);
 assert(!me_get(&s,15302).from_idrive&&!me_lock(&s,15302));
 me_expire_live(&s,15302);assert(!s.tank_confirmed);
 me_idrive_fuel(&s,15303,"{\"fuel\":{\"range\":0,\"reserve\":0,\"tanklevel\":65}}");
 assert(me_get(&s,15303).remaining==18);
 me_prefs p=s.prefs;p.level_manual=1;assert(me_update_prefs(&s,&p));
 assert(me_manual(&s,0,10));me_idrive_fuel(&s,15304,fuel);
 assert(me_get(&s,15304).remaining==10);
 p.level_manual=0;assert(me_update_prefs(&s,&p));
 me_idrive_fuel(&s,15305,fuel);me_context(&s,1,1,0,0,15306);
 assert(!s.idrive.valid&&!me_confirm(&s,1,1,1,15306));
}
int main(void){test_vehicle_inputs();me_state s;me_prefs p,q;me_view v;me_ui ui;unsigned char d[ME_PREF_BYTES];unsigned k;start(&s);
 assert(me_get(&s,100).phase==ME_WAITING);assert(!me_confirm(&s,1,1,1,100));feed(&s,200);assert(me_get(&s,200).phase==ME_CONFIRM_ETHANOL);
 assert(me_confirm(&s,1,0,0,200));assert(me_get(&s,200).phase==ME_CONFIRM_PUMP);assert(me_confirm(&s,1,1,0,200));assert(me_get(&s,200).phase==ME_CONFIRM_TANK);
 assert(me_confirm(&s,1,1,1,200));v=me_get(&s,200);assert(v.phase==ME_READY);assert(fabs(v.result.gas+v.result.flex+v.remaining-s.prefs.capacity)<1e-9);
 assert(me_lock(&s,200));feed(&s,300);assert(me_get(&s,100000).phase==ME_LOCKED);assert(me_get(&s,100000).result.gas==v.result.gas);
 p=s.prefs;p.target=50;assert(!me_update_prefs(&s,&p));assert(me_reset(&s,100001));assert(me_get(&s,100001).phase==ME_WAITING);
 feed(&s,100002);assert(me_confirm(&s,1,1,1,100002));assert(me_get(&s,102501).phase==ME_READY);assert(me_get(&s,102502).phase==ME_WAITING);
 me_samples(&s,100003,100004,sample(20,100004),sample(30,100004));assert(s.last_frame==100002);
 me_samples(&s,100003,100001,sample(20,100001),sample(30,100001));assert(s.last_frame==100002);
 me_samples(&s,100003,100003,sample(55,100001),sample(50,100003));
 assert(s.last_frame==100002&&s.ethanol.value==30);
 me_samples(&s,100004,100004,sample(NAN,100004),sample(101,100004));assert(me_get(&s,100004).phase==ME_WAITING);
 feed(&s,100005);assert(!s.active_confirmed&&!s.tank_confirmed&&!me_lock(&s,100005));me_context(&s,1,0,1,0,100006);assert(me_get(&s,100006).phase==ME_NOT_PARKED);me_context(&s,1,1,1,0,100007);assert(me_get(&s,100007).phase==ME_WAITING);
 p=s.prefs;p.ethanol_manual=p.level_manual=1;assert(me_update_prefs(&s,&p));assert(me_manual(&s,1,30));assert(me_manual(&s,0,20));assert(!me_manual(&s,0,1000));assert(me_get(&s,100008).phase==ME_CONFIRM_ETHANOL);assert(me_confirm(&s,1,1,1,100008));assert(me_get(&s,100008).phase==ME_READY);
 p=s.prefs;p.fill=50;assert(me_update_prefs(&s,&p));assert(me_get(&s,100008).phase==ME_FULL);p.fill=20;p.target=100;assert(me_update_prefs(&s,&p));assert(me_get(&s,100008).phase==ME_IMPOSSIBLE);
 p.target=40;assert(me_update_prefs(&s,&p));assert(me_lock(&s,100008));me_context(&s,1,1,0,0,100009);assert(!s.locked);assert(!me_manual(&s,1,50));assert(!me_confirm(&s,1,1,1,100009));
 me_render(&s,100009,&ui);assert(!strcmp(ui.label[ME_UI_FLEX],"--"));assert(!strcmp(ui.label[ME_UI_GAS],"--"));
 assert(me_encode_prefs(&p,d));assert(me_decode_prefs(d,sizeof d,&q));assert(q.capacity==p.capacity&&q.target==p.target&&q.fill==p.fill);
 for(k=0;k<ME_PREF_BYTES;k++){d[k]^=1;assert(!me_decode_prefs(d,sizeof d,&q));d[k]^=1;}assert(!me_decode_prefs(d,sizeof d-1,&q));p.capacity=NAN;assert(!me_encode_prefs(&p,d));
 /* A Park transition cannot reuse a packet from the previous fueling session. */
 start(&s);feed(&s,200);me_context(&s,1,1,0,0,201);feed(&s,202);
 assert(!s.last_frame);me_context(&s,1,1,1,0,203);
 me_samples(&s,204,202,sample(30,202),sample(30,202));assert(!s.last_frame);
 assert(!me_confirm(&s,1,1,1,204));feed(&s,205);
 assert(!me_confirm(&s,1,1,1,2705));assert(me_get(&s,2705).phase==ME_WAITING);
 feed(&s,2706);assert(me_confirm(&s,1,1,1,2706));assert(me_get(&s,2706).phase==ME_READY);
 me_context(&s,1,1,1,1,2707);me_context(&s,1,1,1,0,2708);feed(&s,2709);
 assert(me_get(&s,2709).phase==ME_CONFIRM_ETHANOL&&!s.tank_confirmed&&s.pump_confirmed);
 /* Confirmations cannot silently follow changing live measurements. */
 assert(me_confirm(&s,1,1,1,2709));
 me_samples(&s,2710,2710,sample(31,2710),sample(30,2710));
 assert(!s.active_confirmed&&s.tank_confirmed&&!me_lock(&s,2710));
 assert(me_confirm(&s,1,1,1,2710));
 me_context(&s,1,0,1,0,2711);me_context(&s,1,1,1,0,2712);
 me_samples(&s,2713,2713,sample(31,2713),sample(35,2713));
 assert(s.active_confirmed&&!s.tank_confirmed&&!me_lock(&s,2713));
 /* Matching readings after a transport gap cannot revive expired approvals. */
 start(&s);feed(&s,200);assert(me_confirm(&s,1,1,1,200));
 feed(&s,2700);assert(!s.active_confirmed&&!s.tank_confirmed&&s.pump_confirmed);
 assert(!me_lock(&s,2700)&&s.trend_count==1);
 assert(me_confirm(&s,1,1,1,2700));
 me_context(&s,1,0,1,0,2701);me_context(&s,1,1,1,0,10000);feed(&s,10001);
 assert(!s.active_confirmed&&!s.tank_confirmed);
 /* No vehicle-specific tank assumption on first run. */
 me_init(&s);me_context(&s,1,1,1,0,100);feed(&s,200);
 assert(s.prefs.capacity==0);v=me_get(&s,200);assert(v.phase==ME_SET_CAPACITY&&v.has_ethanol&&!v.has_level);
 assert(!me_confirm(&s,1,1,1,200));assert(!me_lock(&s,200));
 me_render(&s,200,&ui);assert(!strcmp(ui.label[ME_UI_CAPACITY],"NOT SET"));assert(!strcmp(ui.label[ME_UI_FLEX],"--"));
 assert(me_encode_prefs(&s.prefs,d));assert(me_decode_prefs(d,sizeof d,&q)&&q.capacity==0);
 p=s.prefs;p.capacity=80;assert(me_update_prefs(&s,&p));assert(me_confirm(&s,1,1,1,200));v=me_get(&s,200);assert(v.phase==ME_READY&&v.remaining==24);
 puts("state, lifecycle, view and preferences tests passed");return 0;}

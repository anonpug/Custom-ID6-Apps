#include "methanol_ui.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static int near(double a,double b){return fabs(a-b)<1e-6;}
static me_sample sample(double v,uint64_t t){me_sample s={v,t,1};return s;}
static void feed(me_state *s,uint64_t t,double e){me_samples(s,t,t,sample(e,t),sample(30,t));}
/* The collector sends heartbeats between distinct ethanol observations. */
static void next_ethanol(me_state *s,uint64_t t,double e){
 uint64_t at;
 for(at=s->last_frame+1000;at<t;at+=1000)me_samples(s,at,at,s->ethanol,sample(30,at));
 feed(s,t,e);
}
static void init(me_state *s){me_prefs p;me_init(s);me_context(s,1,1,1,0,100);p=s->prefs;p.capacity=60;assert(me_update_prefs(s,&p));feed(s,200,30);assert(me_confirm(s,1,1,1,200));}
static void legacy(unsigned char d[ME_PREF_V1_BYTES]){unsigned i;uint32_t h=2166136261u;memset(d,0,ME_PREF_V1_BYTES);memcpy(d,"MEP1",4);d[4]=0x60;d[5]=0xea;d[8]=0x40;d[9]=0x9c;d[12]=0x10;d[13]=0x27;d[16]=0xf8;d[17]=0x24;d[18]=1;for(i=0;i<32;i++){h^=d[i];h*=16777619u;}for(i=0;i<4;i++)d[32+i]=(unsigned char)(h>>(8*i));}
int main(void){
 me_input in={60,20,30,40,10,80,60},plan;me_result r;me_state s;me_prefs p,q;me_view v;me_ui ui;unsigned char bytes[ME_PREF_BYTES],old[ME_PREF_V1_BYTES];unsigned i;
 assert(me_minimum(&in,0,&plan,&r)==ME_OK&&near(r.flex,5)&&near(r.gas,0));
 assert(me_minimum(&in,2,&plan,&r)==ME_OK&&near(plan.target_pct,38)&&near(r.flex,160./42));
 in.target_pct=20;assert(me_minimum(&in,0,&plan,&r)==ME_OK&&near(r.gas,20)&&near(r.flex,0));
 in.target_pct=30;assert(me_minimum(&in,0,&plan,&r)==ME_ALREADY&&r.gas==0&&r.flex==0);
 in.target_pct=80;assert(me_minimum(&in,0,&plan,&r)==ME_UNREACHABLE&&near(r.min_pct,50./3)&&near(r.max_pct,190./3));
 in.target_pct=65;assert(me_within(&in,2,&plan,&r)==ME_OK&&near(plan.target_pct,190./3));assert(me_within(&in,1,&plan,&r)==ME_UNREACHABLE);
 in.remaining=0;assert(me_minimum(&in,0,&plan,&r)==ME_NEED_AMOUNT);in.remaining=60;assert(me_minimum(&in,0,&plan,&r)==ME_NO_ROOM);in.current_pct=NAN;assert(me_minimum(&in,0,&plan,&r)==ME_INVALID);
 init(&s);p=s.prefs;p.minimum=1;p.tolerance=2;assert(me_update_prefs(&s,&p));v=me_get(&s,200);assert(v.phase==ME_READY&&near(v.input.target_pct,38));me_render(&s,200,&ui);assert(strstr(ui.label[ME_UI_STATUS],"Minimum fill"));
 p=s.prefs;p.target=30;assert(me_update_prefs(&s,&p));assert(me_get(&s,200).phase==ME_ALREADY_IN_BAND);me_render(&s,200,&ui);assert(!strcmp(ui.label[ME_UI_FLEX],"0.0 gal"));
 p=s.prefs;p.minimum=0;p.tolerance=0;p.target=100;assert(me_update_prefs(&s,&p));assert(me_smart_target(&s,200));assert(s.prefs.target==61&&me_get(&s,200).phase==ME_READY);
 assert(me_profile(&s,0,1));assert(me_saved_target(&s,0,1));p=s.prefs;p.flex=70;p.target=40;assert(me_update_prefs(&s,&p));assert(me_profile(&s,0,0));assert(!s.pump_confirmed&&s.prefs.flex==75);assert(me_saved_target(&s,0,0)&&s.prefs.target==61);assert(!me_profile(&s,1,0));assert(!me_saved_target(&s,3,1));
 p=s.prefs;p.target=40;assert(me_update_prefs(&s,&p));assert(me_confirm(&s,1,1,1,200));assert(me_lock(&s,200));assert(s.prefs.history_count==1&&s.prefs.history[0].status==ME_FILL_PLANNED);assert(!me_lock(&s,200));
 assert(me_begin_verify(&s,300));assert(!me_verify_fill(&s,300));feed(&s,500,39.8);assert(me_confirm(&s,1,0,0,500));assert(!me_verify_fill(&s,500));next_ethanol(&s,5500,40);next_ethanol(&s,10500,40.1);assert(me_stable(&s,10500));assert(me_verify_fill(&s,10500));assert(s.prefs.history[0].status==ME_FILL_VERIFIED&&s.prefs.history[0].measured_mp==40100);assert(!me_verify_fill(&s,10500));
 assert(me_encode_prefs(&s.prefs,bytes));assert(me_decode_prefs(bytes,sizeof bytes,&q));assert(q.history_count==1&&q.history[0].measured_mp==40100&&q.profile_mask==1&&q.saved_mask==1);
 legacy(old);assert(me_decode_prefs(old,sizeof old,&q));assert(near(q.capacity,60)&&near(q.target,40)&&near(q.gas,10)&&near(q.flex,75)&&q.history_count==0);
 for(i=0;i<ME_HISTORY_COUNT+3;i++){assert(me_reset(&s,11000+i*100));feed(&s,11001+i*100,30);assert(me_confirm(&s,1,1,1,11001+i*100));assert(me_lock(&s,11001+i*100));}
 assert(s.prefs.history_count==ME_HISTORY_COUNT);for(i=1;i<ME_HISTORY_COUNT;i++)assert(s.prefs.history[i].status==ME_FILL_UNVERIFIED);assert(me_discard_fill(&s,13000));assert(!s.locked);
 assert(!s.active_confirmed&&!s.pump_confirmed&&!s.tank_confirmed&&!s.last_frame);
 feed(&s,13001,30);assert(!me_lock(&s,13001));
 init(&s);assert(me_lock(&s,200));assert(me_begin_verify(&s,300));feed(&s,500,38);next_ethanol(&s,5500,40);next_ethanol(&s,10500,41);assert(!me_stable(&s,10500));next_ethanol(&s,15500,41);next_ethanol(&s,20500,41);assert(me_stable(&s,20500));assert(!me_stable(&s,23000));me_context(&s,1,1,0,0,23001);assert(!s.verifying&&!s.trend_count);
 /* Verified forward-gear observation must not permit editing or retain previous session inputs. */
 init(&s);assert(me_lock(&s,200));me_context_mode(&s,1,1,0,1,0,300);assert(!s.locked&&!s.active_confirmed&&!s.last_frame);feed(&s,299,40);assert(!s.last_frame);feed(&s,301,40);v=me_get(&s,301);assert(v.phase==ME_NOT_PARKED&&v.has_ethanol&&v.has_level&&near(v.ethanol,40)&&near(v.remaining,18));
 me_render(&s,301,&ui);assert(!strcmp(ui.label[ME_UI_ETHANOL],"E40")&&!strcmp(ui.label[ME_UI_FLEX],"--")&&strstr(ui.label[ME_UI_STATUS],"Drive"));
 p=s.prefs;p.target=50;assert(!me_update_prefs(&s,&p)&&!me_manual(&s,1,45)&&!me_confirm(&s,1,1,1,301)&&!me_lock(&s,301)&&!me_reset(&s,301)&&!me_profile(&s,0,1)&&!me_saved_target(&s,0,1)&&!me_begin_verify(&s,301)&&!me_discard_fill(&s,301));assert(!me_get(&s,2801).has_ethanol);
 me_context_mode(&s,1,1,0,1,1,2802);feed(&s,2803,45);assert(!me_get(&s,2803).has_ethanol&&!s.last_frame);me_context_mode(&s,1,1,0,0,0,2804);feed(&s,2805,45);assert(!me_get(&s,2805).has_ethanol);
 me_context(&s,1,1,1,0,2806);feed(&s,2807,45);assert(me_get(&s,2807).phase==ME_CONFIRM_ETHANOL);
 /* Sensor capacity is a proposal, never a silent guess or override. */
 {double liters=0;const char *fuel="{\"fuel\":{\"range\":522,\"reserve\":0,\"tanklevel\":18}}";
 assert(me_parse_fuel_liters(fuel,&liters)&&near(liters,18));
 assert(me_parse_fuel_liters(" { \"fuel\": { \"tanklevel\": 18.5, \"reserve\": 0, \"range\": 522 } } ",&liters)&&near(liters,18.5));
 assert(!me_parse_fuel_liters("{\"error\":400}",&liters));
 assert(!me_parse_fuel_liters("{\"fuel\":{\"range\":522,\"tanklevel\":18,\"tanklevel\":18}}",&liters));
 assert(!me_parse_fuel_liters("{\"fuel\":{\"range\":522,\"reserve\":0,\"tanklevel\":255}}",&liters));
 assert(!me_parse_fuel_liters("{\"fuel\":{\"range\":522,\"reserve\":0,\"tanklevel\":NaN}}",&liters));
 me_init(&s);me_context(&s,1,1,1,0,100);
 feed(&s,200,30);me_capacity_observe(&s,200,fuel);me_capacity_observe(&s,201,fuel);assert(s.capacity_count==1&&!me_capacity_suggest(&s,201,&liters));
 feed(&s,1200,30);me_capacity_observe(&s,1200,fuel);feed(&s,2200,30);me_capacity_observe(&s,2200,fuel);
 assert(me_capacity_suggest(&s,2200,&liters)&&near(liters,60)&&s.prefs.capacity==0);
 assert(!me_capacity_suggest(&s,4700,&liters));assert(me_capacity_accept(&s,2200)&&near(s.prefs.capacity,60)&&!s.tank_confirmed);
 assert(me_encode_prefs(&s.prefs,bytes)&&me_decode_prefs(bytes,sizeof bytes,&q)&&near(q.capacity,60));
 p=s.prefs;p.capacity=55;assert(me_update_prefs(&s,&p));
 feed(&s,3200,30);me_capacity_observe(&s,3200,fuel);feed(&s,4200,30);me_capacity_observe(&s,4200,fuel);feed(&s,5200,30);me_capacity_observe(&s,5200,fuel);
 assert(me_capacity_suggest(&s,5200,&liters)&&near(s.prefs.capacity,55));
 me_context(&s,1,1,0,0,5201);assert(!me_capacity_suggest(&s,5201,&liters)&&!me_capacity_accept(&s,5201));
 me_context(&s,1,1,1,0,5202);assert(!me_capacity_suggest(&s,5202,&liters));
 feed(&s,5300,30);me_capacity_observe(&s,5300,fuel);feed(&s,6300,30);me_capacity_observe(&s,6300,fuel);feed(&s,7300,30);me_capacity_observe(&s,7300,"{\"error\":400}");assert(!me_capacity_suggest(&s,7300,&liters));
 }
 puts("advanced planner, profiles, history, verification, migration, read-only drive and capacity tests passed");return 0;
}

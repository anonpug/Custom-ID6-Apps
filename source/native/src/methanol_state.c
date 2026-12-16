/* SPDX-License-Identifier: MIT */
#include "methanol_state.h"
#include <string.h>
static int range(double v,double lo,double hi){return v>=lo && v<=hi;}
static int can_edit(const me_state *s){return s->visible && s->focused && s->parked && !s->blocked;}
void me_defaults(me_prefs *p){memset(p,0,sizeof *p);p->target=40;p->gas=10;p->flex=75;}
int me_prefs_valid(const me_prefs *p){return p && (p->capacity==0 || range(p->capacity,1,200)) && range(p->target,0,100) && range(p->gas,0,100) && range(p->flex,0,100) && p->flex-p->gas>=0.01 && range(p->fill,0,p->capacity) && p->units<=1 && p->ethanol_manual<=1 && p->level_manual<=1;}
void me_init(me_state *s){memset(s,0,sizeof *s);me_defaults(&s->prefs);}
void me_invalidate_live(me_state *s){s->ethanol.valid=s->level.valid=0;s->last_frame=0;}
void me_context(me_state *s,unsigned visible,unsigned focused,unsigned parked,unsigned blocked,uint64_t now){
 unsigned was=s->visible && s->focused && !s->blocked; unsigned next=visible && focused && !blocked;
 if(was!=next || s->parked!=!!parked){me_invalidate_live(s);s->opened=now;}
 /* Leaving Park ends the fueling session, including a locked plan. */
 if(s->parked && !parked){s->locked=0;memset(&s->snapshot,0,sizeof s->snapshot);}
 if(s->parked && !parked){s->active_confirmed=s->pump_confirmed=s->tank_confirmed=0;s->manual_ethanol_set=s->manual_remaining_set=0;}
 s->visible=!!visible;s->focused=!!focused;s->parked=!!parked;s->blocked=!!blocked;
}
int me_update_prefs(me_state *s,const me_prefs *p){if(!can_edit(s)||s->locked||!me_prefs_valid(p))return 0;
 if(p->gas!=s->prefs.gas||p->flex!=s->prefs.flex)s->pump_confirmed=0;
 if(p->capacity!=s->prefs.capacity){s->tank_confirmed=0;s->manual_remaining_set=0;}
 if(p->ethanol_manual!=s->prefs.ethanol_manual){s->active_confirmed=0;s->manual_ethanol_set=0;}
 if(p->level_manual!=s->prefs.level_manual){s->tank_confirmed=0;s->manual_remaining_set=0;}
 s->prefs=*p;return 1;}
int me_manual(me_state *s,unsigned ethanol,double v){if(!can_edit(s)||s->locked)return 0;
 if(ethanol){if(!s->prefs.ethanol_manual||!range(v,0,100))return 0;s->manual_ethanol=v;s->manual_ethanol_set=1;s->active_confirmed=0;}
 else {if(!s->prefs.level_manual||s->prefs.capacity==0||!range(v,0,s->prefs.capacity))return 0;s->manual_remaining=v;s->manual_remaining_set=1;s->tank_confirmed=0;}return 1;}
int me_confirm(me_state *s,unsigned active,unsigned pump,unsigned tank,uint64_t now){
 me_view v;
 if(!can_edit(s)||s->locked)return 0;
 v=me_get(s,now);
 /* A new confirmation must refer to a present reading, never a blank or stale screen. */
 if((active&&!s->active_confirmed&&!v.has_ethanol)||(tank&&!s->tank_confirmed&&!v.has_level))return 0;
 s->active_confirmed=!!active;s->pump_confirmed=!!pump;s->tank_confirmed=!!tank;return 1;
}
static int fresh(me_sample x,uint64_t now,uint64_t opened,uint64_t max_age){return x.valid && x.at>=opened && x.at<=now && now-x.at<max_age && range(x.value,0,100);}
void me_samples(me_state *s,uint64_t now,uint64_t at,me_sample e,me_sample l){
 if(!s->visible||!s->focused||!s->parked||s->blocked||at<s->opened||at>now||now-at>=2500||(s->last_frame && at<=s->last_frame))return;
 s->last_frame=at;s->ethanol=e;s->level=l;
 if(e.at>at||!fresh(e,now,s->opened,6500))s->ethanol.valid=0;
 if(l.at>at||!fresh(l,now,s->opened,3500))s->level.valid=0;
}
me_view me_get(const me_state *s,uint64_t now){me_view v;me_status st;memset(&v,0,sizeof v);v.phase=ME_WAITING;
 if(!can_edit(s)){v.phase=ME_NOT_PARKED;return v;}
 if(s->locked){v=s->snapshot;v.phase=ME_LOCKED;return v;}
 v.has_ethanol=s->prefs.ethanol_manual?s->manual_ethanol_set:(s->last_frame && now>=s->last_frame && now-s->last_frame<2500 && fresh(s->ethanol,now,s->opened,6500));
 v.has_level=s->prefs.capacity>0 && (s->prefs.level_manual?s->manual_remaining_set:(s->last_frame && now>=s->last_frame && now-s->last_frame<2500 && fresh(s->level,now,s->opened,3500)));
 if(v.has_ethanol)v.ethanol=s->prefs.ethanol_manual?s->manual_ethanol:s->ethanol.value;
 if(v.has_level)v.remaining=s->prefs.level_manual?s->manual_remaining:s->level.value*s->prefs.capacity/100.;
 if(s->prefs.capacity==0){v.phase=ME_SET_CAPACITY;return v;}
 if(!v.has_ethanol||!v.has_level)return v;
 if(!s->active_confirmed){v.phase=ME_CONFIRM_ETHANOL;return v;}
 if(!s->pump_confirmed){v.phase=ME_CONFIRM_PUMP;return v;}
 if(!s->tank_confirmed){v.phase=ME_CONFIRM_TANK;return v;}
 v.input.capacity=s->prefs.capacity;v.input.remaining=v.remaining;v.input.current_pct=v.ethanol;v.input.target_pct=s->prefs.target;v.input.gas_pct=s->prefs.gas;v.input.flex_pct=s->prefs.flex;
 v.input.final_volume=s->prefs.fill>0?v.remaining+s->prefs.fill:s->prefs.capacity;
 /* Do not silently reduce the user's requested partial fill. */
 if(v.input.final_volume>s->prefs.capacity+1e-8){v.phase=ME_FULL;return v;}
 if(v.input.final_volume>s->prefs.capacity)v.input.final_volume=s->prefs.capacity;
 st=me_calculate(&v.input,&v.result);v.phase=st==ME_OK?ME_READY:st==ME_UNREACHABLE?ME_IMPOSSIBLE:st==ME_NO_ROOM?ME_FULL:ME_BAD_INPUT;return v;
}
int me_lock(me_state *s,uint64_t now){me_view v=me_get(s,now);if(v.phase!=ME_READY)return 0;s->snapshot=v;s->locked=1;return 1;}
int me_reset(me_state *s,uint64_t now){if(!can_edit(s))return 0;s->locked=0;memset(&s->snapshot,0,sizeof s->snapshot);s->active_confirmed=s->pump_confirmed=s->tank_confirmed=0;s->manual_ethanol_set=s->manual_remaining_set=0;me_invalidate_live(s);s->opened=now;return 1;}
static void put(unsigned char *p,uint32_t n){unsigned i;for(i=0;i<4;i++)p[i]=(unsigned char)(n>>(i*8));}
static uint32_t get(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t checksum(const unsigned char *p,unsigned n){uint32_t h=2166136261u;unsigned i;for(i=0;i<n;i++){h^=p[i];h*=16777619u;}return h;}
int me_encode_prefs(const me_prefs *p,unsigned char out[ME_PREF_BYTES]){if(!out||!me_prefs_valid(p))return 0;memset(out,0,ME_PREF_BYTES);memcpy(out,"MEP1",4);put(out+4,(uint32_t)(p->capacity*1000+.5));put(out+8,(uint32_t)(p->target*1000+.5));put(out+12,(uint32_t)(p->gas*1000+.5));put(out+16,(uint32_t)(p->flex*1000+.5));put(out+20,(uint32_t)(p->fill*1000+.5));out[24]=(unsigned char)p->units;out[25]=(unsigned char)p->ethanol_manual;out[26]=(unsigned char)p->level_manual;put(out+32,checksum(out,32));return 1;}
int me_decode_prefs(const unsigned char *d,unsigned n,me_prefs *p){me_prefs x;unsigned i;if(!d||!p||n!=ME_PREF_BYTES||memcmp(d,"MEP1",4)||get(d+32)!=checksum(d,32))return 0;for(i=27;i<32;i++)if(d[i])return 0;memset(&x,0,sizeof x);x.capacity=get(d+4)/1000.;x.target=get(d+8)/1000.;x.gas=get(d+12)/1000.;x.flex=get(d+16)/1000.;x.fill=get(d+20)/1000.;x.units=d[24];x.ethanol_manual=d[25];x.level_manual=d[26];if(!me_prefs_valid(&x))return 0;*p=x;return 1;}

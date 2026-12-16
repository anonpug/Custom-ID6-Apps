/* SPDX-License-Identifier: MIT */
#ifndef METHANOL_STATE_H
#define METHANOL_STATE_H
#include <stdint.h>
#include "methanol_mix.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Internally liters, percentages 0..100. All time values monotonic milliseconds. */
typedef struct { double capacity, target, gas, flex, fill; unsigned units, ethanol_manual, level_manual; } me_prefs;
typedef struct { double value; uint64_t at; unsigned valid; } me_sample;
typedef enum { ME_WAITING, ME_NOT_PARKED, ME_CONFIRM_ETHANOL, ME_CONFIRM_PUMP, ME_CONFIRM_TANK, ME_READY, ME_IMPOSSIBLE, ME_FULL, ME_BAD_INPUT, ME_LOCKED, ME_SET_CAPACITY } me_phase;
typedef struct { me_phase phase; me_input input; me_result result; unsigned has_ethanol, has_level; double ethanol, remaining; } me_view;
typedef struct { me_prefs prefs; me_sample ethanol, level; double manual_ethanol, manual_remaining; unsigned manual_ethanol_set, manual_remaining_set, active_confirmed, pump_confirmed, tank_confirmed, visible, focused, parked, blocked, locked; uint64_t opened, last_frame; me_view snapshot; } me_state;
void me_defaults(me_prefs *p);
int me_prefs_valid(const me_prefs *p);
void me_init(me_state *s);
void me_context(me_state *s, unsigned visible, unsigned focused, unsigned parked, unsigned blocked, uint64_t now);
int me_update_prefs(me_state *s, const me_prefs *p);
int me_manual(me_state *s, unsigned ethanol, double value);
int me_confirm(me_state *s, unsigned active, unsigned pump, unsigned tank, uint64_t now);
void me_samples(me_state *s, uint64_t now, uint64_t frame_at, me_sample ethanol, me_sample level);
void me_invalidate_live(me_state *s);
me_view me_get(const me_state *s, uint64_t now);
int me_lock(me_state *s, uint64_t now);
int me_reset(me_state *s, uint64_t now);
/* Fixed versioned byte format; rejects corrupt data, never stores readings or confirmation. */
enum { ME_PREF_BYTES=36 };
int me_encode_prefs(const me_prefs *p, unsigned char out[ME_PREF_BYTES]);
int me_decode_prefs(const unsigned char *data, unsigned size, me_prefs *p);
#ifdef __cplusplus
}
#endif
#endif

/* SPDX-License-Identifier: MIT */
#ifndef METHANOL_MIX_H
#define METHANOL_MIX_H
#ifdef __cplusplus
extern "C" {
#endif
/* All volumes use the same unit; percentages use 0..100. */
typedef struct {
    double capacity, remaining, current_pct, target_pct;
    double gas_pct, flex_pct, final_volume;
} me_input;
typedef struct {
    double gas, flex, min_pct, max_pct;
} me_result;
typedef enum { ME_OK, ME_INVALID, ME_UNREACHABLE, ME_NO_ROOM } me_status;
me_status me_calculate(const me_input *in, me_result *out);
#ifdef __cplusplus
}
#endif
#endif

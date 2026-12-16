/* SPDX-License-Identifier: MIT */
#include "methanol_mix.h"
#include <string.h>
static int range(double v, double lo, double hi) { return v >= lo && v <= hi; }
me_status me_calculate(const me_input *in, me_result *out) {
    double add, existing, required, flex;
    const double eps = 1e-8;
    if (!out) return ME_INVALID;
    memset(out, 0, sizeof *out);
    if (!in || !range(in->capacity, 0.01, 10000.0) ||
        !range(in->remaining, 0, in->capacity) ||
        !range(in->final_volume, in->remaining, in->capacity) ||
        !range(in->current_pct, 0, 100) || !range(in->target_pct, 0, 100) ||
        !range(in->gas_pct, 0, 100) || !range(in->flex_pct, 0, 100) ||
        in->flex_pct <= in->gas_pct || in->final_volume <= 0) return ME_INVALID;
    add = in->final_volume - in->remaining;
    existing = in->remaining * in->current_pct;
    out->min_pct = (existing + add * in->gas_pct) / in->final_volume;
    out->max_pct = (existing + add * in->flex_pct) / in->final_volume;
    if (add <= eps) return ME_NO_ROOM;
    if (in->target_pct < out->min_pct - eps || in->target_pct > out->max_pct + eps) return ME_UNREACHABLE;
    required = in->final_volume * in->target_pct - existing;
    flex = (required - add * in->gas_pct) / (in->flex_pct - in->gas_pct);
    if (flex < 0) flex = 0;
    if (flex > add) flex = add;
    out->flex = flex;
    out->gas = add - flex;
    return ME_OK;
}

/* SPDX-License-Identifier: MIT */
#include "methanol_mix.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static void near(double a, double b) { assert(fabs(a-b)<1e-7); }
int main(void) {
    me_input i = {15.8, 5, 30, 40, 10, 75, 15.8};
    me_result r;
    assert(me_calculate(&i,&r)==ME_OK);
    near(r.flex,374.0/65.0); near(r.gas+r.flex,10.8);
    near((i.remaining*i.current_pct+r.gas*i.gas_pct+r.flex*i.flex_pct)/i.final_volume,40);
    i.target_pct=90; assert(me_calculate(&i,&r)==ME_UNREACHABLE); near(r.flex,0);
    i.target_pct=0; assert(me_calculate(&i,&r)==ME_UNREACHABLE);
    i.target_pct=30; i.final_volume=5; assert(me_calculate(&i,&r)==ME_NO_ROOM);
    i.final_volume=10; assert(me_calculate(&i,&r)==ME_OK); near(r.flex,100.0/65.0);
    i.remaining=0; i.final_volume=10; i.target_pct=10; assert(me_calculate(&i,&r)==ME_OK); near(r.flex,0);
    i.target_pct=75; assert(me_calculate(&i,&r)==ME_OK); near(r.gas,0);
    i.target_pct=40; i.flex_pct=10; assert(me_calculate(&i,&r)==ME_INVALID);
    i.flex_pct=75; i.remaining=NAN; assert(me_calculate(&i,&r)==ME_INVALID);
    i.remaining=11; assert(me_calculate(&i,&r)==ME_INVALID);
    assert(me_calculate(0,&r)==ME_INVALID); assert(me_calculate(&i,0)==ME_INVALID);
    puts("MEthanol mix tests passed"); return 0;
}

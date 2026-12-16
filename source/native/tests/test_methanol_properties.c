#include "methanol_mix.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
static uint32_t seed=0x5395ab34u;
static double r(void){seed=1664525u*seed+1013904223u;return (double)seed/4294967295.;}
int main(void){unsigned i;for(i=0;i<100000;i++){me_input x;me_result y;double add,f;
 x.capacity=10+r()*150;x.remaining=r()*x.capacity;x.current_pct=r()*100;x.gas_pct=r()*15;x.flex_pct=50+r()*50;x.final_volume=x.remaining+(x.capacity-x.remaining)*(.01+.99*r());add=x.final_volume-x.remaining;f=r()*add;
 x.target_pct=(x.remaining*x.current_pct+f*x.flex_pct+(add-f)*x.gas_pct)/x.final_volume;
 assert(me_calculate(&x,&y)==ME_OK);assert(y.gas>=0&&y.flex>=0);assert(fabs(y.flex-f)<1e-7);assert(fabs(y.gas+y.flex-add)<1e-7);
 x.target_pct=101;assert(me_calculate(&x,&y)==ME_INVALID);assert(y.gas==0&&y.flex==0);
 }puts("100,000 deterministic reachable blend cases passed");return 0;}

/* SPDX-License-Identifier: MIT */
#ifndef ME_PARK_H
#define ME_PARK_H
#include <stdint.h>
#include <string.h>

/* Private worker stdout pipe. Shared gauge UDP frames cannot authorize edits. */
typedef struct { uint64_t started; uint32_t magic, stationary; } me_park_report;
#define ME_PARK_MAGIC 0x4d455031u
#define ME_PARK_VALID_MS 1200u

static inline int me_park_reply(const unsigned char *reply,int n) {
    static const unsigned char park[]={0x62,0xda,0x2e,0x00,0x06};
    return n==(int)sizeof park && !memcmp(reply,park,sizeof park);
}
static inline int me_stopped_reply(const unsigned char *reply,int n) {
    static const unsigned char stopped[]={0x41,0x0d,0x00};
    return n==(int)sizeof stopped && !memcmp(reply,stopped,sizeof stopped);
}
static inline int me_park_fresh(uint64_t at,uint64_t now) {
    return at && at<=now && now-at<ME_PARK_VALID_MS;
}
#endif

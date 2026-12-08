/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef LOA_CONTROLLER_NOTICE_STATE_H
#define LOA_CONTROLLER_NOTICE_STATE_H
#include <stdint.h>

enum { LOA_PAD_NOTICE_NONE, LOA_PAD_NOTICE_LOST, LOA_PAD_NOTICE_CONNECTED };
typedef struct {
    int seeded, present, lost_once, kind;
    uint64_t until_ns;
} LoaControllerNotice;

/* Wall-clock expiry is independent of guest FPS, pause state and network traffic.
 * A latched loss also covers unplugging before the first input-state sample. */
static inline void loa_controller_observe(LoaControllerNotice *s, int present,
                                           int latched_loss, uint64_t now) {
    present = !!present;
    int lost = (s->seeded && s->present && !present) || latched_loss;
    if (lost && (!s->seeded || s->present || !s->lost_once)) {
        s->lost_once = 1;
        s->kind = LOA_PAD_NOTICE_LOST;
        s->until_ns = now + UINT64_C(6000000000);
    }
    if (s->seeded && !s->present && present && s->lost_once) {
        s->kind = LOA_PAD_NOTICE_CONNECTED;
        s->until_ns = now + UINT64_C(3000000000);
    }
    s->seeded = 1;
    s->present = present;
}
static inline int loa_controller_notice_kind(const LoaControllerNotice *s, uint64_t now) {
    return now < s->until_ns ? s->kind : LOA_PAD_NOTICE_NONE;
}
#endif

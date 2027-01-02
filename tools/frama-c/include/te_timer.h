/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: timers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_TIMER_H__
#define __TE_FC_TE_TIMER_H__

#include_next "te_timer.h"

#include <te_framac.h>

/*
 * What the calls return is not promised, even for a timer which is not
 * started: this is what tests of timers check.
 */

/*@ requires \valid(timer);
    assigns *timer; */
extern te_errno te_timer_start(te_timer_t *timer, unsigned int timeout_s);

/*@ requires \valid(timer);
    assigns *timer; */
extern te_errno te_timer_restart(te_timer_t *timer, unsigned int timeout_s);

/*@ requires \valid(timer);
    assigns *timer; */
extern te_errno te_timer_stop(te_timer_t *timer);

/*@ requires \valid(timer);
    assigns \nothing; */
extern te_errno te_timer_expired(te_timer_t *timer);

#endif /* !__TE_FC_TE_TIMER_H__ */

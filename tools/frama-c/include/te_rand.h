/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: random numbers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_RAND_H__
#define __TE_FC_TE_RAND_H__

/* It is an inline function, get it out of the way */
#define te_rand_unsigned_div te_fc_real_te_rand_unsigned_div
#define te_rand_signed_div te_fc_real_te_rand_signed_div
#include_next "te_rand.h"
#undef te_rand_unsigned_div
#undef te_rand_signed_div

#include <te_framac.h>

/*
 * The result may be less than the minimum, since it is rounded down. The
 * remainder is not promised: provers get lost in it.
 */
/*@ requires min <= max;
    requires div > 0 && rem < div;
    assigns \nothing;
    ensures max <= UINTMAX_MAX - rem ==> \result <= max + rem; */
extern uintmax_t te_rand_unsigned_div(uintmax_t min, uintmax_t max,
                                      unsigned int div, unsigned int rem);

/*@ requires min <= max;
    requires div > 0 && mod < div;
    assigns \nothing; */
extern intmax_t te_rand_signed_div(intmax_t min, intmax_t max,
                                   unsigned int div, unsigned int mod);

/* That the value is in the range is not promised, there is a test of it */
/*@ requires min <= max;
    assigns \nothing; */
extern intmax_t te_rand_signed(intmax_t min, intmax_t max);

/*@ requires min <= max;
    assigns \nothing; */
extern uintmax_t te_rand_unsigned(uintmax_t min, uintmax_t max);

/*@ requires min < max;
    assigns \nothing;
    ensures min <= \result <= max && \result != exclude; */
extern int te_rand_range_exclude(int min, int max, int exclude);

#endif /* !__TE_FC_TE_RAND_H__ */

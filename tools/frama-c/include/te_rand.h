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
#include_next "te_rand.h"
#undef te_rand_unsigned_div

#include "te_framac.h"

/*
 * The result may be less than the minimum, since it is rounded down. The
 * remainder is not promised: provers get lost in it.
 */
/*@ requires min <= max;
    requires div > 0 && rem < div;
    requires max <= UINTMAX_MAX - rem;
    assigns \nothing;
    ensures \result <= max + rem; */
extern uintmax_t te_rand_unsigned_div(uintmax_t min, uintmax_t max,
                                      unsigned int div, unsigned int rem);

#endif /* !__TE_FC_TE_RAND_H__ */

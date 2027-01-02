/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: delays
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_SLEEP_H__
#define __TE_FC_SLEEP_H__

#define te_sleep            te_fc_real_te_sleep
#define te_msleep           te_fc_real_te_msleep
#define te_usleep           te_fc_real_te_usleep
#define te_motivated_sleep  te_fc_real_te_motivated_sleep
#define te_motivated_msleep te_fc_real_te_motivated_msleep
#define te_motivated_usleep te_fc_real_te_motivated_usleep
#include_next "te_sleep.h"
#undef te_sleep
#undef te_msleep
#undef te_usleep
#undef te_motivated_sleep
#undef te_motivated_msleep
#undef te_motivated_usleep

#include <limits.h>
#include <te_framac.h>

/*@ assigns \nothing; */
extern void te_sleep(unsigned int to_sleep);

/*@ requires to_sleep <= UINT_MAX / 1000;
    assigns \nothing; */
extern void te_msleep(unsigned int to_sleep);

/*@ assigns \nothing; */
extern void te_usleep(unsigned int to_sleep);

/*@ requires te_fc_str(why);
    assigns \nothing; */
extern void te_motivated_sleep(unsigned int to_sleep, const char *why);

/*@ requires te_fc_str(why);
    requires to_sleep <= UINT_MAX / 1000;
    assigns \nothing; */
extern void te_motivated_msleep(unsigned int to_sleep, const char *why);

/*@ requires te_fc_str(why);
    assigns \nothing; */
extern void te_motivated_usleep(unsigned int to_sleep, const char *why);

#endif /* !__TE_FC_SLEEP_H__ */

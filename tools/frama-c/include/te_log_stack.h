/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: log stack
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_LOG_STACK_H__
#define __TE_FC_LOG_STACK_H__

#include_next "te_log_stack.h"

#include <te_framac.h>

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
void te_log_stack_push_under(const char *user, const char *fmt, ...);

/*@ assigns \nothing; */
void te_log_stack_dump(te_log_level log_level);

/*@ assigns \nothing; */
void te_log_stack_maybe_reset(const char *here);

#endif /* !__TE_FC_LOG_STACK_H__ */

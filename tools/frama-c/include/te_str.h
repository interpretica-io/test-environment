/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: helpers for strings
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_STR_H__
#define __TE_FC_TE_STR_H__

#define te_str_is_null_or_empty te_fc_real_te_str_is_null_or_empty
#define te_str_empty_if_null te_fc_real_te_str_empty_if_null
#include_next "te_str.h"
#undef te_str_is_null_or_empty
#undef te_str_empty_if_null

#include "te_framac.h"

/*@ requires str == \null || te_fc_str(str);
    assigns \nothing;
    ensures \result <==> (str == \null || *str == '\0'); */
extern bool te_str_is_null_or_empty(const char *str);

/*@ requires str == \null || te_fc_str(str);
    assigns \nothing;
    ensures str != \null ==> \result == str;
    ensures te_fc_str(\result); */
extern const char *te_str_empty_if_null(const char *str);

#endif /* !__TE_FC_TE_STR_H__ */

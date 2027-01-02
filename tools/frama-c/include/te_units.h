/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: units of values
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_UNITS_H__
#define __TE_FC_UNITS_H__

#include_next "te_units.h"

#include <te_framac.h>

/* What the value is, even if it is a number, is not promised */
/*@ requires te_fc_str(str);
    requires \valid_read(type);
    requires \valid_read(type->units);
    requires \valid(value);
    assigns *value;
    ensures \result >= 0; */
extern te_errno te_unit_list_value_from_string(const char *str,
                                               const te_unit_list *type,
                                               double *value);

#endif /* !__TE_FC_UNITS_H__ */

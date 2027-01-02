/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: conversions of numbers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_NUMERIC_H__
#define __TE_FC_TE_NUMERIC_H__

#include_next "te_numeric.h"

#include <te_framac.h>
/** It is a type from the list */
#define te_fc_scalar_type(type_) \
    (TE_SCALAR_TYPE_INT8_T <= (type_) <= TE_SCALAR_TYPE_BOOL)

/* WP does not support arrays of unknown size */
extern const te_enum_map te_fc_scalar_type_names[TE_SCALAR_TYPE_BOOL + 2];
#define te_scalar_type_names te_fc_scalar_type_names

/** What te_scalar_dynamic_cast() returned last */
extern te_errno te_fc_scalar_cast_rc;

/*@ requires te_fc_scalar_type(type);
    assigns \nothing; */
extern uintmax_t te_scalar_type_max(te_scalar_type type);

/*@ requires te_fc_scalar_type(type);
    assigns \nothing; */
extern intmax_t te_scalar_type_min(te_scalar_type type);

/*@ requires te_fc_scalar_type(type);
    assigns \nothing;
    ensures 0 < \result <= sizeof(uintmax_t); */
extern size_t te_scalar_type_sizeof(te_scalar_type type);

/*@ requires te_fc_scalar_type(type);
    assigns \nothing; */
extern bool te_scalar_type_is_signed(te_scalar_type type);

/* What the value becomes is not promised, there is a test of it */
/*@ requires te_fc_scalar_type(src_type) && te_fc_scalar_type(dst_type);
    requires src != \null;
    requires \valid(dst + (0 .. sizeof(uintmax_t) - 1));
    assigns dst[0 .. sizeof(uintmax_t) - 1], te_fc_scalar_cast_rc;
    ensures \result == te_fc_scalar_cast_rc; */
extern te_errno te_fc_scalar_cast(te_scalar_type src_type, const void *src,
                                  te_scalar_type dst_type, uint8_t *dst);
#define te_scalar_dynamic_cast(src_type_, src_, dst_type_, dst_) \
    te_fc_scalar_cast(src_type_, src_, dst_type_, dst_)

/* There are only the types tests use, for WP to see what is assigned */
/*@ requires \valid(dst);
    assigns *dst; */
extern void te_fc_scalar_random_int8(te_scalar_type type, int8_t *dst);

/*@ requires \valid(dst);
    assigns *dst; */
extern void te_fc_scalar_random_uint8(te_scalar_type type, uint8_t *dst);

/*@ requires \valid(dst);
    assigns *dst; */
extern void te_fc_scalar_random_bool(te_scalar_type type, bool *dst);

#define te_scalar_random(type_, dst_) \
    _Generic((dst_),                                                \
             int8_t *: te_fc_scalar_random_int8,                    \
             uint8_t *: te_fc_scalar_random_uint8,                  \
             bool *: te_fc_scalar_random_bool)(type_, dst_)

#endif /* !__TE_FC_TE_NUMERIC_H__ */

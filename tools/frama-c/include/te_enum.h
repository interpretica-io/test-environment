/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: mapping of enumerations
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_ENUM_H__
#define __TE_FC_ENUM_H__

#define te_enum_map_from_value te_fc_real_te_enum_map_from_value
#include_next "te_enum.h"
#undef te_enum_map_from_value

#include "te_framac.h"

/* What is mapped to what is not promised, there is a test of it */

/*@ requires \valid_read(map);
    requires te_fc_str(name);
    assigns \nothing; */
extern int te_enum_map_from_str(const te_enum_map *map, const char *name,
                                int unknown_val);

/*@ requires \valid_read(map);
    assigns \nothing;
    ensures \result == \null || \result == unknown || te_fc_str(\result); */
extern const char *te_enum_map_from_any_value(const te_enum_map *map,
                                              int value,
                                              const char *unknown);

/* It aborts if there is no such value */
/*@ requires \valid_read(map);
    assigns \nothing;
    ensures te_fc_str(\result); */
extern const char *te_enum_map_from_value(const te_enum_map *map, int value);

/*@ requires \valid_read(map);
    requires str == \null || te_fc_str(str);
    requires next == \null || \valid(next);
    assigns *next;
    ensures next != \null ==> *next == \null || te_fc_result_str(*next); */
extern int te_enum_parse_longest_match(const te_enum_map *map, int defval,
                                       bool exact_match, const char *str,
                                       char **next);

/*@ requires minval <= maxval;
    requires room: \valid(map + (0 .. maxval - minval + 1));
    assigns map[0 .. maxval - minval + 1];
    ensures \forall integer m_; 0 <= m_ <= maxval - minval + 1 ==>
      map[m_].name == \null || te_fc_str(map[m_].name); */
extern void te_enum_map_fill_by_conversion(te_enum_map *map,
                                           int minval, int maxval,
                                           const char *(*val2str)(int val));

/*@ requires \valid_read(trn);
    assigns \nothing; */
extern int te_enum_translate(const te_enum_trn *trn, int value, bool reverse,
                             int unknown_val);

/*@ requires minval <= maxval;
    requires room: \valid(trn + (0 .. maxval - minval + 1));
    assigns trn[0 .. maxval - minval + 1]; */
extern void te_enum_trn_fill_by_conversion(te_enum_trn *trn,
                                           int minval, int maxval,
                                           int (*val2val)(int val));

/*@ requires \valid_read(bm_conv);
    requires result == \null || \valid(result);
    assigns *result;
    ensures \result >= 0; */
extern te_errno te_enum_bitmask_convert(const te_enum_bitmask_conv *bm_conv,
                                        uint64_t bm, bool reverse,
                                        uint64_t *result);

/*
 * Which action is called is not known, so its status is not, too. Actions
 * which change something are not modelled.
 */
/*@ requires te_fc_str(name);
    assigns \nothing; */
extern int te_fc_enum_dispatch(const char *name, void (*unknown)(void));

#undef TE_ENUM_DISPATCH
#define TE_ENUM_DISPATCH(table_, unknown_, name_, retval_, ...) \
    do {                                                        \
        (retval_) = te_fc_enum_dispatch(name_,                  \
                                        (void (*)(void))unknown_); \
    } while (0)

#endif /* !__TE_FC_ENUM_H__ */

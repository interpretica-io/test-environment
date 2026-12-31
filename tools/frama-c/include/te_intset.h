/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: sets of integers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_INTSET_H__
#define __TE_FC_INTSET_H__

/* These are inline functions, get them out of the way */
#define te_bits_parse           te_fc_real_te_bits_parse
#define te_bits2string          te_fc_real_te_bits2string
#define te_charset_clear        te_fc_real_te_charset_clear
#define te_charset_add_range    te_fc_real_te_charset_add_range
#define te_charset_remove_range te_fc_real_te_charset_remove_range
#include_next "te_intset.h"
#undef te_bits_parse
#undef te_bits2string
#undef te_charset_clear
#undef te_charset_add_range
#undef te_charset_remove_range

#include "te_framac.h"

/* What is in a set is not promised, there is a test of it */

/*@ requires te_fc_str(str);
    requires \valid(val);
    assigns *val;
    ensures \result >= 0; */
extern te_errno te_bits_parse(const char *str, uint64_t *val);

/*@ assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_bits2string(uint64_t val);

/*@ requires minval <= maxval;
    requires \valid_read((char *)subset) && \valid_read((char *)superset);
    assigns \nothing;
    ensures \result == 0 || \result == 1; */
extern bool te_intset_generic_is_subset(const te_intset_ops *ops,
                                        int minval, int maxval,
                                        const void *subset,
                                        const void *superset);

/*@ requires \valid(cset);
    assigns *cset; */
extern void te_charset_clear(te_charset *cset);

/*@ requires \valid(cset);
    requires in_order: minbyte <= maxbyte;
    assigns *cset; */
extern void te_charset_add_range(te_charset *cset, uint8_t minbyte,
                                 uint8_t maxbyte);

/*@ requires \valid(cset);
    requires in_order: minbyte <= maxbyte;
    assigns *cset; */
extern void te_charset_remove_range(te_charset *cset, uint8_t minbyte,
                                    uint8_t maxbyte);

/*@ requires \valid(cset);
    requires te_fc_str(str);
    assigns *cset; */
extern void te_charset_add_from_string(te_charset *cset, const char *str);

/*@ requires \valid_read(cset);
    requires \valid(buf + (0 .. UINT8_MAX));
    assigns buf[0 .. UINT8_MAX]; */
extern void te_charset_get_bytes(const te_charset *cset, uint8_t *buf);

/** What te_charset_check_bytes() returned last */
extern bool te_fc_bytes_in_set;

/*@ requires \valid_read(cset);
    requires len == 0 || \valid_read(bytes + (0 .. len - 1));
    assigns te_fc_bytes_in_set;
    ensures \result == te_fc_bytes_in_set; */
extern bool te_charset_check_bytes(const te_charset *cset, size_t len,
                                   const uint8_t *bytes);

#endif /* !__TE_FC_INTSET_H__ */

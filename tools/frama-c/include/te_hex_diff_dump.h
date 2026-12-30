/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: dumps of differences
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_HEX_DIFF_DUMP_H__
#define __TE_FC_TE_HEX_DIFF_DUMP_H__

#include_next "te_hex_diff_dump.h"

#include "te_framac.h"
#include "te_string.h"

/* What is in the dump is not promised, it is what tests check */
/*@ requires \valid_read((const uint8_t *)expected + (0 .. exp_len - 1));
    requires \valid_read((const uint8_t *)actual + (0 .. actual_len - 1));
    requires initialised: te_fc_string_init(dest);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_string_set(dest); */
extern void te_hex_diff_dump(const void *expected, size_t exp_len,
                             const void *actual, size_t actual_len,
                             size_t offset, te_string *dest);

/*@ requires \valid_read((const uint8_t *)expected + (0 .. exp_len - 1));
    requires \valid_read((const uint8_t *)actual + (0 .. actual_len - 1));
    assigns \nothing; */
extern void te_hex_diff_log(const void *expected, size_t exp_len,
                            const void *actual, size_t actual_len,
                            size_t offset,
                            const char *file, int line,
                            unsigned int log_level,
                            const char *entity, const char *user);

#endif /* !__TE_FC_TE_HEX_DIFF_DUMP_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: buffers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_BUFS_H__
#define __TE_FC_BUFS_H__

/* These are inline functions, get them out of the way */
#define te_make_buf         te_fc_real_te_make_buf
#define te_make_buf_by_len  te_fc_real_te_make_buf_by_len
#define te_compare_bufs     te_fc_real_te_compare_bufs
#include_next "te_bufs.h"
#undef te_make_buf
#undef te_make_buf_by_len
#undef te_compare_bufs

#include "te_framac.h"

/*@ requires min <= max;
    requires p_len == \null || \valid(p_len);
    assigns *p_len;
    ensures \result != \null;
    ensures p_len != \null ==> min <= *p_len <= max &&
      \valid((char *)\result + (0 .. *p_len - 1));
    ensures \valid((char *)\result + (0 .. min - 1)); */
extern void *te_make_buf(size_t min, size_t max, size_t *p_len);

/*@ assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. len - 1)); */
extern void *te_make_buf_by_len(size_t len);

/*@ requires exp_len == 0 || \valid_read((char *)exp_buf);
    requires actual_len == 0 || \valid_read((char *)actual_buf);
    assigns \nothing; */
extern bool te_compare_bufs(const void *exp_buf, size_t exp_len,
                            unsigned int n_copies,
                            const void *actual_buf, size_t actual_len,
                            unsigned int log_level);
#define te_compare_bufs(exp_, exp_len_, n_, buf_, len_, level_) \
    te_compare_bufs(TE_FC_IN(exp_, exp_len_), exp_len_, n_, \
                    TE_FC_IN(buf_, len_), len_, level_)

#endif /* !__TE_FC_BUFS_H__ */

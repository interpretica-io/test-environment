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
#define te_make_printable_buf         te_fc_real_te_make_printable_buf
#define te_make_printable_buf_by_len  te_fc_real_te_make_printable_buf_len
#define te_fill_buf         te_fc_real_te_fill_buf
#include_next "te_bufs.h"
#undef te_fill_buf
#undef te_make_buf
#undef te_make_buf_by_len
#undef te_compare_bufs
#undef te_make_printable_buf
#undef te_make_printable_buf_by_len

#include <te_framac.h>

/*@ requires min <= max;
    requires p_len == \null || \valid(p_len);
    assigns *p_len;
    ensures \result != \null;
    ensures p_len != \null ==> min <= *p_len <= max &&
      \valid((char *)\result + (0 .. *p_len - 1));
    ensures p_len != \null && max < TE_FC_POOL_SIZE ==>
      te_fc_result_buf(\result, *p_len);
    ensures \valid((char *)\result + (0 .. min - 1)); */
extern void *te_make_buf(size_t min, size_t max, size_t *p_len);

/*@ assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. len - 1)); */
extern void *te_make_buf_by_len(size_t len);

/*
 * It is NULL if the specification is wrong. That the length is in the range
 * is not promised, since there is a test of it.
 */
/*@ requires min <= max;
    requires te_fc_str(spec);
    requires p_len == \null || \valid(p_len);
    assigns *p_len;
    ensures \result != \null && p_len != \null ==>
      \valid((char *)\result + (0 .. *p_len - 1));
    ensures \result != \null ==>
      \valid((char *)\result + (0 .. min - 1)); */
extern void *te_make_spec_buf(size_t min, size_t max, size_t *p_len,
                              const char *spec);

/*@ requires len == 0 || \valid((char *)buf + (0 .. len - 1));
    requires te_fc_str(spec);
    assigns ((char *)buf)[0 .. len - 1]; */
extern te_errno te_fill_spec_buf(void *buf, size_t len, const char *spec);

/*@ requires len == 0 || \valid((char *)buf + (0 .. len - 1));
    assigns ((char *)buf)[0 .. len - 1]; */
extern void te_fill_buf(void *buf, size_t len);

/** What te_fc_compare_bufs() returned last */
extern bool te_fc_same_bufs;

/* te_compare_bufs() for the test of it: nothing is promised */
/*@ assigns te_fc_same_bufs;
    ensures \result == te_fc_same_bufs; */
extern bool te_fc_compare_bufs(const void *exp_buf, size_t exp_len,
                               unsigned int n_copies,
                               const void *actual_buf, size_t actual_len,
                               unsigned int log_level);

/*@ assigns \nothing;
    ensures \result <==>
      actual_len == n_copies * exp_len &&
      te_fc_same_bytes((char *)exp_buf, exp_len, n_copies,
                       (char *)actual_buf);
    ensures single: n_copies == 1 && \result ==>
      (\forall integer i; 0 <= i < exp_len ==>
        ((char *)actual_buf)[i] == ((char *)exp_buf)[i]); */
extern bool te_compare_bufs(const void *exp_buf, size_t exp_len,
                            unsigned int n_copies,
                            const void *actual_buf, size_t actual_len,
                            unsigned int log_level);
#define te_compare_bufs(exp_, exp_len_, n_, buf_, len_, level_) \
    ({                                                              \
        TE_FC_CHECK_IN(exp_, exp_len_);                             \
        TE_FC_CHECK_IN(buf_, len_);                                 \
        TE_FC_BYTES(exp_) && TE_FC_BYTES(buf_) ?                    \
            te_compare_bufs(exp_, exp_len_, n_, buf_, len_, level_) : \
            te_fc_any() != 0;                                       \
    })

/*@ requires min <= max;
    requires p_len == \null || \valid(p_len);
    assigns *p_len;
    ensures p_len != \null ==> min <= *p_len <= max &&
      \valid(\result + (0 .. *p_len - 1));
    ensures \result != \null && valid_read_string(\result) &&
      strlen(\result) < SIZE_MAX;
    ensures max < TE_FC_POOL_SIZE ==> te_fc_result_ptr(\result);
    ensures p_len != \null && min > 0 ==> strlen(\result) == *p_len - 1;
    ensures \valid(\result + (0 .. min - 1)); */
extern char *te_make_printable_buf(size_t min, size_t max, size_t *p_len);

/*@ assigns \nothing;
    ensures \result != \null && valid_read_string(\result) &&
      strlen(\result) < SIZE_MAX;
    ensures \valid(\result + (0 .. len - 1)); */
extern char *te_make_printable_buf_by_len(size_t len);

/** What te_compare_iovecs() returned last */
extern bool te_fc_same_iovecs;

/** All that the vectors point to is there */
#define te_fc_iovecs(vec_, num_) \
    (\valid_read((vec_) + (0 .. (num_) - 1)) && \
     \forall integer v_; 0 <= v_ < (num_) ==> \
     (vec_)[v_].iov_base == \null || (vec_)[v_].iov_len == 0 || \
     \valid_read((char *)(vec_)[v_].iov_base + \
                 (0 .. (vec_)[v_].iov_len - 1)))

/* What the vectors have to be alike is only said by the result */
/*@ requires expected: te_fc_iovecs(exp, n_exp);
    requires actual: te_fc_iovecs(actual, n_actual);
    assigns te_fc_same_iovecs;
    ensures \result == te_fc_same_iovecs; */
extern bool te_compare_iovecs(size_t n_exp, const struct iovec *exp,
                              size_t n_actual, const struct iovec *actual,
                              unsigned int log_level);

#endif /* !__TE_FC_BUFS_H__ */

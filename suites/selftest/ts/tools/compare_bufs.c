/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs. All rights reserved. */
/** @file
 * @brief Test for buffer comparison functions.
 *
 * Testing buffer comparison functions.
 */

/** @page tools_compare_bufs te_compare_bufs test
 *
 * @objective Testing buffer comparison functions.
 *
 * Test the correctness of te_compare_bufs and
 * te_compare_iovecs functions.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/compare_bufs"

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_mem.h"
#include "te_bufs.h"

#ifdef __FRAMAC__
/* The usual contract promises what is tested here */
#undef te_compare_bufs
#define te_compare_bufs te_fc_compare_bufs
#endif

/* How many pairs of buffers were checked, for proofs only */
//@ ghost unsigned int te_fc_checked;

/** Maximum number of copies of a buffer which are compared */
#define MAX_COPIES 2

/* The buffers are really equal if they are expected to be, for proofs only */
#define te_fc_equal(exp_, exp_len_, n_, buf_, len_) \
    ((len_) == (n_) * (exp_len_) && \
     (\forall integer i_; 0 <= i_ < (exp_len_) ==> \
      (buf_)[i_] == (exp_)[i_]) && \
     ((n_) == 2 ==> \
      (\forall integer i_; 0 <= i_ < (exp_len_) ==> \
       (buf_)[(exp_len_) + i_] == (exp_)[i_])))

/*@ requires 1 <= n_copies <= MAX_COPIES;
    requires 1 <= exp_len <= INT_MAX / 2 && actual_len <= INT_MAX;
    requires \valid_read((uint8_t *)exp_buf + (0 .. exp_len - 1));
    requires \valid_read((uint8_t *)actual + (0 .. actual_len - 1));
    requires right: (expected != 0) <==>
      te_fc_equal((uint8_t *)exp_buf, exp_len, n_copies,
                  (uint8_t *)actual, actual_len);
    assigns te_fc_same_bufs, te_fc_same_iovecs;
    ensures \result != 0 ==>
      te_fc_same_bufs == expected && te_fc_same_iovecs == expected;
    ensures \result == 0 ==>
      te_fc_same_bufs != expected || te_fc_same_iovecs != expected; */
static bool
do_compare(void *exp_buf, size_t exp_len, unsigned n_copies,
           void *actual, size_t actual_len,
           bool expected)
{
    struct iovec exp_vec[2 * MAX_COPIES];
    struct iovec actual_vec[2];
    size_t split_at;
    unsigned int i;

    TEST_SUBSTEP("Comparing plain buffers");
    if (te_compare_bufs(exp_buf, exp_len, n_copies,
                        actual, actual_len, TE_LL_RING) != expected)
        return false;

    TEST_SUBSTEP("Comparing iovecs");

    split_at = rand_range(0, actual_len);
    actual_vec[0].iov_base = actual;
    actual_vec[0].iov_len = split_at;
    actual_vec[1].iov_base = (uint8_t *)actual + split_at;
    actual_vec[1].iov_len = actual_len - split_at;

    /*@ loop invariant 0 <= i <= n_copies;
        loop invariant \forall integer v_; 0 <= v_ < 2 * i ==>
          exp_vec[v_].iov_len == 0 ||
          \valid_read((char *)exp_vec[v_].iov_base +
                      (0 .. exp_vec[v_].iov_len - 1));
        loop assigns i, split_at, exp_vec[0 .. 2 * MAX_COPIES - 1];
        loop variant n_copies - i; */
    for (i = 0; i < n_copies; i++)
    {
        split_at = rand_range(0, exp_len);
        exp_vec[2 * i].iov_base = exp_buf;
        exp_vec[2 * i].iov_len = split_at;
        exp_vec[2 * i + 1].iov_base = (uint8_t *)exp_buf + split_at;
        exp_vec[2 * i + 1].iov_len = exp_len - split_at;
    }

    return te_compare_iovecs(2 * n_copies, exp_vec, 2, actual_vec,
                             TE_LL_RING) == expected;
}

/*@ requires 1 <= buf_len <= INT_MAX;
    requires \valid((uint8_t *)buf + (0 .. buf_len - 1));
    assigns ((uint8_t *)buf)[0 .. buf_len - 1], te_fc_same_iovecs,
      te_fc_jump;
    ensures te_fc_same_iovecs; */
static void
compare_iovec_hole(void *buf, size_t buf_len)
{
    size_t hole_start;
    size_t hole_end;
    struct iovec exp_vec[3];
    struct iovec actual_vec[1] = {{.iov_base = buf, .iov_len = buf_len}};

    hole_start = rand_range(0, buf_len - 1);
    hole_end = rand_range(hole_start, buf_len - 1);
    memset((uint8_t *)buf + hole_start, '\0', hole_end - hole_start + 1);

    exp_vec[0].iov_base = buf;
    exp_vec[0].iov_len = hole_start;
    exp_vec[1].iov_base = NULL;
    exp_vec[1].iov_len = hole_end - hole_start + 1;
    exp_vec[2].iov_base = (uint8_t *)buf + hole_end + 1;
    exp_vec[2].iov_len = buf_len - hole_end - 1;

    if (!te_compare_iovecs(3, exp_vec, 1, actual_vec, TE_LL_RING))
    {
        /*@ assert defect: !te_fc_same_iovecs; */
        TEST_VERDICT("The iovec with a hole is not equal to the buffer");
    }
}

/*@ requires 1 <= buf_len <= INT_MAX / 2;
    requires \valid(buf1 + (0 .. buf_len - 1));
    requires \valid(buf2 + (0 .. 2 * buf_len - 1));
    requires \separated(buf1 + (0 .. buf_len - 1),
                        buf2 + (0 .. 2 * buf_len - 1));
    assigns buf1[0 .. buf_len - 1], buf2[0 .. 2 * buf_len - 1],
      te_fc_same_bufs, te_fc_same_iovecs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_buffers(uint8_t *buf1, uint8_t *buf2, size_t buf_len)
{
    size_t diff_at;

    TEST_STEP("Compare a buffer to itself");
    if (!do_compare(buf1, buf_len, 1, buf1, buf_len, true))
    {
        /*@ assert defect: !te_fc_same_bufs || !te_fc_same_iovecs; */
        TEST_VERDICT("The buffer is not equal to itself");
    }
    /*@ assert objective_1: te_fc_same_bufs && te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer to a duplicate buffer");
    memcpy(buf2, buf1, buf_len);
    memcpy(buf2 + buf_len, buf1, buf_len);
    if (!do_compare(buf1, buf_len, 2, buf2, 2 * buf_len,
                    true))
    {
        /*@ assert defect: !te_fc_same_bufs || !te_fc_same_iovecs; */
        TEST_VERDICT("The buffer is not equal to itself");
    }
    /*@ assert objective_2: te_fc_same_bufs && te_fc_same_iovecs; */

    TEST_STEP("Compare two buffers with a single difference");
    diff_at = rand_range(0, buf_len - 1);
    buf2[diff_at] = ~buf2[diff_at];
    if (!do_compare(buf1, buf_len, 1, buf2, buf_len, false))
    {
        /*@ assert defect: te_fc_same_bufs || te_fc_same_iovecs; */
        TEST_VERDICT("The unequal buffers are equal");
    }
    /*@ assert objective_3: !te_fc_same_bufs && !te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer with a corrupted duplicate");
    buf2[diff_at] = ~buf2[diff_at];
    buf2[buf_len + diff_at] = ~buf2[diff_at];
    if (!do_compare(buf1, buf_len, 2, buf2, 2 * buf_len,
                    false))
    {
        /*@ assert defect: te_fc_same_bufs || te_fc_same_iovecs; */
        TEST_VERDICT("The unequal buffers are equal");
    }
    /*@ assert objective_4: !te_fc_same_bufs && !te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer with a double-corrupted duplicate");
    buf2[diff_at] = ~buf2[diff_at];
    if (!do_compare(buf1, buf_len, 2, buf2, 2 * buf_len,
                   false))
    {
        /*@ assert defect: te_fc_same_bufs || te_fc_same_iovecs; */
        TEST_VERDICT("The unequal buffers are equal");
    }
    /*@ assert objective_5: !te_fc_same_bufs && !te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer with its truncated version");
    if (!do_compare(buf1, buf_len, 1, buf1, buf_len - 1,
                   false))
    {
        /*@ assert defect: te_fc_same_bufs || te_fc_same_iovecs; */
        TEST_VERDICT("The buffers of unequal size are equal");
    }
    /*@ assert objective_6: !te_fc_same_bufs && !te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer with its truncated corrupted version");
    if (!do_compare(buf1, buf_len, 1, buf2, buf_len - 1,
                    false))
    {
        /*@ assert defect: te_fc_same_bufs || te_fc_same_iovecs; */
        TEST_VERDICT("The unequal buffers are equal");
    }
    /*@ assert objective_7: !te_fc_same_bufs && !te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer with its extended version");
    if (!do_compare(buf2, buf_len, 1, buf2, buf_len + 1,
                    false))
    {
        /*@ assert defect: te_fc_same_bufs || te_fc_same_iovecs; */
        TEST_VERDICT("The buffers of unequal size are equal");
    }
    /*@ assert objective_8: !te_fc_same_bufs && !te_fc_same_iovecs; */

    TEST_STEP("Compare a buffer with a hole");
    compare_iovec_hole(buf1, buf_len);
    /*@ assert objective_hole: te_fc_same_iovecs; */
    //@ ghost te_fc_checked++;
}

int
main(int argc, char **argv)
{
    unsigned int min_len;
    unsigned int max_len;
    unsigned int n_iterations;
    unsigned int i;

    TEST_START;

    TEST_GET_UINT_PARAM(min_len);
    TEST_GET_UINT_PARAM(max_len);
    TEST_GET_UINT_PARAM(n_iterations);

    /*@ admit params: 1 <= min_len <= max_len <= INT_MAX / 2; */
    //@ ghost te_fc_checked = 0;

    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_pool[0 .. TE_FC_POOL_SIZE - 1], te_fc_checked,
          te_fc_same_bufs, te_fc_same_iovecs, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t buf_len;
        uint8_t *buf1 = te_make_buf(min_len, max_len, &buf_len);
        uint8_t *buf2 = tapi_malloc(2 * buf_len);

        /*@ admit separated: \separated(buf1 + (0 .. buf_len - 1),
                                        buf2 + (0 .. 2 * buf_len - 1)); */
        check_buffers(buf1, buf2, buf_len);

        free(buf1);
        free(buf2);
    }
    /* See objective_* for what was checked in every iteration */
    /*@ assert objective: te_fc_checked == n_iterations; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

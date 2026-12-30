/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs. All rights reserved. */
/** @file
 * @brief Test for allocator functions.
 *
 * Testing allocator functions.
 */

/** @page tools_alloc te_alloc.h test
 *
 * @objective Testing allocator functions.
 *
 * Test the correctness of allocator functions.
 *
 * The test is more useful when run under valgrind.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/alloc"

#include "te_config.h"

#include <string.h>

#include "tapi_test.h"
#include "te_bufs.h"
#include "te_alloc.h"

/* How many extents were as expected, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ requires offset < buf_size;
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_adjust_extent(size_t buf_size, size_t offset, size_t length,
                    bool exp_adjusted, size_t exp_length)
{
    bool adjusted = te_alloc_adjust_extent(buf_size, offset, &length);

    if (exp_adjusted != adjusted)
    {
        /*@ assert defect: exp_adjusted != adjusted; */
        TEST_VERDICT("Length %s when it %s",
                     adjusted ? "adjusted" : "not adjusted",
                     exp_adjusted ? "should" : "shouldn't");
    }

    if (length != exp_length)
    {
        /*@ assert defect: length != exp_length; */
        TEST_VERDICT("Expected length %zu, actually %zu",
                     exp_length, length);
    }

    /*@ assert objective_extent: adjusted == exp_adjusted &&
          length == exp_length; */
    //@ ghost te_fc_checked++;
}

int
main(int argc, char **argv)
{
    unsigned int i;
    unsigned int min_len;
    unsigned int max_len;
    unsigned int n_iterations;

    TEST_START;

    TEST_GET_UINT_PARAM(min_len);
    TEST_GET_UINT_PARAM(max_len);
    TEST_GET_UINT_PARAM(n_iterations);
    /*@ admit params: 1 <= min_len <= max_len < INT_MAX; */
    //@ ghost te_fc_checked = 0;

    TEST_STEP("Testing memdup");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t len;
        void *buf = te_make_buf(min_len, max_len, &len);
        void *copy;

        copy = TE_MEMDUP(buf, len);
        if (!te_compare_bufs(buf, len, 1, copy, len, TE_LL_ERROR))
        {
            /*@ assert defect: !te_fc_same_bytes((char *)buf, len, 1, (char *)copy); */
            TEST_VERDICT("The copy differs from the original");
        }
        /*@ assert objective_memdup: te_fc_same_bytes((char *)buf, len, 1,
              (char *)copy); */
        free(copy);
        free(buf);
    }

    TEST_STEP("Testing strdup");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t len;
        char *buf = te_make_printable_buf(min_len, max_len, &len);
        char *copy;
        size_t copy_len;

        copy = TE_STRDUP(buf);
        copy_len = strlen(copy) + 1;
        if (!te_compare_bufs(buf, len, 1, copy, copy_len, TE_LL_ERROR))
        {
            /*@ assert defect: !(copy_len == len && te_fc_same_bytes(buf, len, 1, copy)); */
            TEST_VERDICT("The copy differs from the original");
        }
        /*@ assert objective_strdup: copy_len == len &&
              te_fc_same_bytes(buf, len, 1, copy); */
        free(copy);
        free(buf);
    }

    TEST_STEP("Testing strndup");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t len;
        char *buf = te_make_printable_buf(min_len, max_len, &len);
        char *copy;
        size_t copy_len;
        size_t trunc_at = rand_range(0, 10);

        copy = TE_STRNDUP(buf, len + trunc_at);
        copy_len = strlen(copy) + 1;
        if (!te_compare_bufs(buf, len, 1, copy, copy_len, TE_LL_ERROR))
        {
            /*@ assert defect: !(copy_len == len && te_fc_same_bytes(buf, len, 1, copy)); */
            TEST_VERDICT("The copy differs from the original");
        }
        /*@ assert objective_strndup: copy_len == len &&
              te_fc_same_bytes(buf, len, 1, copy); */
        free(copy);
        free(buf);
    }

    TEST_STEP("Testing strndup with limit");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t len;
        char *buf = te_make_printable_buf(min_len, max_len, &len);
        char *copy;
        size_t trunc_at;

        trunc_at = rand_range(0, len - 1);
        copy = TE_STRNDUP(buf, trunc_at);
        if (copy[trunc_at] != '\0')
        {
            /*@ assert defect: copy[trunc_at] != 0; */
            TEST_VERDICT("The copy is not null terminated");
        }
        if (!te_compare_bufs(buf, trunc_at, 1, copy, trunc_at, TE_LL_ERROR))
        {
            /*@ assert defect: !te_fc_same_bytes(buf, trunc_at, 1, copy); */
            TEST_VERDICT("The copy differs from the original");
        }
        /*@ assert objective_limit: copy[trunc_at] == 0 &&
              te_fc_same_bytes(buf, trunc_at, 1, copy); */
        free(copy);
        free(buf);
    }

    TEST_STEP("Checking overflow checker");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, te_fc_jump, te_fc_alloc_valid;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        /* Mask for the lower-half bits of size_t */
        static const size_t low_mask =
            ((size_t)1 << (sizeof(size_t) * CHAR_BIT / 2)) - 1;
        static const size_t high_bit =
            (size_t)1 << (sizeof(size_t) * CHAR_BIT - 1);
        size_t nmemb = (size_t)rand() & low_mask;
        size_t size = (size_t)rand() & low_mask;

        if (!te_is_valid_alloc(nmemb, size))
        {
            ERROR("%zu * %zu erroneously detected as overflow",
                  nmemb, size);
            /*@ assert defect: !te_fc_alloc_valid; */
            TEST_VERDICT("Check for overflow failed");
        }

        /*@ assert objective_valid: te_fc_alloc_valid; */
        if (te_is_valid_alloc(nmemb | high_bit, size + 2))
        {
            ERROR("%zu * %zu not detected as overflow",
                  nmemb | high_bit, size + 1);
            /*@ assert defect: te_fc_alloc_valid; */
            TEST_VERDICT("Check for overflow failed");
        }

        /*@ assert objective_members: !te_fc_alloc_valid; */
        if (te_is_valid_alloc(nmemb + 2, size | high_bit))
        {
            ERROR("%zu * %zu not detected as overflow",
                  nmemb + 1, size | high_bit);
            /*@ assert defect: te_fc_alloc_valid; */
            TEST_VERDICT("Check for overflow failed");
        }
        /*@ assert objective_size: !te_fc_alloc_valid; */
    }

    TEST_STEP("Checking extent limiter");
    TEST_SUBSTEP("no overflow, no adjustment");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == (unsigned int)(0 * n_iterations + i);
        loop assigns i, te_fc_jump, te_fc_checked;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t buf_size = (size_t)rand_range(1, UINT16_MAX);
        size_t start = (size_t)rand_range(0, buf_size - 1);
        size_t length = (size_t)rand_range(0, buf_size - start);

        check_adjust_extent(buf_size, start, length, false, length);
    }

    TEST_SUBSTEP("no overflow, with adjustment");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == (unsigned int)(1 * n_iterations + i);
        loop assigns i, te_fc_jump, te_fc_checked;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t buf_size = (size_t)rand_range(1, UINT16_MAX);
        size_t start = (size_t)rand_range(0, buf_size - 1);
        size_t length = buf_size - start + (size_t)rand_range(1, UINT16_MAX);

        check_adjust_extent(buf_size, start, length, true, buf_size - start);
    }

    TEST_SUBSTEP("overflow, with adjustment");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == (unsigned int)(2 * n_iterations + i);
        loop assigns i, te_fc_jump, te_fc_checked;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        size_t buf_size = (size_t)rand_range(1, UINT16_MAX);
        size_t start = (size_t)rand_range(0, buf_size - 1);

        check_adjust_extent(buf_size, start, SIZE_MAX, true, buf_size - start);
    }

    /* See objective_* for what was checked in every iteration */
    /*@ assert objective: te_fc_checked == (unsigned int)(3 * n_iterations); */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

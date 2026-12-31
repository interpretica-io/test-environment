/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_vector.h sort and search functions
 *
 * Testing vector sorting and searching routines
 *
 */

/** @page tools_vector_search te_vector.h sort and search test
 *
 * @objective Testing vector sorting and searching routines
 *
 * Test the correctness of dynamic vector implementation.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/vector_search"

#include "te_config.h"

#include <string.h>

#include "tapi_test.h"
#include "te_vector.h"

/* How many searches were checked, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ requires \valid_read((int *)key1) && \valid_read((int *)key2);
    assigns \nothing;
    ensures \result == -1 || \result == 0 || \result == 1; */
static int
int_compare(const void *key1, const void *key2)
{
    const int *item1 = key1;
    const int *item2 = key2;

    if (*item1 < *item2)
        return -1;
    else if (*item1 > *item2)
        return 1;
    else
        return 0;
}

typedef struct key_range {
    int min;
    int max;
} key_range;

/*@ requires \valid_read((key_range *)key) && \valid_read((int *)elt);
    assigns \nothing;
    ensures \result == -1 || \result == 0 || \result == 1; */
static int
range_compare(const void *key, const void *elt)
{
    const key_range *range = key;
    const int *item = elt;

    if (range->max < *item)
        return -1;
    else if (range->min > *item)
        return 1;
    else
        return 0;
}

/*@ requires \valid_read(vector) && key != \null;
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_search(const te_vec *vector, const void *key,
             int (*search_func)(const void *, const void *),
             unsigned int exp_minpos, unsigned int exp_maxpos)
{
    unsigned int minpos;
    unsigned int maxpos;
    bool found = te_vec_search(vector, key, search_func, &minpos, &maxpos);

    if (!found)
    {
        /*@ assert defect: !found; */
        TEST_VERDICT("An element is not found when it should");
    }
    /*@ assert objective_found: found; */

    if (minpos != exp_minpos)
    {
        /*@ assert defect: minpos != exp_minpos; */
        TEST_VERDICT("Expected leftmost position is %u, but got %u",
                     exp_minpos, minpos);
    }
    /*@ assert objective_minpos: minpos == exp_minpos; */

    if (maxpos != exp_maxpos)
    {
        /*@ assert defect: maxpos != exp_maxpos; */
        TEST_VERDICT("Expected rightmost position is %u, but got %u",
                     exp_maxpos, maxpos);
    }
    /*@ assert objective_maxpos: maxpos == exp_maxpos; */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(vector) && vector->element_size == sizeof(int);
    requires p1 < n_elements && p2 < n_elements && n_elements < INT_MAX;
    requires vector->data.len == n_elements * sizeof(int);
    assigns vector->data.ptr, vector->data.size, vector->data.len, te_fc_jump;
    ensures vector->data.len == n_elements * sizeof(int); */
static void
swap_elements(te_vec *vector, unsigned int p1, unsigned int p2,
              unsigned int n_elements)
{
    int item1 = TE_VEC_GET(int, vector, p1);
    int item2 = TE_VEC_GET(int, vector, p2);
    size_t size;

    te_vec_replace(vector, p1, &item2);
    te_vec_replace(vector, p2, &item1);

    size = te_vec_size(vector);
    if (size != n_elements)
    {
        /*@ assert defect: size != n_elements; */
        TEST_VERDICT("There are %zu elements instead of %u after a swap",
                     size, n_elements);
    }
    /*@ assert objective_size: size == n_elements; */
}

int
main(int argc, char **argv)
{
    const unsigned int n_elements = 1000;
    te_vec vector = TE_VEC_INIT(int);
    unsigned int i;
    const int *iter;
    unsigned int n;
    bool found;
    int missing_key = 0;
    key_range range;

    TEST_START;

    TEST_STEP("Shuffle the initial vector");
    /*@ loop invariant 0 <= i <= n_elements;
        loop invariant vector.data.len == i * sizeof(int);
        loop assigns i, vector.data.ptr, vector.data.size, vector.data.len,
            te_fc_jump;
        loop variant n_elements - i; */
    for (i = 0; i < n_elements; i++)
        CHECK_RC(TE_VEC_APPEND_RVALUE(&vector, int, i * 2));

    /*@ loop invariant 0 <= i <= n_elements;
        loop invariant vector.data.len == n_elements * sizeof(int);
        loop assigns i, vector.data.ptr, vector.data.size, vector.data.len,
            te_fc_jump;
        loop variant n_elements - i; */
    for (i = 0; i < n_elements; i++)
    {
        int p1 = rand_range(0, n_elements - 1);
        int p2 = rand_range(0, n_elements - 1);

        swap_elements(&vector, p1, p2, n_elements);
    }

    TEST_STEP("Sort the vector and check it is sorted");
    te_vec_sort(&vector, int_compare);
    n = 0;
    /*@ loop invariant n == te_fc_vec_iter && n <= n_elements;
        loop invariant n == n_elements ==> iter == \null;
        loop invariant iter != \null ==> \valid_read(iter);
        loop assigns n, iter, te_fc_vec_iter, te_fc_jump;
        loop variant n_elements - n; */
    TE_VEC_FOREACH(&vector, iter)
    {
        size_t index = te_vec_get_index(&vector, iter);
        int item = *iter;

        if (index != n)
        {
            /*@ assert defect: index != n; */
            TEST_VERDICT("Index of item #%u is %zu", n, index);
        }
        /*@ assert objective_index: index == n; */
        if (item != (int)n * 2)
        {
            /*@ assert defect: item != n * 2; */
            TEST_VERDICT("Sorting failed for item #%u: it is %d, not %d",
                         n, item, (int)n * 2);
        }
        /*@ assert objective_sorted: item == n * 2; */
        n++;
    }
    if (n != n_elements)
    {
        /*@ assert defect: n != n_elements; */
        TEST_VERDICT("There are %u elements instead of %u", n, n_elements);
    }
    /*@ assert objective_all_sorted: n == n_elements; */

    //@ ghost te_fc_checked = 0;
    TEST_STEP("Check that existing values can be found");
    n = 0;
    /*@ loop invariant n == te_fc_vec_iter && n <= n_elements;
        loop invariant n == n_elements ==> iter == \null;
        loop invariant iter != \null ==> \valid_read(iter);
        loop invariant te_fc_checked == (n == 0 ? 0 : 3 * n - 1);
        loop assigns n, iter, range, te_fc_checked, te_fc_vec_iter, te_fc_jump;
        loop variant n_elements - n; */
    TE_VEC_FOREACH(&vector, iter)
    {
        int item = n * 2;

        range.min = item - 1;
        range.max = item + 1;

        check_search(&vector, iter, int_compare, n, n);
        check_search(&vector, &range, range_compare, n, n);

        if (n > 0)
        {
            range.min = item - 2;
            check_search(&vector, &range, range_compare, n - 1, n);
        }
        n++;
    }
    if (n != n_elements)
    {
        /*@ assert defect: n != n_elements; */
        TEST_VERDICT("There are %u elements instead of %u", n, n_elements);
    }
    /*@ assert objective_all_found: n == n_elements; */

    TEST_STEP("Do a all-overlapping range search");
    range.min = -1;
    range.max = n_elements * 2;
    check_search(&vector, &range, range_compare, 0, n_elements - 1);
    /*@ assert objective_searches: te_fc_checked == 3000; */

    TEST_STEP("Check that non-existing values are not found");
    /*@ loop invariant 0 <= i <= n_elements + 1;
        loop assigns i, missing_key, found, range, te_fc_jump;
        loop variant n_elements + 1 - i; */
    for (i = 0; i <= n_elements; i++)
    {
        /* Odd values are between elements, and the last one is too big */
        missing_key = i < n_elements ? (int)i * 2 - 1 : (int)i * 2;
        range.min = range.max = missing_key;

        found = te_vec_search(&vector, &missing_key, int_compare, NULL, NULL);
        if (found)
        {
            /*@ assert defect: found; */
            TEST_VERDICT("Item %d is found when it should not", missing_key);
        }
        /*@ assert objective_no_item: !found; */

        found = te_vec_search(&vector, &range, range_compare, NULL, NULL);
        if (found)
        {
            /*@ assert defect: found; */
            TEST_VERDICT("Item %d is found when it should not", missing_key);
        }
        /*@ assert objective_no_range: !found; */
    }

    /*@ assert objective: te_fc_checked == 3000 && i == 1001; */
    TEST_SUCCESS;

cleanup:

    te_vec_free(&vector);

    TEST_END;
}

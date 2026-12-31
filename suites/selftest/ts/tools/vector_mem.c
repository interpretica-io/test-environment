/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs. All rights reserved. */
/** @file
 * @brief Test for vector memory management.
 *
 * Testing vector memory management.
 */

/** @page tools_vector_mem te_vector.h test (memory management)
 *
 * @objective Testing vector memory management.
 *
 * Test the correctness of memory management in
 * vector functions.
 *
 * The test is more useful when run under valgrind.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/vector_mem"

#include "te_config.h"

#include <string.h>

#include "tapi_test.h"
#include "te_alloc.h"
#include "te_vector.h"

/* How many checks were passed, for proofs only */
//@ ghost unsigned int te_fc_checked;

static te_vec_item_destroy_fn count_destroy;
static unsigned int destroy_cnt;

/*@ assigns destroy_cnt; */
static void
count_destroy(const void *item)
{
    UNUSED(item);
    destroy_cnt++;
}

/* How to call the destructor, for proofs only */
#undef TE_FC_VEC_DESTROY
#define TE_FC_VEC_DESTROY() count_destroy(NULL)

/*@ requires \valid_read(vec) && vec->element_size == sizeof(int);
    requires in_range: (start + count) * sizeof(int) <= vec->data.len;
    requires start + count <= INT_MAX;
    assigns te_fc_jump; */
static void
check_zeroes(const te_vec *vec, size_t start, size_t count)
{
    size_t i;

    /*@ loop invariant start <= i <= start + count;
        loop assigns i, te_fc_jump;
        loop variant start + count - i; */
    for (i = start; i < start + count; i++)
    {
        int value = TE_VEC_GET(int, vec, i);

        if (value != 0)
        {
            ERROR("Unexpected value at index %zu: %d", i, value);
            /*@ assert defect: value != 0; */
            TEST_VERDICT("Element not zeroed");
        }
        /*@ assert objective_1: value == 0; */
    }
}

/*@ requires \valid_read(vec) && vec->element_size > 0;
    assigns te_fc_jump;
    ensures vec->data.len / vec->element_size == expected; */
static void
check_size(const te_vec *vec, size_t expected)
{
    size_t size = te_vec_size(vec);

    if (size != expected)
    {
        /*@ assert defect: size != expected; */
        TEST_VERDICT("Unexpected vector size: %zu != %zu", size, expected);
    }
    /*@ assert objective_size: size == expected; */
}

/*@ requires 1 <= max_elements < INT_MAX;
    assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_replace_extend(unsigned int max_elements)
{
    static const int value = 1;
    te_vec vector = TE_VEC_INIT_DESTROY(int, count_destroy);
    unsigned int index = rand_range(0, max_elements - 1);
    int real_value;

    destroy_cnt = 0;
    te_vec_replace(&vector, index, &value);
    if (te_vec_size(&vector) != index + 1)
    {
        /*@ assert defect:
              vector.data.len / vector.element_size != index + 1; */
        TEST_VERDICT("Unexpected vector size: %zu != %u",
                     te_vec_size(&vector), index + 1);
    }
    /*@ assert objective_2:
          vector.data.len / vector.element_size == index + 1; */
    real_value = TE_VEC_GET(int, &vector, index);
    if (real_value != value)
    {
        /*@ assert defect: real_value != value; */
        TEST_VERDICT("Unexpected value for %u: %d != %d",
                     index, real_value, value);
    }
    /*@ assert objective_3: real_value == value; */
    if (destroy_cnt > 0)
    {
        /*@ assert defect: destroy_cnt > 0; */
        TEST_VERDICT("A destructor called unexpectedly");
    }
    /*@ assert objective_4: destroy_cnt == 0; */
    check_zeroes(&vector, 0, index);

    destroy_cnt = 0;
    te_vec_free(&vector);
    if (destroy_cnt != index + 1)
    {
        /*@ assert defect: destroy_cnt != (unsigned int)(index + 1); */
        TEST_VERDICT("Destructor called %u times instead of %u",
                     destroy_cnt, index + 1);
    }
    /*@ assert objective_5: destroy_cnt == (unsigned int)(index + 1); */
    //@ ghost te_fc_checked++;
}

/*@ assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_append_replace(void)
{
    te_vec vector = TE_VEC_INIT_DESTROY(int, count_destroy);
    int value1 = rand();
    int value2 = rand();
    int value3 = rand();
    int got;

    destroy_cnt = 0;
    CHECK_RC(TE_VEC_APPEND(&vector, value1));
    CHECK_RC(TE_VEC_APPEND(&vector, value2));
    CHECK_RC(te_vec_append(&vector, NULL));

    te_vec_replace(&vector, 1, &value3);
    if (te_vec_size(&vector) != 3)
    {
        /*@ assert defect: vector.data.len / vector.element_size != 3; */
        TEST_VERDICT("Unexpected vector length: %zu instead of 3",
                     te_vec_size(&vector));
    }
    /*@ assert objective_6: vector.data.len / vector.element_size == 3; */
    if (destroy_cnt != 1)
    {
        /*@ assert defect: destroy_cnt != 1; */
        TEST_VERDICT("Destructor called %u times instead of 1",
                     destroy_cnt);
    }
    /*@ assert objective_7: destroy_cnt == 1; */

    got = TE_VEC_GET(int, &vector, 0);
    if (got != value1)
    {
        ERROR("Unexpected value for item 0: %d instead of %d",
              got, value1);
        /*@ assert defect: got != value1; */
        TEST_VERDICT("Value changed unexpectedly");
    }
    /*@ assert objective_8: got == value1; */

    got = TE_VEC_GET(int, &vector, 1);
    if (got != value3)
    {
        ERROR("Unexpected value for item 1: %d instead of %d",
              got, value3);
        /*@ assert defect: got != value3; */
        TEST_VERDICT("Value has not changed as expected");
    }
    /*@ assert objective_9: got == value3; */

    check_zeroes(&vector, 2, 1);

    te_vec_free(&vector);
    //@ ghost te_fc_checked++;
}

/*@ requires 1 <= max_elements < INT_MAX;
    assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_remove(unsigned int max_elements)
{
    unsigned int n = rand_range(1, max_elements);
    unsigned int remove_idx_end = rand_range(0, n - 1);
    unsigned int remove_idx_start = rand_range(0, remove_idx_end);
    unsigned int remove_count = remove_idx_end - remove_idx_start + 1;
    te_vec vector = TE_VEC_INIT_DESTROY(int, count_destroy);

    CHECK_RC(te_vec_append_array(&vector, NULL, n));
    check_zeroes(&vector, 0, n);

    destroy_cnt = 0;
    te_vec_remove(&vector, remove_idx_start, remove_count);
    if (te_vec_size(&vector) != n - remove_count)
    {
        ERROR("Vector size after removel should be %u, but is %zu",
              n - remove_count, te_vec_size(&vector));
        /*@ assert defect:
              vector.data.len / vector.element_size != n - remove_count; */
        TEST_VERDICT("Improper number of removed elements");
    }
    /*@ assert objective_10:
          vector.data.len / vector.element_size == n - remove_count; */
    if (destroy_cnt != remove_count)
    {
        /*@ assert defect: destroy_cnt != remove_count; */
        TEST_VERDICT("Destructor called %u times instead of %u",
                     destroy_cnt, remove_count);
    }
    /*@ assert objective_11: destroy_cnt == remove_count; */

    te_vec_free(&vector);
    //@ ghost te_fc_checked++;
}

/*@ requires 1 <= max_elements < INT_MAX;
    assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_remove_tail(unsigned int max_elements)
{
    unsigned int n = rand_range(1, max_elements);
    unsigned int remove_idx = rand_range(0, n - 1);
    te_vec vector = TE_VEC_INIT_DESTROY(int, count_destroy);

    CHECK_RC(te_vec_append_array(&vector, NULL, n));
    check_zeroes(&vector, 0, n);

    destroy_cnt = 0;
    te_vec_remove(&vector, remove_idx, SIZE_MAX);
    if (te_vec_size(&vector) != remove_idx)
    {
        ERROR("Vector size after removel should be %u, but is %zu",
              remove_idx, te_vec_size(&vector));
        /*@ assert defect:
              vector.data.len / vector.element_size != remove_idx; */
        TEST_VERDICT("Improper number of removed elements");
    }
    /*@ assert objective_12:
          vector.data.len / vector.element_size == remove_idx; */
    if (destroy_cnt != n - remove_idx)
    {
        /*@ assert defect: destroy_cnt != (unsigned int)(n - remove_idx); */
        TEST_VERDICT("Destructor called %u times instead of %u",
                     destroy_cnt, n - remove_idx);
    }
    /*@ assert objective_13: destroy_cnt == (unsigned int)(n - remove_idx); */

    te_vec_free(&vector);
    //@ ghost te_fc_checked++;
}

/*@ requires 1 <= max_elements < INT_MAX;
    assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_transfer(unsigned int max_elements)
{
    static const int value1 = 1;
    unsigned int n = rand_range(1, max_elements);
    unsigned int to_transfer = rand_range(0, n - 1);
    int dest = 0;
    int got;
    te_vec vector = TE_VEC_INIT_DESTROY(int, count_destroy);

    CHECK_RC(te_vec_append_array(&vector, NULL, n));
    te_vec_replace(&vector, to_transfer, &value1);
    check_size(&vector, n);

    destroy_cnt = 0;
    te_vec_transfer(&vector, to_transfer, &dest);
    if (dest != value1)
    {
        /*@ assert defect: dest != value1; */
        TEST_VERDICT("Unexpected value transferred: %d instead of %d",
                     dest, value1);
    }
    /*@ assert objective_14: dest == value1; */
    if (destroy_cnt != 0)
    {
        /*@ assert defect: destroy_cnt != 0; */
        TEST_VERDICT("A destructor called unexpectedly");
    }
    /*@ assert objective_15: destroy_cnt == 0; */
    got = TE_VEC_GET(int, &vector, to_transfer);
    if (got != 0)
    {
        /*@ assert defect: got != 0; */
        TEST_VERDICT("Transferred element not zeroed");
    }
    /*@ assert objective_16: got == 0; */

    te_vec_transfer(&vector, to_transfer, NULL);
    if (destroy_cnt != 1)
    {
        /*@ assert defect: destroy_cnt != 1; */
        TEST_VERDICT("A destructor called %u times instead of 1", destroy_cnt);
    }
    /*@ assert objective_17: destroy_cnt == 1; */

    te_vec_free(&vector);
    //@ ghost te_fc_checked++;
}

/*@ requires 1 <= max_elements < INT_MAX;
    assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_transfer_append(unsigned int max_elements)
{
    static const int value1 = 1;
    unsigned int n = rand_range(1, max_elements);
    unsigned int to_transfer = rand_range(0, n - 1);
    te_vec vector = TE_VEC_INIT_DESTROY(int, count_destroy);
    te_vec dest_vec = TE_VEC_INIT(int);
    int got;

    CHECK_RC(te_vec_append_array(&vector, NULL, n));
    te_vec_replace(&vector, to_transfer, &value1);
    check_size(&vector, n);

    destroy_cnt = 0;

    te_vec_transfer_append(&vector, to_transfer, SIZE_MAX, &dest_vec);
    check_zeroes(&vector, 0, n);

    if (destroy_cnt != 0)
    {
        /*@ assert defect: destroy_cnt != 0; */
        TEST_VERDICT("A destructor called unexpectedly");
    }
    /*@ assert objective_18: destroy_cnt == 0; */
    if (te_vec_size(&dest_vec) != n - to_transfer)
    {
        /*@ assert defect:
              dest_vec.data.len / dest_vec.element_size != n - to_transfer; */
        TEST_VERDICT("Destination vector should have %u elemenents, "
                     " but has %zu", n - to_transfer, te_vec_size(&dest_vec));
    }
    /*@ assert objective_19:
          dest_vec.data.len / dest_vec.element_size == n - to_transfer; */

    got = TE_VEC_GET(int, &dest_vec, 0);
    if (got != value1)
    {
        /*@ assert defect: got != value1; */
        TEST_VERDICT("First element of destination vector is %d", got);
    }
    /*@ assert objective_20: got == value1; */
    check_zeroes(&dest_vec, 1, n - to_transfer - 1);

    te_vec_transfer_append(&vector, to_transfer, SIZE_MAX, NULL);
    if (destroy_cnt != n - to_transfer)
    {
        /*@ assert defect: destroy_cnt != (unsigned int)(n - to_transfer); */
        TEST_VERDICT("A destructor called %u times instead of %u", destroy_cnt,
                     n - to_transfer);
    }
    /*@ assert objective_21: destroy_cnt == (unsigned int)(n - to_transfer); */

    te_vec_free(&vector);
    te_vec_free(&dest_vec);
    //@ ghost te_fc_checked++;
}

/*@ requires 1 <= max_elements < INT_MAX;
    assigns destroy_cnt, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_vector_heap_buf(unsigned int max_elements)
{
    unsigned int n = rand_range(1, max_elements);
    te_vec vec = TE_VEC_INIT_AUTOPTR(void *);
    unsigned int i;

    /*@ loop invariant 0 <= i <= n;
        loop invariant vec.data.len == i * sizeof(void *);
        loop assigns i, vec.data.ptr, vec.data.size, vec.data.len,
            destroy_cnt, te_fc_jump;
        loop variant n - i; */
    for (i = 0; i < n; i++)
    {
        void *mem = TE_ALLOC(1);
        void *mem1 = TE_ALLOC(1);
        void *mem2 = TE_ALLOC(1);
        void *mem3 = NULL;

        CHECK_RC(TE_VEC_APPEND(&vec, mem));
        te_vec_replace(&vec, i, &mem1);
        check_size(&vec, i + 1);
        te_vec_transfer(&vec, i, &mem3);
        if (mem3 != mem1)
        {
            /*@ assert defect: mem3 != mem1; */
            TEST_VERDICT("Unexpected contents after transfer");
        }
        /*@ assert objective_22: mem3 == mem1; */
        te_vec_replace(&vec, i, &mem2);
        check_size(&vec, i + 1);
        free(mem1);
    }

    te_vec_free(&vec);
    //@ ghost te_fc_checked++;
}

int
main(int argc, char **argv)
{
    unsigned int i;
    unsigned int n_iterations;
    unsigned int max_elements;

    TEST_START;

    TEST_GET_UINT_PARAM(n_iterations);
    TEST_GET_UINT_PARAM(max_elements);

    /*@ admit params: 1 <= n_iterations < INT_MAX &&
          1 <= max_elements < INT_MAX; */

    TEST_STEP("Checking element replacement with extension");
    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, destroy_cnt, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
        check_replace_extend(max_elements);
    /*@ assert objective_1: te_fc_checked == n_iterations; */

    TEST_STEP("Checking element replacement");
    check_append_replace();

    TEST_STEP("Checking element removal");
    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, destroy_cnt, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
        check_remove(max_elements);
    /*@ assert objective_2: te_fc_checked == n_iterations; */

    TEST_STEP("Checking tail removal");
    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, destroy_cnt, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
        check_remove_tail(max_elements);
    /*@ assert objective_3: te_fc_checked == n_iterations; */

    TEST_STEP("Checking element transferral");
    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, destroy_cnt, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
        check_transfer(max_elements);
    /*@ assert objective_4: te_fc_checked == n_iterations; */

    TEST_STEP("Checking element bulk transferral");
    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, destroy_cnt, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
        check_transfer_append(max_elements);
    /*@ assert objective_5: te_fc_checked == n_iterations; */

    TEST_STEP("Checking vector destructors with real heap buffers");
    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, destroy_cnt, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
        check_vector_heap_buf(max_elements);

    /*@ assert objective: te_fc_checked == n_iterations; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

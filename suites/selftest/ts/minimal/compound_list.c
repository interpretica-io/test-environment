/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2026 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief List of the named fields of compound arguments.
 *
 * Check that Tester passes a @c COMP.arg=fields entry for every
 * compound argument with named fields and for no other argument.
 * The prefix is spelled out rather than taken from te_param.h, so
 * that the test pins the format scripts rely on.
 */

/** @page minimal_compound_list Compound argument list
 *
 * @objective Test that Tester names the compound arguments and their
 *            fields.
 *
 * @par Test sequence:
 *
 */

/** Logging subsystem entity name */
/* frama-c: -t */

#define TE_TEST_NAME    "minimal/compound_list"

#include "te_config.h"
#include "tapi_test.h"

/**
 * Count the entries of @p argv that start with @p prefix.
 *
 * @param argc      Number of entries in @p argv.
 * @param argv      Command line arguments.
 * @param prefix    Prefix to look for.
 * @param last      Location for the index of the last matching entry
 *                  (may be @c NULL).
 *
 * @return Number of matching entries.
 */
/*@ requires argc >= 0 && \valid_read(argv + (0 .. argc - 1));
    requires \forall integer k; 0 <= k < argc ==> te_fc_str(argv[k]);
    requires valid_read_string(prefix);
    requires last == \null || \valid(last);
    requires \separated(last, argv + (0 .. argc - 1));
    assigns *last;
    ensures \result <= argc;
    ensures \result > 0 && last != \null ==> 0 <= *last < argc; */
static unsigned int
count_prefixed(int argc, char **argv, const char *prefix, int *last)
{
    unsigned int count = 0;
    int i;

    /*@ loop invariant 0 <= i <= argc && count <= i;
        loop invariant count > 0 && last != \null ==>
          0 <= *last < argc;
        loop assigns i, count, *last;
        loop variant argc - i; */
    for (i = 0; i < argc; i++)
    {
        if (strncmp(argv[i], prefix, strlen(prefix)) == 0)
        {
            count++;
            if (last != NULL)
                *last = i;
        }
    }

    return count;
}

/**
 * Find the first entry of @p argv that starts with @p prefix.
 *
 * @param argc      Number of entries in @p argv.
 * @param argv      Command line arguments.
 * @param prefix    Prefix to look for.
 *
 * @return Index of the entry or @c -1 if there is none.
 */
/*@ requires argc >= 0 && \valid_read(argv + (0 .. argc - 1));
    requires \forall integer k; 0 <= k < argc ==> te_fc_str(argv[k]);
    requires valid_read_string(prefix);
    assigns \nothing;
    ensures -1 <= \result < argc; */
static int
find_prefixed(int argc, char **argv, const char *prefix)
{
    int i;

    /*@ loop invariant 0 <= i <= argc;
        loop assigns i;
        loop variant argc - i; */
    for (i = 0; i < argc; i++)
    {
        if (strncmp(argv[i], prefix, strlen(prefix)) == 0)
            return i;
    }

    return -1;
}

/*@ requires argc >= 0 && \valid_read(argv + (0 .. argc - 1));
    requires \forall integer k; 0 <= k < argc ==> te_fc_str(argv[k]); */
int
main(int argc, char **argv)
{
    const char *link_mtu;
    const char *expect_mtu;
    const char *link_entry;
    int link_idx = 0;
    const char *expect_entry = "COMP.link=mtu,speed";
    const char *const list_prefix = "COMP.link=";
    const char *const seed_prefix = "te_rand_seed=";
    const char *const field_prefix = "link_";
    const char *const sizes_prefix = "COMP.sizes=";
    const char *const plain_prefix = "COMP.plain=";
    unsigned int count;
    int seed_idx;
    int comp_idx;
    int field_idx;

    TEST_START;
    /*@ assert set_start: \forall integer k; 0 <= k < argc ==>
          argv[k] != \null; */
    /*@ assert readable_start: \forall integer k; 0 <= k < argc ==>
          \valid_read(argv[k]); */
    //@ ghost te_fc_literal(list_prefix, 10);
    //@ ghost te_fc_literal(seed_prefix, 13);
    //@ ghost te_fc_literal(field_prefix, 5);
    //@ ghost te_fc_literal(sizes_prefix, 11);
    //@ ghost te_fc_literal(plain_prefix, 11);
    //@ ghost te_fc_literal(expect_entry, 19);

    TEST_STEP("Getting parameters");

    TEST_GET_STRING_PARAM(link_mtu);
    TEST_GET_STRING_PARAM(expect_mtu);

    TEST_STEP("Checking that the compound argument link is listed");

    /*@ assert set_params: \forall integer k; 0 <= k < argc ==>
          argv[k] != \null; */
    /*@ assert readable_params: \forall integer k; 0 <= k < argc ==>
          \valid_read(argv[k]); */
    count = count_prefixed(argc, argv, list_prefix, &link_idx);
    if (count != 1)
    {
        /*@ assert defect: count != 1; */
        TEST_FAIL("COMP.link= is passed %u times, expected once", count);
    }

    link_entry = argv[link_idx];
    if (strcmp(link_entry, expect_entry) != 0)
    {
        /*@ assert defect: !te_fc_same_str(link_entry, expect_entry); */
        TEST_FAIL("'%s' is passed, expected '%s'",
                  link_entry, expect_entry);
    }

    TEST_STEP("Checking that the list follows te_rand_seed and precedes the fields");

    seed_idx = find_prefixed(argc, argv, seed_prefix);
    comp_idx = find_prefixed(argc, argv, list_prefix);
    field_idx = find_prefixed(argc, argv, field_prefix);
    if (seed_idx < 0 || field_idx < 0)
    {
        /*@ assert defect: seed_idx < 0 || field_idx < 0; */
        TEST_FAIL("te_rand_seed= is argv[%d] and the first link_ entry is argv[%d], expected both",
                  seed_idx, field_idx);
    }

    if (comp_idx <= seed_idx || comp_idx >= field_idx)
    {
        /*@ assert defect: !(seed_idx < comp_idx < field_idx); */
        TEST_FAIL("COMP.link= is argv[%d], expected between te_rand_seed= (argv[%d]) and the first link_ entry (argv[%d])",
                  comp_idx, seed_idx, field_idx);
    }

    TEST_STEP("Checking that an array and a plain argument are not listed");

    count = count_prefixed(argc, argv, sizes_prefix, NULL);
    if (count != 0)
    {
        /*@ assert defect: count != 0; */
        TEST_FAIL("COMP.sizes= is passed %u times, expected none", count);
    }
    //@ ghost unsigned int arrays = count;

    count = count_prefixed(argc, argv, plain_prefix, NULL);
    if (count != 0)
    {
        /*@ assert defect: count != 0; */
        TEST_FAIL("COMP.plain= is passed %u times, expected none", count);
    }

    TEST_STEP("Checking that the overriding value is flattened");

    if (strcmp(link_mtu, expect_mtu) != 0)
    {
        /*@ assert defect: !te_fc_same_str(link_mtu, expect_mtu); */
        TEST_FAIL("link_mtu is '%s', expected '%s'", link_mtu, expect_mtu);
    }

    /*@ assert objective: te_fc_same_str(link_entry, expect_entry) &&
          0 <= seed_idx < comp_idx < field_idx && arrays == 0 && count == 0 &&
          te_fc_same_str(link_mtu, expect_mtu); */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

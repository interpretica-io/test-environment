/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs. All rights reserved. */
/** @file
 * @brief Test for version comparison function.
 *
 * Testing version comparison function.
 */

/** @page tools_str_compare_versions te_str_compare_versions test
 *
 * @objective Testing version comparison function.
 *
 * Test the correctness of te_str_compare_versions function.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/str_compare_versions"

#include "te_config.h"
#include "tapi_test.h"
#include "te_str.h"

/*@ assigns \nothing;
    ensures valid_read_string(\result); */
static const char*
versions_comparison_res_to_str(int relation)
{
    return relation > 0 ? ">" : relation < 0 ? "<" : "=";
}

/* What the last comparison gave, for proofs only */
//@ ghost const char *te_fc_relation;
/* How many comparisons were as expected, for proofs only */
//@ ghost int te_fc_compared;

/**
 * Does comparison and check the result with expectation.
 *
 * @param v1     First version.
 * @param expect String representation of expected relationship.
 * @param v2     Second version.
 *
 */
/*@ requires valid_read_string(v1) && valid_read_string(v2);
    requires valid_read_string(expect);
    requires te_fc_compared < INT_MAX;
    assigns te_fc_relation, te_fc_compared;
    ensures as_expected: te_fc_same_str(expect, te_fc_relation);
    ensures counted: te_fc_compared == \old(te_fc_compared) + 1; */
static void
check_str_versions_comparison(const char* v1, const char* expect,
                              const char* v2)
{
    int actual;
    const char *relation;

    CHECK_RC(te_str_compare_versions(v1, v2, &actual));

    relation = versions_comparison_res_to_str(actual);
    //@ ghost te_fc_relation = relation;

    if (strcmp(expect, relation) != 0)
    {
        /*@ assert defect: !te_fc_same_str(expect, relation); */
        TEST_VERDICT("Got wrong relationship between the versions: "
                     "expected '%s' %s '%s' but got '%s' %s '%s'",
                     v1, expect, v2,
                     v1, relation, v2);
    }
    //@ ghost te_fc_compared++;
}

int
main(int argc, char **argv)
{
    TEST_START;
    //@ ghost te_fc_compared = 0;

    TEST_STEP("Check that version 1 is earlier than version 2");
    check_str_versions_comparison("", "<", "1");
    check_str_versions_comparison("1", "<", "2");
    check_str_versions_comparison("1.0", "<", "2");
    check_str_versions_comparison("2.1", "<", "2.2");
    check_str_versions_comparison("1.1", "<", "1.1.1");
    check_str_versions_comparison("1.2", "<", "1.11");
    check_str_versions_comparison("1.00", "<", "1.01");
    check_str_versions_comparison("1.1.0", "<", "1.1.1");
    check_str_versions_comparison("1.0.1", "<", "1.0.02");
    check_str_versions_comparison("1.10.0", "<", "1.10.1");
    check_str_versions_comparison("10.10.20", "<", "10.10.101");
    check_str_versions_comparison("10.10.100", "<", "10.10.101");

    TEST_STEP("Check that version 1 is later than version 2");
    check_str_versions_comparison("1", ">", "");
    check_str_versions_comparison("2", ">", "1");
    check_str_versions_comparison("2", ">", "1.0");
    check_str_versions_comparison("1.2", ">", "1.1");
    check_str_versions_comparison("1.1.1", ">", "1.1");
    check_str_versions_comparison("1.11", ">", "1.2");
    check_str_versions_comparison("1.01", ">", "1.00");
    check_str_versions_comparison("1.1.1", ">", "1.1.0");
    check_str_versions_comparison("1.0.02", ">", "1.0.1");
    check_str_versions_comparison("1.10.1", ">", "1.10.0");
    check_str_versions_comparison("10.10.101", ">", "10.10.20");
    check_str_versions_comparison("10.10.101", ">", "10.10.100");

    TEST_STEP("Check that version 1 is the same as version 2");
    check_str_versions_comparison("", "=", "");
    check_str_versions_comparison("1", "=", "1");
    check_str_versions_comparison("0.1", "=", "0.1");
    check_str_versions_comparison("0.0.1", "=", "0.0.1");
    check_str_versions_comparison("0.0.0", "=", "0.0.0");
    check_str_versions_comparison("00.00.00", "=", "00.00.00");

    /* Every comparison counted is as expected, see the contract */
    /*@ assert objective: te_fc_compared == 30; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for a te_file_extract_glob() function
 *
 * Testing te_file_extract_glob() correctness
 */

/** @page tools_extract_glob te_file_extract_glob test
 *
 * @objective Testing te_file_extract_glob() correctness.
 *
 * Test that te_file_extract_glob() correctly extracts parts of filenames.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/extract_glob"

#include "te_config.h"

#include <unistd.h>
#include <fnmatch.h>

#include "tapi_test.h"
#include "te_str.h"
#include "te_file.h"

/* What was extracted last, for proofs only */
//@ ghost const char *te_fc_extracted;

/*@ requires valid_read_string(filename) && valid_read_string(pattern);
    requires expect == \null || valid_read_string(expect);
    assigns te_fc_extracted;
    ensures as_expected: expect == \null ?
      te_fc_extracted == \null :
      te_fc_extracted != \null && te_fc_same_str(expect, te_fc_extracted); */
static void
do_extract(bool is_basename, const char *filename, const char *pattern,
           const char *expect)
{
    char *result = te_file_extract_glob(filename, pattern, is_basename);
    //@ ghost te_fc_extracted = result;

    if (result == NULL)
    {
        if (expect != NULL)
        {
            /*@ assert defect: result == \null && expect != \null; */
            TEST_VERDICT("Nothing is extracted, expected '%s'", expect);
        }
    }
    else
    {
        if (expect == NULL)
        {
            /*@ assert defect: result != \null && expect == \null; */
            TEST_VERDICT("Nothing is expected, extracted '%s'", result);
        }
        if (strcmp(expect, result) != 0)
        {
            /*@ assert defect: !te_fc_same_str(expect, result); */
            TEST_VERDICT("Expected '%s', extracted '%s'", expect, result);
        }

        free(result);
    }
}


int
main(int argc, char **argv)
{
    const char *filename;
    const char *pattern;
    const char *expect_full;
    const char *expect_base;


    TEST_START;

    TEST_GET_STRING_PARAM(filename);
    TEST_GET_STRING_PARAM(pattern);
    TEST_GET_STRING_PARAM(expect_full);
    TEST_GET_STRING_PARAM(expect_base);

    if (strcmp(expect_full, "NULL") == 0)
        expect_full = NULL;
    if (strcmp(expect_base, "NULL") == 0)
        expect_base = NULL;

    TEST_STEP("Checking full pathname");
    do_extract(false, filename, pattern, expect_full);
    //@ ghost const char *full = te_fc_extracted;

    TEST_STEP("Checking basename");
    do_extract(true, filename, pattern, expect_base);

    /*@ assert objective: (expect_full == \null ? full == \null :
            full != \null && te_fc_same_str(expect_full, full)) &&
          (expect_base == \null ? te_fc_extracted == \null :
            te_fc_extracted != \null &&
            te_fc_same_str(expect_base, te_fc_extracted)); */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

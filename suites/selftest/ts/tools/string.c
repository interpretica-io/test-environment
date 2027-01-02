/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_string.h functions
 *
 * Testing string manipulating routines.
 */

/** @page tools_string te_string.h test
 *
 * @objective Testing string manipulating routines.
 *
 * Test the correctness of string-handling functions.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
/* frama-c: -t */

#define TE_TEST_NAME    "tools/string"

#include "te_config.h"

#include "tapi_test.h"
#include "te_string.h"
#include "te_str.h"

/* How many checks have been made, for proofs only */
//@ ghost int te_fc_checked;

/*@ requires before == \null || te_fc_str(before);
    requires after == \null || te_fc_str(after);
    requires te_fc_str(text) && te_fc_str(expected) && padlen > 0;
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_padding(const char *before, const char *text, const char *after,
              size_t padlen, char padchar,
              const char *expected, size_t explen)
{
    te_string dest = TE_STRING_INIT;

    if (before != NULL)
        te_string_append(&dest, "%s", before);
    te_string_add_centered(&dest, text, padlen, padchar);
    if (after != NULL)
        te_string_append(&dest, "%s", after);

    if (strcmp(dest.ptr, expected) != 0)
    {
        /*@ assert defect: !te_fc_same_str(dest.ptr, expected); */
        TEST_VERDICT("String improperly centered: '%s'", dest.ptr);
    }
    if (dest.len != explen)
    {
        /*@ assert defect: dest.len != explen; */
        TEST_VERDICT("Unexpected length of a string: %zd", dest.len);
    }
    /*@ assert objective_padding: te_fc_same_str(dest.ptr, expected) &&
          dest.len == explen; */
    //@ ghost te_fc_checked++;

    te_string_free(&dest);
}

/*@ requires te_fc_checked == 0;
    assigns te_fc_checked, te_fc_jump;
    ensures all_rows: te_fc_checked == 18; */
static void
check_string_equality(void)
{
    static const struct {
        const char *str1;
        const char *str2;
        bool expected;
    } tests[] = {
        {"", "", true},
        {"", "abc", false},
        {"abc", "abc", true},
        {"abc", "def", false},
        {"abc", "ab", false},
        {" abc", "abc", true},
        {"abc", " abc", true},
        {"  abc", "\n\t\nabc", true},
        {"abc ", "abc", true},
        {"abc", "abc ", true},
        {"abc   ", "abc\n\t\t", true},
        {"abc def", "abc\n\ndef", true},
        {"abc def", "abcdef", false},
        {"abcdef", "abc def", false},
        {"abc def", "abc\n\nghi", false},
        {"abc", "abcdef", false},
        {"abc ", "abc def", false},
        {"abdef", "abc", false}
    };
    unsigned int i;

    /*@ loop invariant 0 <= i <= sizeof(tests) / sizeof(tests[0]);
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, te_fc_jump;
        loop variant sizeof(tests) / sizeof(tests[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(tests); i++)
    {
        /*@ assert rows: i == 0 || i == 1 || i == 2 || i == 3 ||
              i == 4 || i == 5 || i == 6 || i == 7 ||
              i == 8 || i == 9 || i == 10 || i == 11 ||
              i == 12 || i == 13 || i == 14 || i == 15 ||
              i == 16 || i == 17; */
        bool result = te_str_is_equal_nospace(tests[i].str1, tests[i].str2);

        if (result != tests[i].expected)
        {
            ERROR("Strings '%s' and '%s' are%s equal", tests[i].str1,
                  tests[i].str2, result ? "" : " not");
            /*@ assert defect: result != tests[i].expected; */
            TEST_VERDICT("Strings are%s equal", result ? "" : " not");
        }
        /*@ assert objective_equal: result == tests[i].expected; */
        //@ ghost te_fc_checked++;
    }
}

/*@ requires te_fc_checked == 0;
    assigns te_fc_checked, te_fc_jump;
    ensures all_rows: te_fc_checked == 10; */
static void
check_common_prefix(void)
{
    static const struct {
        const char *str1;
        const char *str2;
        size_t exp_prefix;
    } tests[] = {
        {NULL, NULL, 0},
        {NULL, "a", 0},
        {"a", NULL, 0},
        {"", "", 0},
        {"", "abc", 0},
        {"abc", "", 0},
        {"abc", "abc", 3},
        {"a", "abc", 1},
        {"abc", "def", 0},
        {"abcd", "abce", 3}
    };
    unsigned int i;

    /*@ loop invariant 0 <= i <= sizeof(tests) / sizeof(tests[0]);
        loop invariant te_fc_checked == i;
        loop assigns i, te_fc_checked, te_fc_jump;
        loop variant sizeof(tests) / sizeof(tests[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(tests); i++)
    {
        /*@ assert rows: i == 0 || i == 1 || i == 2 || i == 3 || i == 4 ||
              i == 5 || i == 6 || i == 7 || i == 8 || i == 9; */
        size_t prefix = te_str_common_prefix(tests[i].str1, tests[i].str2);

        if (prefix != tests[i].exp_prefix)
        {
            ERROR("Common prefix length for '%s' and '%s' should be %zu, "
                  "but got %zu", te_str_empty_if_null(tests[i].str1),
                  te_str_empty_if_null(tests[i].str2), tests[i].exp_prefix,
                  prefix);
            /*@ assert defect: prefix != tests[i].exp_prefix; */
            TEST_VERDICT("Common prefix improperly calculated");
        }
        /*@ assert objective_prefix: prefix == tests[i].exp_prefix; */
        //@ ghost te_fc_checked++;
    }
}

int
main(int argc, char **argv)
{
    static const uint8_t raw[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
                                  13, 14, 15, 16};
    /* yes, '00' is the expected representation of 0 */
    const char *exp_raw = "[ 00 0x1 0x2 0x3 0x4 0x5 0x6 0x7 0x8 "
                          "0x9 0xa 0xb 0xc 0xd 0xe 0xf 0x10 ]";
    char *buf;

    /* What has been checked, for proofs only */
    //@ ghost bool te_fc_equal = false;
    //@ ghost int te_fc_paddings = 0;

    TEST_START;
    //@ ghost te_fc_checked = 0;

    TEST_STEP("Test string centering");
    check_padding(NULL, "Label", NULL, 10, '-', "---Label--", 10);

    TEST_STEP("Test string centering with truncation");
    check_padding(NULL, "Really long label", NULL, 10, '+', "Really lon", 10);

    TEST_STEP("Test string centering + appending");
    check_padding("[", "Label", "]", 11, '*', "[***Label***]", 13);

    //@ ghost te_fc_paddings = te_fc_checked;

    TEST_STEP("Checking raw2string");
    CHECK_NOT_NULL(buf = raw2string(raw, sizeof(raw)));
    if (strcmp(buf, exp_raw) != 0)
    {
        /*@ assert defect: !te_fc_same_str(buf, exp_raw); */
        TEST_VERDICT("Byte array improperly formatted: %s", buf);
    }
    /*@ assert objective_raw: te_fc_same_str(buf, exp_raw); */

    free(buf);

    TEST_STEP("Checking string equality w/o spaces");
    //@ ghost te_fc_checked = 0;
    check_string_equality();
    //@ ghost te_fc_equal = te_fc_checked == 18;

    TEST_STEP("Checking common prefix");
    //@ ghost te_fc_checked = 0;
    check_common_prefix();

    /*@ assert objective: te_fc_paddings == 3 && te_fc_equal &&
          te_fc_checked == 10; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_intset.h functions
 *
 * Testing integral set functions
 */

/** @page tools_intset te_intset.h test
 *
 * @objective Testing integral set functions
 *
 * Check that intset parsing/unparsing works as expected.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/intset"

#include "te_config.h"

#include "tapi_test.h"
#include "te_intset.h"

/* How many checks were passed, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ requires te_fc_str(str);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_parse_unparse(const char *str, uint64_t expect)
{
    uint64_t result;
    char *backstr;

    CHECK_RC(te_bits_parse(str, &result));
    if (expect != result)
    {
        /*@ assert defect: expect != result; */
        TEST_VERDICT("Expected bits are %" PRIx64 ", but got %" PRIx64,
                     expect, result);
    }
    CHECK_NOT_NULL(backstr = te_bits2string(result));
    if (strcmp(backstr, str) != 0)
    {
        /*@ assert defect: !te_fc_same_str(backstr, str); */
        TEST_VERDICT("Unparsed string '%s' is different from the original '%s'",
                     backstr, str);
    }
    /*@ assert objective_parse: result == expect &&
          te_fc_same_str(backstr, str); */
    //@ ghost te_fc_checked++;
    free(backstr);
}

/*@ assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_subset(uint64_t sub, uint64_t super)
{
    bool result = te_intset_generic_is_subset(&te_bits_intset, 0,
                                              sizeof(uint64_t) * CHAR_BIT - 1,
                                              &sub, &super);
    bool expected = (sub & ~super) == 0;

    if (result != expected)
    {
        /*@ assert defect: result != expected; */
        TEST_VERDICT("%" PRIx64 " is expected to be%s a subset of "
                     "%" PRIx64 ", but it is%s", sub,
                     expected ? "" : " not",
                     super,
                     result ? "" : " not");
    }
    /*@ assert objective_subset: result == expected; */
    //@ ghost te_fc_checked++;
}

/** A range of characters */
typedef struct char_range {
    uint8_t start;
    uint8_t end;
} char_range;

#define RANGES(...) \
    TE_ARRAY_LEN(((const char_range[]){__VA_ARGS__})), \
    (const char_range[]){__VA_ARGS__}

/*
 * Every character between the lowest one and the highest one is in one of
 * ranges, for proofs only
 */
#define te_fc_ranges(n_, r_) \
    (1 <= (n_) <= 3 && \valid_read((r_) + (0 .. (n_) - 1)) && \
     (\forall integer k_; 0 <= k_ < (n_) ==> (r_)[k_].start <= (r_)[k_].end))
#define te_fc_any_range(n_, r_, cond0_, cond1_, cond2_) \
    ((cond0_) || ((n_) > 1 && (cond1_)) || ((n_) > 2 && (cond2_)))
#define te_fc_in_ranges(n_, r_, c_) \
    te_fc_any_range(n_, r_, (r_)[0].start <= c_ <= (r_)[0].end, \
                    (r_)[1].start <= c_ <= (r_)[1].end, \
                    (r_)[2].start <= c_ <= (r_)[2].end)
#define te_fc_no_holes(n_, r_) \
    (\forall integer c_; 0 <= c_ <= UINT8_MAX && \
     te_fc_any_range(n_, r_, (r_)[0].start <= c_, (r_)[1].start <= c_, \
                     (r_)[2].start <= c_) && \
     te_fc_any_range(n_, r_, c_ <= (r_)[0].end, c_ <= (r_)[1].end, \
                     c_ <= (r_)[2].end) ==> \
     te_fc_in_ranges(n_, r_, c_))

/*@ requires te_fc_ranges(n_ranges, ranges);
    requires no_holes: te_fc_no_holes(n_ranges, ranges);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_charset_add(unsigned int n_ranges, const char_range *ranges)
{
    unsigned int minval = UINT_MAX;
    unsigned int maxval = 0;
    unsigned int i;
    te_charset cset;

    te_charset_clear(&cset);
    /*@ loop invariant 0 <= i <= n_ranges;
        loop invariant te_fc_ranges(n_ranges, ranges);
        loop invariant \forall integer k_; 0 <= k_ < n_ranges ==>
          ranges[k_].start == \at(ranges[k_].start, Pre) &&
          ranges[k_].end == \at(ranges[k_].end, Pre);
        loop invariant i == 0 ==> minval == UINT_MAX && maxval == 0;
        loop invariant i > 0 ==> minval <= maxval <= UINT8_MAX;
        loop invariant \forall integer k_; 0 <= k_ < i ==>
          minval <= ranges[k_].start && ranges[k_].end <= maxval;
        loop invariant i > 0 ==> minval == ranges[0].start ||
          (i > 1 && minval == ranges[1].start) ||
          (i > 2 && minval == ranges[2].start);
        loop invariant i > 0 ==> maxval == ranges[0].end ||
          (i > 1 && maxval == ranges[1].end) ||
          (i > 2 && maxval == ranges[2].end);
        loop assigns i, minval, maxval, cset;
        loop variant n_ranges - i; */
    for (i = 0; i < n_ranges; i++)
    {
        unsigned int start = ranges[i].start;
        unsigned int end = ranges[i].end;

        /*
         * We assume that there would be no holes between
         * minval and maxval at the end, otherwise there is
         * no simple way to check that the cardinality of
         * the resulting set is correct. Other than that,
         * individual ranges may overlap arbitrary or not
         * overlap at all.
         */
        if (start < minval)
            minval = start;
        if (end > maxval)
            maxval = end;

        /*@ assert extended: minval <= start <= end <= maxval &&
              start == ranges[i].start && end == ranges[i].end; */
        te_charset_add_range(&cset, start, end);
    }

    /*@ assert whole: \forall integer c_; minval <= c_ <= maxval ==>
          te_fc_in_ranges(n_ranges, ranges, c_); */
    if (cset.n_items != maxval - minval + 1)
    {
        /*@ assert defect: cset.n_items != maxval - minval + 1; */
        TEST_VERDICT("Expected %u items in charset, got %u",
                     maxval - minval + 1, cset.n_items);
    }
    /*@ assert objective_add: cset.n_items == maxval - minval + 1; */
    //@ ghost te_fc_checked++;
}

/*@ requires te_fc_ranges(n_ranges, ranges);
    requires no_holes: te_fc_no_holes(n_ranges, ranges);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_charset_exclude(unsigned int n_ranges, const char_range *ranges)
{
    unsigned int minval = UINT_MAX;
    unsigned int maxval = 0;
    unsigned int i;
    te_charset cset;

    te_charset_clear(&cset);
    te_charset_add_range(&cset, 0, UINT8_MAX);

    /*@ loop invariant 0 <= i <= n_ranges;
        loop invariant te_fc_ranges(n_ranges, ranges);
        loop invariant \forall integer k_; 0 <= k_ < n_ranges ==>
          ranges[k_].start == \at(ranges[k_].start, Pre) &&
          ranges[k_].end == \at(ranges[k_].end, Pre);
        loop invariant i == 0 ==> minval == UINT_MAX && maxval == 0;
        loop invariant i > 0 ==> minval <= maxval <= UINT8_MAX;
        loop invariant \forall integer k_; 0 <= k_ < i ==>
          minval <= ranges[k_].start && ranges[k_].end <= maxval;
        loop invariant i > 0 ==> minval == ranges[0].start ||
          (i > 1 && minval == ranges[1].start) ||
          (i > 2 && minval == ranges[2].start);
        loop invariant i > 0 ==> maxval == ranges[0].end ||
          (i > 1 && maxval == ranges[1].end) ||
          (i > 2 && maxval == ranges[2].end);
        loop assigns i, minval, maxval, cset;
        loop variant n_ranges - i; */
    for (i = 0; i < n_ranges; i++)
    {
        unsigned int start = ranges[i].start;
        unsigned int end = ranges[i].end;

        if (start < minval)
            minval = start;
        if (end > maxval)
            maxval = end;

        /*@ assert extended: minval <= start <= end <= maxval &&
              start == ranges[i].start && end == ranges[i].end; */
        te_charset_remove_range(&cset, start, end);
    }

    /*@ assert whole: \forall integer c_; minval <= c_ <= maxval ==>
          te_fc_in_ranges(n_ranges, ranges, c_); */
    if (cset.n_items != UINT8_MAX + 1 - (maxval - minval + 1))
    {
        /*@ assert defect: cset.n_items != UINT8_MAX - maxval + minval; */
        TEST_VERDICT("Expected %u items in charset, got %u",
                     UINT8_MAX + 1 - (maxval - minval + 1),
                     cset.n_items);
    }
    /*@ assert objective_exclude:
          cset.n_items == UINT8_MAX - maxval + minval; */
    //@ ghost te_fc_checked++;
}

/*@ requires te_fc_str(add);
    requires expected_len <= UINT8_MAX;
    requires \valid_read(expected + (0 .. expected_len));
    assigns te_fc_checked, te_fc_jump, te_fc_bytes_in_set;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_charset_add_string(const char *add, const char *expected,
                         size_t expected_len)
{
    te_charset cset;
    uint8_t unfolded[UINT8_MAX + 2] = {};

    te_charset_clear(&cset);
    te_charset_add_from_string(&cset, add);

    if (cset.n_items != expected_len)
    {
        /*@ assert defect: cset.n_items != expected_len; */
        TEST_VERDICT("Expected %zu items in charset, got %u",
                     expected_len, cset.n_items);
    }

    te_charset_get_bytes(&cset, unfolded);

    /*
     * `unfolded` will always be zero terminated due to an extra byte
     * at the end
     */
    if (memcmp(unfolded, expected, expected_len + 1) != 0)
    {
        ERROR("Expected '%s', got '%s'", expected, (const char *)unfolded);
        /*@ assert defect: !te_fc_same_bytes(&unfolded[0], expected_len + 1, 1,
                                            (uint8_t *)expected); */
        TEST_VERDICT("Unexpected sequence of characters");
    }

    if (!te_charset_check_bytes(&cset, cset.n_items, unfolded))
    {
        /*@ assert defect: !te_fc_bytes_in_set; */
        TEST_VERDICT("Charset bytes are not in charset");
    }
    /*@ assert objective_string: cset.n_items == expected_len &&
          te_fc_same_bytes(&unfolded[0], expected_len + 1, 1,
                           (uint8_t *)expected) &&
          te_fc_bytes_in_set; */
    //@ ghost te_fc_checked++;
}

int
main(int argc, char **argv)
{
    uint64_t pristine;

    TEST_START;

    //@ ghost te_fc_checked = 0;
    TEST_STEP("Parsing/unparsing empty set");
    pristine = 0;
    check_parse_unparse("", pristine);

    TEST_STEP("Parsing/unparsing singleton");
    pristine = 1ull << 1;
    check_parse_unparse("1", pristine);

    TEST_STEP("Parsing/unparsing list");
    pristine = 1ull << 1;
    pristine |= 1ull << 10;
    check_parse_unparse("1,10", pristine);

    TEST_STEP("Parsing/unparsing single range");
    pristine = 1ull << 1;
    pristine |= 1ull << 2;
    check_parse_unparse("1-2", pristine);

    TEST_STEP("Parsing/unparsing list of ranges");
    pristine = 1ull << 1;
    pristine |= 1ull << 2;
    pristine |= 1ull << 10;
    pristine |= 1ull << 11;
    pristine |= 1ull << 12;
    pristine |= 1ull << 32;
    check_parse_unparse("1-2,10-12,32", pristine);
    pristine |= 1ull << 33;
    check_parse_unparse("1-2,10-12,32-33", pristine);

    TEST_STEP("Unparsing/parsing the max element");
    pristine = 1ull << 63;
    check_parse_unparse("63", pristine);
    pristine |= 1ull << 62;
    check_parse_unparse("62-63", pristine);
    pristine |= 1ull << 61;
    check_parse_unparse("61-63", pristine);
    pristine &= ~(1ull << 62);
    check_parse_unparse("61,63", pristine);

    TEST_STEP("Checking subset detection");
    check_subset(0, 0);
    check_subset(0, 1 << 0);
    check_subset(1 << 0, 1 << 0);
    check_subset(1 << 0, (1 << 1) | (1 << 0));
    check_subset((1 << 1) | (1 << 0), UINT64_MAX);
    check_subset(UINT64_MAX, UINT64_MAX);
    check_subset(1, 0);
    check_subset(UINT64_MAX, 1);
    check_subset((1 << 2) | (1 << 0), (1 << 1) | (1 << 0));

    TEST_STEP("Checking charset range addition");
    check_charset_add(RANGES({' ', ' '}));
    check_charset_add(RANGES({' ', '~'}));
    check_charset_add(RANGES({' ', '~'}, {' ', '~'}));
    check_charset_add(RANGES({' ', '@'}, {'A', '~'}));
    check_charset_add(RANGES({' ', '@'}, {'A', '~'}));
    check_charset_add(RANGES({' ', 'z'}, {'A', '~'}));
    check_charset_add(RANGES({' ', '~'}, {'A', 'Z'}));
    check_charset_add(RANGES({' ', '?'}, {'a', '~'}, {'@', 'a'}));

    TEST_STEP("Checking charset range exclusion");
    check_charset_exclude(RANGES({' ', ' '}));
    check_charset_exclude(RANGES({' ', '~'}));
    check_charset_exclude(RANGES({0, UINT8_MAX}));
    check_charset_exclude(RANGES({' ', '~'}, {' ', '~'}));
    check_charset_exclude(RANGES({' ', '@'}, {'A', '~'}));
    check_charset_exclude(RANGES({' ', '@'}, {'A', '~'}));
    check_charset_exclude(RANGES({' ', 'z'}, {'A', '~'}));
    check_charset_exclude(RANGES({' ', '~'}, {'A', 'Z'}));
    check_charset_exclude(RANGES({' ', '?'}, {'a', '~'}, {'@', 'a'}));

    TEST_STEP("Checking adding and unfolding char sequences");
    check_charset_add_string("", "", 0);
    check_charset_add_string("abcdef",
                             "abcdef", sizeof("abcdef") - 1);
    check_charset_add_string("ffedcbaa",
                             "abcdef", sizeof("abcdef") - 1);
    check_charset_add_string("\x80\xFF",
                             "\x80\xFF", sizeof("\x80\xFF") - 1);

    /* See objective_* for what every check is about */
    /*@ assert objective: te_fc_checked == 40; */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

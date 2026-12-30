/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs. All rights reserved. */
/** @file
 * @brief Test for buffer generation functions.
 *
 * Testing buffer generation functions.
 */

/** @page tools_make_bufs te_make_printable_buf test
 *
 * @objective Testing buffer generation functions.
 *
 * Test the correctness of te_make_printable_buf function.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/make_bufs"

#include "te_config.h"

#include <string.h>
#include <regex.h>

#include "tapi_test.h"
#include "tapi_mem.h"
#include "te_bufs.h"

/* How many buffers were as expected, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ requires 1 <= min_len <= max_len;
    requires te_fc_str(spec) && te_fc_str(exp_match);
    assigns te_fc_checked, te_fc_regexec_rc, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_valid_buf(size_t min_len, size_t max_len, const char *spec,
                const char *exp_match)
{
    char *buf = NULL;
    size_t len;
    regex_t re;

    if (regcomp(&re, exp_match, REG_EXTENDED | REG_NOSUB) != 0)
        TE_FATAL_ERROR("Cannot compile '%s'", exp_match);

    CHECK_NOT_NULL(buf = te_make_spec_buf(min_len, max_len, &len, spec));
    if (len < min_len || len > max_len)
    {
        /*@ assert defect: !(min_len <= len <= max_len); */
        TEST_VERDICT("The generated length is outside of "
                     "the valid range: %zu", len);
    }

    if (buf[len - 1] != '\0')
    {
        /*@ assert defect: buf[len - 1] != 0; */
        TEST_VERDICT("The buffer is not zero terminated");
    }
    if (strlen(buf) + 1 != len)
    {
        /*@ assert defect: strlen(buf) != len - 1; */
        TEST_VERDICT("The reported length %zu is incorrect: should be %zu",
                     len, strlen(buf) + 1);
    }

    if (len > 1)
    {
        if (regexec(&re, buf, 0, NULL, 0) != 0)
        {
            ERROR("'%s' does not match RE '%s'", buf, exp_match);
            /*@ assert defect: te_fc_regexec_rc != 0; */
            TEST_VERDICT("The buffer contains invalid characters");
        }
    }

    /*@ assert objective_buf: min_len <= len <= max_len &&
          strlen(buf) == len - 1 && (len > 1 ==> te_fc_regexec_rc == 0); */
    //@ ghost te_fc_checked++;
    free(buf);
    regfree(&re);
}

int
main(int argc, char **argv)
{
    unsigned int i;
    unsigned int min_len;
    unsigned int max_len;
    unsigned int n_iterations;
    bool embedded_zeroes = false;

    static const char *const specs[][3] = {
        {"digits", TE_FILL_SPEC_DECIMAL, "^[[:digit:]]+$"},
        {"hex digits", TE_FILL_SPEC_HEX, "^[[:xdigit:]]+$"},
        {"letters", TE_FILL_SPEC_WORD, "^[[:alpha:]]+$"},
        {"C id", TE_FILL_SPEC_C_ID, "^[[:alpha:]_][[:alnum:]_]*$"},
        {"filename", TE_FILL_SPEC_FILENAME,
         "^[[:alnum:]_%+=@^-][[:alnum:]_%+=@^.-]*$"},
        {"URI chunk", TE_FILL_SPEC_URI_CHUNK, "^[[:alnum:]_.~-]+$"},
        {"XML name", TE_FILL_SPEC_XML_NAME, "^[[:alpha:]_][[:alnum:]_.-]*"},
        {"JSON literal", TE_FILL_SPEC_JSON_STR, "^[][ !#-Z^-~]+$"},
        {"XML text", TE_FILL_SPEC_XML_TEXT, "^[][\n !#-%(-;=?-~]+$"},
        {"printable characters", TE_FILL_SPEC_PRINTABLE, "^[[:print:]]+$"},
        {"text", TE_FILL_SPEC_TEXT, "^[\n\t[:print:]]+$"},
        {"ASCII characters", TE_FILL_SPEC_ASCII, "^[\x1-\x7F]+$"},
        {"([a-z^d-x^k-p])\\0", "([a-z^d-x^k-p])`\0", "^[abcklmnopyz]+$"},
        {"([^`\\0\\x1-\\x1F\\x7F-\\xFF^\\n\\t])",
         "([^`\0\x1-\x1F\x7F-\xFF^\n\t])`\0", "^[\n\t[:print:]]+$"},
        {"x(yz)`\\0", "x(yz)`\0", "^x(yz)*(yz?)?$"},
    };
    unsigned int specno;

    TEST_START;
    //@ ghost te_fc_checked = 0;

    TEST_GET_UINT_PARAM(min_len);
    TEST_GET_UINT_PARAM(max_len);
    TEST_GET_UINT_PARAM(n_iterations);
    /*@ admit params: 1 <= min_len <= max_len && n_iterations <= 1000000; */

    TEST_STEP("Generate random buffers");
    /*@ loop invariant 0 <= specno <= sizeof(specs) / sizeof(specs[0]);
        loop invariant te_fc_checked == specno * n_iterations;
        loop assigns specno, i, te_fc_checked, te_fc_regexec_rc, te_fc_jump;
        loop variant sizeof(specs) / sizeof(specs[0]) - specno; */
    for (specno = 0; specno < TE_ARRAY_LEN(specs); specno++)
    {
        /*@ assert rows: specno == 0 || specno == 1 || specno == 2 || specno == 3 ||
              specno == 4 || specno == 5 || specno == 6 || specno == 7 ||
              specno == 8 || specno == 9 || specno == 10 || specno == 11 ||
              specno == 12 || specno == 13 || specno == 14; */
        TEST_SUBSTEP("Checking buffer constraint: %s", specs[specno][0]);
        /*@ loop invariant 0 <= i <= n_iterations;
            loop invariant te_fc_checked == specno * n_iterations + i;
            loop assigns i, te_fc_checked, te_fc_regexec_rc, te_fc_jump;
            loop variant n_iterations - i; */
        for (i = 0; i < n_iterations; i++)
        {
            check_valid_buf(min_len, max_len, specs[specno][1],
                            specs[specno][2]);
        }
    }

    TEST_STEP("Check embedded zeroes");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, embedded_zeroes;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations && !embedded_zeroes; i++)
    {
        size_t len;
        char *buf = te_make_buf(min_len, max_len, &len);
        size_t j;

        /*@ loop invariant 0 <= j <= len - 1;
            loop assigns j, embedded_zeroes;
            loop variant len - 1 - j; */
        for (j = 0; j < len - 1; j++)
        {
            if (buf[j] == '\0')
            {
                embedded_zeroes = true;
                break;
            }
        }
        free(buf);
    }
    if (!embedded_zeroes)
    {
        /*@ assert defect: !embedded_zeroes; */
        TEST_VERDICT("No embedded zeroes after %u iterations", n_iterations);
    }

    /* Every buffer counted is as expected, see check_valid_buf() */
    /*@ assert objective: embedded_zeroes &&
          te_fc_checked == sizeof(specs) / sizeof(specs[0]) * n_iterations; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

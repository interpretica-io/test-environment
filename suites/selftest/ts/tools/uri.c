/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for URI-handling functions
 *
 * Testing URI-handling routines.
 */

/** @page tools_uri URI handling test
 *
 * @objective Testing URI-handling routines.
 *
 * Test the correctness of URI-handling functions.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/uri"

#include "te_config.h"

#include <regex.h>

#include "tapi_test.h"
#include "te_string.h"
#include "te_kvpair.h"
#include "te_bufs.h"
#include "te_str.h"

static const char *const mode_names[] = {
    [TE_STRING_URI_ESCAPE_BASE] = "generic URI",
    [TE_STRING_URI_ESCAPE_USER] = "userinfo",
    [TE_STRING_URI_ESCAPE_HOST] = "host",
    [TE_STRING_URI_ESCAPE_PATH_SEGMENT] = "path segment",
    [TE_STRING_URI_ESCAPE_PATH] = "path",
    [TE_STRING_URI_ESCAPE_QUERY] = "query string",
    [TE_STRING_URI_ESCAPE_QUERY_VALUE] = "query key/value",
    [TE_STRING_URI_ESCAPE_FRAG] = "fragment"
};

/* How many checks were passed, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_unreserved(void)
{
    char *uri_part = te_make_spec_buf(10, 20, NULL,
                                      TE_FILL_SPEC_URI_CHUNK);
    te_string_uri_escape_mode mode;

    CHECK_NOT_NULL(uri_part);
    /*@ loop invariant TE_STRING_URI_ESCAPE_BASE <= mode <=
          TE_STRING_URI_ESCAPE_FRAG + 1;
        loop assigns mode, te_fc_jump;
        loop variant TE_STRING_URI_ESCAPE_FRAG + 1 - mode; */
    for (mode = TE_STRING_URI_ESCAPE_BASE;
         mode <= TE_STRING_URI_ESCAPE_FRAG;
         mode++)
    {
        te_string result = TE_STRING_INIT;
        const char *actual;

        te_string_append_escape_uri(&result, mode, uri_part);
        actual = te_string_value(&result);

        if (strcmp(actual, uri_part) != 0)
        {
            ERROR("'%s' should not have changed, but got '%s'",
                  uri_part, actual);
            te_string_free(&result);
            free(uri_part);
            /*@ assert defect: !te_fc_same_str(actual, uri_part); */
            TEST_VERDICT("Incorrect escaping for a %s", mode_names[mode]);
        }
        /*@ assert objective_same: te_fc_same_str(actual, uri_part); */
        te_string_free(&result);
    }

    //@ ghost te_fc_checked++;
    free(uri_part);
}

/*@ assigns te_fc_checked, te_fc_jump, te_fc_regexec_rc;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_obligatory_escaping(void)
{
    char input[16];
    te_string_uri_escape_mode mode;
    regex_t re;
    int comp_rc;

    CHECK_RC(te_fill_spec_buf(input, sizeof(input) - 1,
                              "[\1-\x20\"%<>\\^``{|}\x7F-\xFF]"));
    input[sizeof(input) - 1] = '\0';
    /*@ assert text: valid_read_string(&input[0]); */
    comp_rc = regcomp(&re, "^(%[0-9A-F]{2}){15}$", REG_EXTENDED | REG_NOSUB);
    if (comp_rc != 0)
    {
        /*@ assert defect: comp_rc != 0; */
        TEST_FAIL("Cannot compile a regular expression");
    }

    /*@ loop invariant TE_STRING_URI_ESCAPE_BASE <= mode <=
          TE_STRING_URI_ESCAPE_FRAG + 1;
        loop invariant valid_read_string(&input[0]);
        loop assigns mode, te_fc_jump, te_fc_regexec_rc;
        loop variant TE_STRING_URI_ESCAPE_FRAG + 1 - mode; */
    for (mode = TE_STRING_URI_ESCAPE_BASE;
         mode <= TE_STRING_URI_ESCAPE_FRAG;
         mode++)
    {
        te_string result = TE_STRING_INIT;

        te_string_append_escape_uri(&result, mode, input);

        if (regexec(&re, te_string_value(&result), 0, NULL, 0) != 0)
        {
            ERROR("'%s' should have been totally escaped, but got '%s'",
                  input, te_string_value(&result));
            te_string_free(&result);
            regfree(&re);
            /*@ assert defect: te_fc_regexec_rc != 0; */
            TEST_VERDICT("Incorrect escaping for a %s", mode_names[mode]);
        }

        /*@ assert objective_escaped: te_fc_regexec_rc == 0; */
        te_string_free(&result);
    }

    //@ ghost te_fc_checked++;
    regfree(&re);
}

/*@ requires te_fc_str(input) && te_fc_str(expected);
    requires 0 <= mode <= TE_STRING_URI_ESCAPE_FRAG;
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_uri_escape(const char *input, te_string_uri_escape_mode mode,
                 const char *expected)
{
    te_string result = TE_STRING_INIT;
    const char *actual;

    te_string_append_escape_uri(&result, mode, input);

    actual = te_string_value(&result);
    if (strcmp(actual, expected) != 0)
    {
        ERROR("'%s' should have been escaped to '%s', got '%s'",
              input, expected, actual);
        te_string_free(&result);
        /*@ assert defect: !te_fc_same_str(actual, expected); */
        TEST_VERDICT("Incorrect escaping for a %s", mode_names[mode]);
    }
    /*@ assert objective_expected: te_fc_same_str(actual, expected); */
    //@ ghost te_fc_checked++;
    te_string_free(&result);
}

/** A key and its value */
typedef struct key_value {
    const char *key;
    const char *value;
} key_value;

/*@ requires te_fc_str(expected);
    requires \valid_read(pairs + (0 .. num - 1));
    requires \forall integer p_; 0 <= p_ < num ==>
      te_fc_str(pairs[p_].key) && te_fc_str(pairs[p_].value);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_kvpair(const char *expected, unsigned int num, const key_value *pairs)
{
    unsigned int i;
    te_kvpair_h kvp;
    te_string result = TE_STRING_INIT;
    const char *actual;

    te_kvpair_init(&kvp);
    /*@ loop invariant 0 <= i <= num;
        loop assigns i, kvp, te_fc_jump;
        loop variant num - i; */
    for (i = 0; i < num; i++)
        CHECK_RC(te_kvpair_add(&kvp, pairs[i].key, "%s", pairs[i].value));

    te_kvpair_to_uri_query(&kvp, &result);
    te_kvpair_fini(&kvp);

    actual = te_string_value(&result);
    if (strcmp(actual, expected) != 0)
    {
        ERROR("Expected '%s', got '%s'", expected, actual);
        te_string_free(&result);
        /*@ assert defect: !te_fc_same_str(actual, expected); */
        TEST_VERDICT("Invalid escaping for key-value pairs");
    }
    /*@ assert objective_expected: te_fc_same_str(actual, expected); */
    //@ ghost te_fc_checked++;
    te_string_free(&result);
}

/*@ requires te_fc_str(expected);
    requires \valid_read(items + (0 .. num - 1));
    requires num <= INT_MAX;
    requires \forall integer p_; 0 <= p_ < num ==> te_fc_str(items[p_]);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_join_uri_path(const char *expected, unsigned int num,
                    const char *const *items)
{
    te_string result = TE_STRING_INIT;
    const char *actual;
    te_vec vec = TE_VEC_INIT(const char *);
    unsigned int i;

    /*@ loop invariant 0 <= i <= num;
        loop invariant vec.element_size == sizeof(char *);
        loop invariant vec.data.len == i * sizeof(char *);
        loop assigns i, vec, te_fc_jump;
        loop variant num - i; */
    for (i = 0; i < num; i++)
        CHECK_RC(TE_VEC_APPEND(&vec, items[i]));

    te_string_join_uri_path(&result, &vec);
    te_vec_free(&vec);

    actual = te_string_value(&result);
    if (strcmp(actual, expected) != 0)
    {
        ERROR("Expected '%s', got '%s'", expected, actual);
        te_string_free(&result);
        /*@ assert defect: !te_fc_same_str(actual, expected); */
        TEST_VERDICT("Invalid escaping for path segments");
    }
    /*@ assert objective_expected: te_fc_same_str(actual, expected); */
    //@ ghost te_fc_checked++;
    te_string_free(&result);
}

/*@ requires te_fc_str(expected);
    requires scheme == \null || te_fc_str(scheme);
    requires userinfo == \null || te_fc_str(userinfo);
    requires host == \null || te_fc_str(host);
    requires path == \null || te_fc_str(path);
    requires query == \null || te_fc_str(query);
    requires frag == \null || te_fc_str(frag);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_uri_build(const char *scheme, const char *userinfo, const char *host,
                unsigned int port, const char *path, const char *query,
                const char *frag, const char *expected)
{
    te_string str = TE_STRING_INIT;
    const char *actual;

    te_string_build_uri(&str, scheme, userinfo, host, port, path, query, frag);
    actual = te_string_value(&str);
    if (strcmp(actual, expected) != 0)
    {
        ERROR("Expected scheme: %s + userinfo: %s + host: %s:%u + path: %s + "
              "query: %s + frag: %s = '%s', got '%s'",
              te_str_empty_if_null(scheme), te_str_empty_if_null(userinfo),
              te_str_empty_if_null(host), port, te_str_empty_if_null(path),
              te_str_empty_if_null(query), te_str_empty_if_null(frag),
              expected, actual);
        te_string_free(&str);
        /*@ assert defect: !te_fc_same_str(actual, expected); */
        TEST_VERDICT("URI improperly constructed");
    }
    /*@ assert objective_expected: te_fc_same_str(actual, expected); */
    //@ ghost te_fc_checked++;
    te_string_free(&str);
}

int
main(int argc, char **argv)
{
    TEST_START;

    //@ ghost te_fc_checked = 0;
    TEST_STEP("Checking URI non-escaping");
    check_unreserved();

    TEST_STEP("Checking obligatory URI escaping");
    check_obligatory_escaping();

    TEST_STEP("Checking specific URI escaping");
    check_uri_escape("user:(password)", TE_STRING_URI_ESCAPE_USER,
                     "user:(password)");
    check_uri_escape("user@domain", TE_STRING_URI_ESCAPE_USER,
                     "user%40domain");
    check_uri_escape("[ffff:ffff:ffff:ffff:ffff:ffff]",
                     TE_STRING_URI_ESCAPE_HOST,
                     "[ffff:ffff:ffff:ffff:ffff:ffff]");
    check_uri_escape("strange/host@domain",
                     TE_STRING_URI_ESCAPE_HOST,
                     "strange%2Fhost%40domain");
    check_uri_escape("/a/b/c?", TE_STRING_URI_ESCAPE_PATH,
                     "/a/b/c%3F");
    check_uri_escape("/a/b/c?", TE_STRING_URI_ESCAPE_PATH_SEGMENT,
                     "%2Fa%2Fb%2Fc%3F");
    check_uri_escape("a=b&c=d?;e=f#", TE_STRING_URI_ESCAPE_QUERY,
                     "a=b&c=d?;e=f%23");
    check_uri_escape("a=b&c=d?;e=f#", TE_STRING_URI_ESCAPE_QUERY_VALUE,
                     "a%3Db%26c%3Dd?%3Be%3Df%23");
    check_uri_escape("a=b&c=d?;e=f#", TE_STRING_URI_ESCAPE_FRAG,
                     "a=b&c=d?;e=f%23");

    TEST_STEP("Checking URI path joining");
    check_join_uri_path("a/b%2Fc/d%3F", 3,
                        (const char *const []){"a", "b/c", "d?"});

    TEST_STEP("Checking kvpair-to-query conversion");
    check_kvpair("a=b&c=d%3De&e=f%26", 3,
                 (const key_value[]){
                     {"a", "b"}, {"c", "d=e"}, {"e", "f&"}
                 });

    TEST_STEP("Check URI build");
    check_uri_build("http", "user", "example.com", 80, "/path", "query",
                    "fragment",
                    "http://user@example.com:80/path?query#fragment");
    check_uri_build("http", "user 1", "strange/host.com", 0,
                    "path%2Fsubpath", "key=%3F", "fragment 2",
                    "http://user%201@strange%2Fhost.com/path%2Fsubpath?key=%3F"
                    "#fragment%202");
    check_uri_build(NULL, NULL, "example.com", 0, NULL, NULL, NULL,
                    "//example.com");
    check_uri_build("mailto", NULL, NULL, 0, "user@domain.com", NULL, NULL,
                    "mailto:user@domain.com");
    check_uri_build(NULL, NULL, NULL, 0, "../../path", NULL, NULL,
                    "../../path");
    check_uri_build(NULL, NULL, NULL, 0, NULL, "query", NULL, "?query");
    check_uri_build(NULL, NULL, NULL, 0, NULL, NULL, "frag", "#frag");

    /* See objective_* for what every check is about */
    /*@ assert objective: te_fc_checked == 20; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

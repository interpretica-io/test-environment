/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for JSON generating functions
 *
 * Testing JSON generating routines.
 */

/** @page tools_json JSON generation test
 *
 * @objective Testing JSON generating routines.
 *
 * Test the correctness of JSON generating functions.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/json"

#include "te_config.h"

#include "tapi_test.h"
#include "te_json.h"
#include "te_str.h"
#include "te_file.h"

/** Name of a file for JSON, or @c NULL if JSON is put into a string */
static char *tmp_file = NULL;
/** String where JSON is put */
static te_string dest = TE_STRING_INIT;
/** File where JSON is put */
static FILE *file = NULL;

/* How many pieces of JSON are checked */
//@ ghost int te_fc_checked;

typedef struct key_value {
    const char *key;
    const char *value;
} key_value;

typedef struct int_row {
    unsigned int n;
    int vals[2];
} int_row;

/** Make an array of strings with the number of them */
#define STRS(strs_...) (const char *[]){strs_}, \
    TE_ARRAY_LEN(((const char *[]){strs_}))

/** Make an array of pairs with the number of them */
#define PAIRS(pairs_...) (const key_value []){pairs_}, \
    TE_ARRAY_LEN(((const key_value []){pairs_}))

/** Make an array of rows with the number of them */
#define ROWS(rows_...) (const int_row []){rows_}, \
    TE_ARRAY_LEN(((const int_row []){rows_}))

/*@ predicate te_fc_strings{L}(char **strs, integer n) =
      \forall integer k; 0 <= k < n ==>
        \valid_read(strs + k) && te_fc_str(strs[k]);
    predicate te_fc_pairs{L}(key_value *kv, integer n) =
      \forall integer k; 0 <= k < n ==>
        \valid_read(kv + k) && te_fc_str(kv[k].key) &&
        (kv[k].value == \null || te_fc_str(kv[k].value)); */

/** What is put into a context is neither the context nor the string */
#define te_fc_apart(ctx_, data_) \
    (\separated(ctx_, data_) && \
     \separated(te_fc_json_dest(ctx_), data_))

/*@ requires te_fc_json_live(ctx);
    requires te_fc_str(val);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_string(te_json_ctx_t *ctx, const char *val)
{
    te_json_add_string(ctx, "%s", val);
}

/*@ requires te_fc_json_live(ctx);
    requires te_fc_strings(strs, n);
    requires te_fc_apart(ctx, strs + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_append_string(te_json_ctx_t *ctx, const char **strs, unsigned int n)
{
    unsigned int i;

    te_json_start_string(ctx);

    /*@ loop invariant 0 <= i <= n;
        loop invariant te_fc_json_live(ctx);
        loop invariant ctx->out_type == \at(ctx->out_type, Pre);
        loop invariant ctx->out_loc.dest_str ==
          \at(ctx->out_loc.dest_str, Pre);
        loop assigns i, te_fc_json_loop_assigns(ctx);
        loop variant n - i; */
    for (i = 0; i < n; i++)
        te_json_append_string(ctx, "%s", strs[i]);

    te_json_end(ctx);
}

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_int(te_json_ctx_t *ctx, intmax_t val)
{
    te_json_add_integer(ctx, val);
}

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_float(te_json_ctx_t *ctx, double val)
{
    te_json_add_float(ctx, val, 6);
}

/*@ requires te_fc_json_live(ctx);
    requires te_fc_strings(strs, n);
    requires te_fc_apart(ctx, strs + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_array(te_json_ctx_t *ctx, const char **strs, unsigned int n)
{
    unsigned int i;

    te_json_start_array(ctx);
    /*@ loop invariant 0 <= i <= n;
        loop invariant te_fc_json_live(ctx);
        loop invariant ctx->out_type == \at(ctx->out_type, Pre);
        loop invariant ctx->out_loc.dest_str ==
          \at(ctx->out_loc.dest_str, Pre);
        loop assigns i, te_fc_json_loop_assigns(ctx);
        loop variant n - i; */
    for (i = 0; i < n; i++)
        te_json_add_string(ctx, "%s", strs[i]);

    te_json_end(ctx);
}

/*@ requires te_fc_json_live(ctx);
    requires te_fc_pairs(kv, n);
    requires te_fc_apart(ctx, kv + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_object(te_json_ctx_t *ctx, const key_value *kv, unsigned int n)
{
    unsigned int i;

    te_json_start_object(ctx);
    /*@ loop invariant 0 <= i <= n;
        loop invariant te_fc_json_live(ctx);
        loop invariant ctx->out_type == \at(ctx->out_type, Pre);
        loop invariant ctx->out_loc.dest_str ==
          \at(ctx->out_loc.dest_str, Pre);
        loop assigns i, te_fc_json_loop_assigns(ctx);
        loop variant n - i; */
    for (i = 0; i < n; i++)
    {
        te_json_add_key(ctx, kv[i].key);
        te_json_add_string(ctx, "%s", kv[i].value);
    }
    te_json_end(ctx);
}

/*@ requires te_fc_json_live(ctx);
    requires te_fc_pairs(kv, n);
    requires te_fc_apart(ctx, kv + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_optkeys(te_json_ctx_t *ctx, const key_value *kv, unsigned int n)
{
    unsigned int i;

    te_json_start_object(ctx);
    /*@ loop invariant 0 <= i <= n;
        loop invariant te_fc_json_live(ctx);
        loop invariant ctx->out_type == \at(ctx->out_type, Pre);
        loop invariant ctx->out_loc.dest_str ==
          \at(ctx->out_loc.dest_str, Pre);
        loop assigns i, te_fc_json_loop_assigns(ctx);
        loop variant n - i; */
    for (i = 0; i < n; i++)
        te_json_add_key_str(ctx, kv[i].key, kv[i].value);
    te_json_end(ctx);
}

/*@ requires te_fc_json_live(ctx);
    requires te_fc_pairs(kv, n);
    requires te_fc_apart(ctx, kv + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_kvpair(te_json_ctx_t *ctx, const key_value *kv, unsigned int n)
{
    unsigned int i;
    te_kvpair_h kvp;

    te_kvpair_init(&kvp);
    /*@ loop invariant 0 <= i <= n;
        loop assigns i, kvp;
        loop variant n - i; */
    for (i = 0; i < n; i++)
        te_kvpair_add(&kvp, kv[i].key, "%s", kv[i].value);
    te_json_add_kvpair(ctx, &kvp);
    te_kvpair_fini(&kvp);
}

/*@ requires te_fc_json_live(ctx);
    requires \forall integer k; 0 <= k < n ==>
      \valid_read(rows + k) && rows[k].n <= 2;
    requires te_fc_apart(ctx, rows + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_array_of_arrays(te_json_ctx_t *ctx, const int_row *rows, unsigned int n)
{
    unsigned int i;
    unsigned int j;

    te_json_start_array(ctx);
    /*@ loop invariant 0 <= i <= n;
        loop invariant te_fc_json_live(ctx);
        loop invariant ctx->out_type == \at(ctx->out_type, Pre);
        loop invariant ctx->out_loc.dest_str ==
          \at(ctx->out_loc.dest_str, Pre);
        loop assigns i, j, te_fc_json_loop_assigns(ctx);
        loop variant n - i; */
    for (i = 0; i < n; i++)
    {
        te_json_start_array(ctx);

        /*@ loop invariant 0 <= j <= rows[i].n;
            loop invariant te_fc_json_live(ctx);
            loop invariant ctx->out_type == \at(ctx->out_type, Pre);
            loop invariant ctx->out_loc.dest_str ==
              \at(ctx->out_loc.dest_str, Pre);
            loop assigns j, te_fc_json_loop_assigns(ctx);
            loop variant rows[i].n - j; */
        for (j = 0; j < rows[i].n; j++)
            te_json_add_integer(ctx, rows[i].vals[j]);

        te_json_end(ctx);
    }
    te_json_end(ctx);
}

/*@ requires te_fc_json_live(ctx);
    requires n == 0 || strs != \null;
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_array_of_str(te_json_ctx_t *ctx, bool skip_null, const char **strs,
                     unsigned int n)
{
    te_json_add_array_str(ctx, skip_null, n, strs);
}

/*@ requires te_fc_json_live(ctx);
    requires te_fc_strings(strs, n);
    requires te_fc_apart(ctx, strs + (0 .. n - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx); */
static void
do_json_append_raw(te_json_ctx_t *ctx, bool use_len, const char **strs,
                   unsigned int n)
{
    unsigned int i;

    te_json_start_raw(ctx);

    /*@ loop invariant 0 <= i <= n;
        loop invariant \forall integer k; 0 <= k < n ==>
          strs[k] == \at(strs[k], Pre);
        loop invariant te_fc_json_live(ctx);
        loop invariant ctx->out_type == \at(ctx->out_type, Pre);
        loop invariant ctx->out_loc.dest_str ==
          \at(ctx->out_loc.dest_str, Pre);
        loop assigns i, te_fc_json_loop_assigns(ctx);
        loop variant n - i; */
    for (i = 0; i < n; i++)
    {
        /* Only literals come here, but WP does not know what is in them */
        /*@ admit literal: valid_read_string(strs[i]); */
        te_json_append_raw(ctx, strs[i], use_len ? strlen(strs[i]) : 0);
    }

    te_json_end(ctx);
}

/**
 * Prepare a context.
 *
 * @param ctx   Context.
 */
/*@ requires \valid(ctx) && te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0;
    assigns te_fc_jump, *ctx, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno;
    ensures te_fc_jump == 0;
    ensures te_fc_json_live(ctx) && te_fc_string(&dest);
    ensures tmp_file != \null ==>
      \valid(file) && ctx->out_type == TE_JSON_OUT_FILE;
    ensures tmp_file == \null ==> ctx->out_type == TE_JSON_OUT_STR &&
      ctx->out_loc.dest_str == &dest; */
static void
start_json(te_json_ctx_t *ctx)
{
    if (tmp_file != NULL)
    {
        CHECK_NOT_NULL(file = fopen(tmp_file, "w+"));
        *ctx = (te_json_ctx_t)TE_JSON_INIT_FILE(file);
    }
    else
    {
        te_string_reset(&dest);
        *ctx = (te_json_ctx_t)TE_JSON_INIT_STR(&dest);
    }
}

/**
 * Read what is put into the file.
 *
 * @param f     File, it is closed.
 *
 * @return Contents of the file, should be freed.
 */
/*@ requires \valid(f);
    assigns te_fc_file_left, errno;
    ensures te_fc_result_str(\result); */
static char *
read_json(FILE *f)
{
    char buf[1024];
    size_t len;

    rewind(f);
    len = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[len] = '\0';

    return TE_STRDUP(buf);
}

/**
 * Check what is put into a context.
 *
 * @param ctx       Context.
 * @param expected  Expected JSON.
 */
/*@ requires te_fc_json_live(ctx) && te_fc_str(expected);
    requires te_fc_string(&dest);
    requires tmp_file != \null ==> \valid(file);
    requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno;
    ensures te_fc_jump == 0;
    ensures te_fc_string(&dest) && dest.ptr == \null;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
finish_json(te_json_ctx_t *ctx, const char *expected)
{
    char *file_result = NULL;
    const char *result;

    if (tmp_file != NULL)
    {
        file_result = read_json(file);
        file = NULL;
    }
    result = tmp_file != NULL ? file_result : te_str_empty_if_null(dest.ptr);

    if (ctx->current_level != 0)
    {
        /*@ assert defect: ctx->current_level != 0; */
        TEST_VERDICT("Invalid JSON nesting");
    }

    if (strcmp(result, expected) != 0)
    {
        ERROR("Unexpected JSON escaping: %s (expected %s)",
              result, expected);
        /*@ assert defect: !te_fc_same_str(result, expected); */
        TEST_VERDICT("JSON escaping is wrong");
    }
    /*@ assert same: te_fc_same_str(result, expected); */

    free(file_result);
    te_string_free(&dest);
    //@ ghost te_fc_checked++;
}

/**
 * Check JSON made by a function.
 *
 * @param func_         Function.
 * @param expected_     Expected JSON.
 * @param args_         Arguments of the function.
 */
#define CHECK_JSON(func_, expected_, args_...) \
    do {                                        \
        te_json_ctx_t ctx_;                     \
                                                \
        start_json(&ctx_);                      \
        func_(&ctx_, args_);                    \
        finish_json(&ctx_, expected_);          \
    } while (0)

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_integers(void)
{
    CHECK_JSON(do_json_int, "0", 0);
    CHECK_JSON(do_json_int, "2147483647", INT_MAX);
    CHECK_JSON(do_json_int, "-1", -1);
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 6; */
static void
check_floats(void)
{
    CHECK_JSON(do_json_float, "0", 0.0);
    CHECK_JSON(do_json_float, "0.5", 0.5);
    CHECK_JSON(do_json_float, "-1", -1.0);
    CHECK_JSON(do_json_float, "1e+06", 1e6);
    CHECK_JSON(do_json_float, "null", INFINITY);
    CHECK_JSON(do_json_float, "null", NAN);
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_strings(void)
{
    CHECK_JSON(do_json_string, "\"\"", "");
    CHECK_JSON(do_json_string, "\"abc def\"", "abc def");
    CHECK_JSON(do_json_string, "\"\\u0001\\u0007\\b\\f\\n\\r\\t\\u000b"
               "\\\\\\/\\\"\\u007f\"", "\x1\a\b\f\n\r\t\v\\/\"\x7F");
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 2; */
static void
check_appended_strings(void)
{
    CHECK_JSON(do_json_append_string, "\"\"", NULL, 0);
    CHECK_JSON(do_json_append_string, "\"abc xyz\"", STRS("a", "b", "c xyz"));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_arrays(void)
{
    CHECK_JSON(do_json_array, "[]", NULL, 0);
    CHECK_JSON(do_json_array, "[\"a\"]", STRS("a"));
    CHECK_JSON(do_json_array, "[\"a\",\"b\"]", STRS("a", "b"));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_objects(void)
{
    CHECK_JSON(do_json_object, "{}", NULL, 0);
    CHECK_JSON(do_json_object, "{\"a\":\"b\"}", PAIRS({"a", "b"}));
    CHECK_JSON(do_json_object, "{\"a\":\"b\",\"c\":\"d\"}",
               PAIRS({"a", "b"}, {"c", "d"}));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_optkeys(void)
{
    CHECK_JSON(do_json_optkeys, "{}", NULL, 0);
    CHECK_JSON(do_json_optkeys, "{\"a\":\"b\"}", PAIRS({"a", "b"}));
    CHECK_JSON(do_json_optkeys, "{}", PAIRS({"c", NULL}));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 2; */
static void
check_escaped_optkeys(void)
{
    CHECK_JSON(do_json_optkeys, "{\"a\":\"b\",\"c\":\"\\n\"}",
               PAIRS({"a", "b"}, {"c", "\n"}));
    CHECK_JSON(do_json_optkeys, "{\"c\":\"\\n\"}",
               PAIRS({"a", NULL}, {"c", "\n"}));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 5; */
static void
check_nested(void)
{
    CHECK_JSON(do_json_array_of_arrays, "[]", NULL, 0);
    CHECK_JSON(do_json_array_of_arrays, "[[1]]", ROWS({1, {1}}));
    CHECK_JSON(do_json_array_of_arrays, "[[]]", ROWS({0, {0}}));
    CHECK_JSON(do_json_array_of_arrays, "[[1,2]]", ROWS({2, {1, 2}}));
    CHECK_JSON(do_json_array_of_arrays, "[[1,2],[3,4]]",
               ROWS({2, {1, 2}}, {2, {3, 4}}));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 7; */
static void
check_arrays_of_str(void)
{
    CHECK_JSON(do_json_array_of_str, "[]", true, NULL, 0);
    CHECK_JSON(do_json_array_of_str, "[\"abc\"]", true, STRS("abc"));
    CHECK_JSON(do_json_array_of_str, "[\"abc\",\"def\"]",
               true, STRS("abc", "def"));
    CHECK_JSON(do_json_array_of_str, "[]", true, STRS(NULL));
    CHECK_JSON(do_json_array_of_str, "[\"abc\"]", true, STRS(NULL, "abc"));
    CHECK_JSON(do_json_array_of_str, "[null]", false, STRS(NULL));
    CHECK_JSON(do_json_array_of_str, "[\"abc\",null]",
               false, STRS("abc", NULL));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_kvpairs(void)
{
    CHECK_JSON(do_json_kvpair, "{}", NULL, 0);
    CHECK_JSON(do_json_kvpair, "{\"a\":\"b\"}", PAIRS({"a", "b"}));
    CHECK_JSON(do_json_kvpair, "{\"a\":\"b\",\"c\":\"d\"}",
               PAIRS({"a", "b"}, {"c", "d"}));
}

/*@ requires te_fc_string(&dest);
    requires tmp_file == \null || te_fc_str(tmp_file);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked, file, dest.ptr, dest.size, dest.len,
            te_fc_file_left, errno, te_fc_json_nowhere;
    ensures te_fc_string(&dest);
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
check_raw(void)
{
    CHECK_JSON(do_json_append_raw, "", false, NULL, 0);
    CHECK_JSON(do_json_append_raw, "{\"a\": 3, \"b\": \"no\"}",
               false, STRS("{\"a\": ", "3, ", "\"b\": \"no\"}"));
    CHECK_JSON(do_json_append_raw, "{\"x\": 4, \"y\": 5}",
               true, STRS("{\"x\": 4, \"y\":", " 5}"));
}

int
main(int argc, char **argv)
{
    bool use_file;

    tmp_file = NULL;
    dest = (te_string)TE_STRING_INIT;

    TEST_START;
    TEST_GET_BOOL_PARAM(use_file);

    //@ ghost te_fc_checked = 0;

    if (use_file)
    {
        CHECK_NOT_NULL(tmp_file = te_file_create_unique("/tmp/te_tmp_",
                                                        NULL));
    }

    TEST_STEP("Checking JSON integers");
    check_integers();

    TEST_STEP("Checking JSON floats");
    check_floats();

    TEST_STEP("Checking JSON string escaping");
    check_strings();
    check_appended_strings();

    TEST_STEP("Checking JSON arrays");
    check_arrays();

    TEST_STEP("Checking JSON objects");
    check_objects();

    TEST_STEP("Checking JSON objects with optional keys");
    check_optkeys();
    check_escaped_optkeys();

    TEST_STEP("Checking JSON arrays of arrays");
    check_nested();

    TEST_STEP("Checking JSON arrays of strings");
    check_arrays_of_str();

    TEST_STEP("Checking conversion of kvpairs");
    check_kvpairs();

    TEST_STEP("Checking appending RAW json");
    check_raw();

    /*@ assert objective: te_fc_checked == 43; */
    TEST_SUCCESS;

cleanup:
    te_string_free(&dest);

    if (tmp_file != NULL)
    {
        unlink(tmp_file);
        free(tmp_file);
    }

    TEST_END;
}

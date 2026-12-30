/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_string_process_line() function
 *
 * Testing line processing routine.
 */

/** @page tools_lines te_string_process_line() test
 *
 * @objective Testing line processing function.
 *
 * Test the correctness of line processing function.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/lines"

#include "te_config.h"

#include "tapi_test.h"
#include "te_string.h"
#include "te_str.h"

/* What functions called back change, for proofs only */
#define TE_FC_CB_ASSIGNS up_counter, down_counter
#define TE_FC_CB_INVARIANT (0 == 0)

/*@ requires \valid((unsigned int *)data);
    requires te_fc_str(line);
    assigns *(unsigned int *)data; */
static te_errno
count_upward(char *line, void *data)
{
    unsigned int *counter = data;

    UNUSED(line);
    (*counter)++;

    return 0;
}

/*@ requires \valid((unsigned int *)data);
    requires te_fc_str(line);
    assigns *(unsigned int *)data; */
static te_errno
count_downward(char *line, void *data)
{
    unsigned int *counter = data;

    UNUSED(line);
    (*counter)--;

    return *counter == 0 ? TE_EOK : 0;
}

/*@ requires \valid((unsigned int *)data);
    requires te_fc_str(line);
    assigns *(unsigned int *)data; */
static te_errno
count_empty(char *line, void *data)
{
    unsigned int *counter = data;

    if (*line != '\0')
    {
        ERROR("Not empty line: %s", line);
        return TE_EINVAL;
    }

    (*counter)++;

    return 0;
}

/*@ requires 1 <= max_lines <= INT_MAX && max_line_size < UINT_MAX;
    requires te_fc_string(buffer);
    requires \valid(last_line) && \valid(n_lines);
    requires \separated(buffer, last_line, n_lines);
    assigns buffer->ptr, buffer->size, buffer->len, *last_line, *n_lines;
    ensures te_fc_string_init(buffer) && te_fc_result_ptr(buffer->ptr);
    ensures 1 <= *n_lines <= max_lines;
    ensures te_fc_result_ptr(*last_line);
    ensures max_line_size == 0 ==> **last_line == 0; */
static void
build_buffer(unsigned int max_lines, unsigned int max_line_size, bool crlf,
             te_string *buffer, char **last_line, unsigned int *n_lines)
{
    size_t actual_len;
    unsigned int i;

    *n_lines = rand_range(1, max_lines);

    /*@ loop invariant 0 <= i <= *n_lines;
        loop invariant te_fc_string(buffer);
        loop invariant i > 0 ==> te_fc_result_ptr(buffer->ptr);
        loop assigns i, actual_len, buffer->ptr, buffer->size, buffer->len;
        loop variant *n_lines - i; */
    for (i = 0; i < *n_lines; i++)
    {
        char *buf = te_make_printable_buf(1, max_line_size + 1, &actual_len);

        te_string_append_buf(buffer, buf, actual_len - 1);
        free(buf);

        if (crlf)
            te_string_append(buffer, "\r");
        te_string_append(buffer, "\n");
    }

    *last_line = te_make_printable_buf(1, max_line_size + 1, &actual_len);
    te_string_append_buf(buffer, *last_line, actual_len - 1);
}

int
main(int argc, char **argv)
{
    unsigned int n_iterations;
    unsigned int max_lines;
    unsigned int max_line_size;
    bool crlf;
    unsigned int i;
    char *last_line = NULL;
    unsigned int n_lines;
    unsigned int down_counter;
    unsigned int up_counter;
    /* How many buffers were processed as expected, for proofs only */
    //@ ghost unsigned int te_fc_random = 0;
    //@ ghost unsigned int te_fc_empty = 0;

    TEST_START;
    TEST_GET_UINT_PARAM(n_iterations);
    TEST_GET_UINT_PARAM(max_lines);
    TEST_GET_UINT_PARAM(max_line_size);
    TEST_GET_BOOL_PARAM(crlf);
    /*@ admit params: 1 <= max_lines <= INT_MAX && max_line_size < UINT_MAX; */

    TEST_STEP("Testing random buffers");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_random == i;
        loop assigns i, last_line, n_lines, up_counter, down_counter,
          te_fc_random, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        te_string str = TE_STRING_INIT;

        build_buffer(max_lines, max_line_size, crlf, &str,
                     &last_line, &n_lines);

        up_counter = down_counter = rand_range(1, n_lines);
        CHECK_RC(te_string_process_lines(&str, true, count_downward,
                                         &down_counter));

        if (down_counter != 0)
        {
            /*@ assert defect: down_counter != 0; */
            TEST_VERDICT("Line processing stopped early: %u lines unprocessed",
                         down_counter);
        }
        /*@ assert objective_stop: down_counter == 0; */
        CHECK_RC(te_string_process_lines(&str, true, count_upward,
                                         &up_counter));
        if (up_counter != n_lines)
        {
            ERROR("%u lines should be processed, but actually only %u",
                  n_lines, up_counter);
            /*@ assert defect: up_counter != n_lines; */
            TEST_VERDICT("Unexpected number of lines processed");
        }
        if (strcmp(str.ptr, last_line) != 0)
        {
            ERROR("Unexpected line trail: '%s' instead of '%s'",
                  str.ptr, last_line);
            /*@ assert defect: !te_fc_same_str(str.ptr, last_line); */
            TEST_VERDICT("Unexpected line trail");
        }

        /*@ assert objective_lines: up_counter == n_lines &&
              te_fc_same_str(str.ptr, last_line); */
        if (*last_line != '\0')
        {
            CHECK_RC(te_string_process_lines(&str, false, count_upward,
                                             &up_counter));
            if (up_counter != n_lines + 1)
            {
                /*@ assert defect: up_counter != (unsigned int)(n_lines + 1); */
                TEST_VERDICT("Trailing line unprocessed");
            }

            if (str.len != 0)
            {
                ERROR("Remaining trail: '%s'", str.ptr);
                /*@ assert defect: str.len != 0; */
                TEST_VERDICT("Unexpected line trail");
            }
            /*@ assert objective_trail: str.len == 0 &&
                  up_counter == (unsigned int)(n_lines + 1); */
        }

        //@ ghost te_fc_random++;
        free(last_line);
        te_string_free(&str);
    }

    TEST_STEP("Testing empty buffer");
    up_counter = 0;
    CHECK_RC(te_string_process_lines(&(te_string)TE_STRING_INIT, false,
                                     count_upward, &up_counter));
    if (up_counter != 0)
    {
        /*@ assert defect: up_counter != 0; */
        TEST_VERDICT("Callback called on an empty buffer");
    }

    TEST_STEP("Testing empty lines");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop invariant te_fc_empty == i;
        loop assigns i, last_line, n_lines, up_counter, down_counter,
          te_fc_empty, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        te_string str = TE_STRING_INIT;

        build_buffer(max_lines, 0, crlf, &str, &last_line, &n_lines);
        assert(*last_line == '\0');

        up_counter = 0;
        CHECK_RC(te_string_process_lines(&str, true, count_empty,
                                         &up_counter));
        if (up_counter != n_lines)
        {
            ERROR("Expected %u lines, actually %u lines processed",
                  n_lines, up_counter);
            /*@ assert defect: up_counter != n_lines; */
            TEST_VERDICT("Unexpected number of empty lines processed");
        }

        if (str.len > 0)
        {
            /*@ assert defect: str.len > 0; */
            TEST_VERDICT("Non-empty trail of empty lines (%zu chars)", str.len);
        }
        /*@ assert objective_empty: up_counter == n_lines && str.len == 0; */
        //@ ghost te_fc_empty++;

        free(last_line);
        te_string_free(&str);
    }

    /* See objective_* for what was checked about every buffer */
    /*@ assert objective: te_fc_random == n_iterations &&
          te_fc_empty == n_iterations; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

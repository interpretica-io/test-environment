/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2025 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI Job filters test: single filter
 *
 * TAPI Job filters test: single filter
 */

/** @page filters-single-filter Test for a single filter in TAPI Job filters.
 *
 * @objective Validate tapi_job_receive() in various circumstances.
 *
 * @param filter_chunks        List of output segments.
 * @param filter_newline       Separate output segments with newline if true.
 * @param filter_regexp        Regexp to look for.
 * @param filter_extract       Regexp group to extract
 *                             (0 means the whole mathed substring).
 * @param use_stdout           Use stdout if true, otherwise stderr.
 * @param delay                Delay in seconds between output segments.
 * @param wait_before_receive  Wait for the job completion before
 *                             trying to get matches.
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "filters/match_single"

#include "filters_suite.h"

/*@ requires te_fc_string_init(dest);
    requires n_lines > 0;
    requires \valid_read(lines + (0 .. n_lines - 1));
    requires \forall integer n_; 0 <= n_ < n_lines ==> te_fc_str(lines[n_]);
    requires \separated(dest, lines + (0 .. n_lines - 1));
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_string_set(dest); */
static void
build_script(te_string *dest, size_t n_lines, char **lines,
             unsigned int delay, bool use_stdout, bool newline)
{
    size_t i;

    /*@ loop invariant 0 <= i <= n_lines;
        loop invariant te_fc_string_init(dest);
        loop invariant i > 0 ==> te_fc_string_set(dest);
        loop assigns i, dest->ptr, dest->size, dest->len;
        loop variant n_lines - i; */
    for (i = 0; i < n_lines; i++)
    {
        if (delay > 0)
            te_string_append(dest, "sleep %u; ", delay);
        te_string_append(dest, "echo %s",
                         newline || i + 1 == n_lines ? "" : "-n ");
        te_string_append_shell_arg_as_is(dest, lines[i]);
        te_string_append(dest, "%s\n", use_stdout ? "" : " >&2");
    }
}

/*@ requires filter != \null;
    requires te_fc_string_init(&buffer->data) && \valid(buffer);
    requires \valid_read(expected + (0 .. n_expected - 1));
    requires \forall integer n_; 0 <= n_ < n_expected ==>
      te_fc_str(expected[n_]);
    requires \separated(buffer, expected + (0 .. n_expected - 1));
    assigns *buffer, te_fc_jump;
    ensures te_fc_string_init(&buffer->data); */
static void
check_matches(tapi_job_channel_t *filter, int timeout_ms,
              char **expected, size_t n_expected, tapi_job_buffer_t *buffer)
{
    size_t i;

    /*@ loop invariant 0 <= i <= n_expected;
        loop invariant te_fc_string_init(&buffer->data);
        loop assigns i, *buffer, te_fc_jump;
        loop variant n_expected - i; */
    for (i = 0; i < n_expected; i++)
    {
        tapi_job_simple_receive(TAPI_JOB_CHANNEL_SET(filter), timeout_ms,
                                buffer);
        if (buffer->eos)
        {
            /*@ assert defect: buffer->eos; */
            TEST_VERDICT("Not enough messages");
        }

        if (strcmp(expected[i], buffer->data.ptr) != 0)
        {
            /*@ assert defect: !te_fc_same_str(expected[i],
                                               buffer->data.ptr); */
            TEST_VERDICT("The %zu'th  matched string differs "
                         "from the expected one", i);
        }
        /*@ assert objective_match: !buffer->eos &&
              te_fc_same_str(expected[i], buffer->data.ptr); */
    }
    /*@ assert objective_all: i == n_expected; */
}

/*@ requires te_fc_factory_usable(factory);
    requires te_fc_str(script) && te_fc_str(regexp);
    requires \valid(job) && \valid(filter) && \separated(job, filter);
    requires \separated(job, filter, factory, &te_fc_jobs[te_fc_jobs_num]);
    requires *job == \null;
    requires te_fc_room(te_fc_jobs_num);
    assigns *job, *filter, te_fc_jobs_owed, te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *job == \null && te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *job == &te_fc_jobs[\old(te_fc_jobs_num)] && *filter != \null &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
static te_errno
create_job(tapi_job_factory_t *factory, const char *script,
           bool use_stdout, const char *regexp, unsigned int extract,
           tapi_job_t **job, tapi_job_channel_t **filter)
{
    tapi_job_channel_t *output_channel = NULL;
    tapi_job_simple_filter_t filter_desc[] = {
        {.use_stdout = use_stdout,
         .use_stderr = !use_stdout,
         .readable = true,
         .log_level = TE_LL_RING,
         .re = regexp,
         .extract = extract,
         .filter_var = filter,
        },
        {.use_stdout = false, .use_stderr = false},
    };
    tapi_job_simple_desc_t desc = {
        .program = "/bin/sh",
        .argv = (const char *[]){"sh", "-c", script, NULL},
        .job_loc = job,
        .stdout_loc = use_stdout ? &output_channel : NULL,
        .stderr_loc = use_stdout ? NULL : &output_channel,
        .filters = filter_desc,
    };

    return tapi_job_simple_create(factory, &desc);
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    tapi_job_factory_t *factory = NULL;
    char **filter_chunks = NULL;
    size_t n_filter_chunks;
    bool filter_newline;
    const char *filter_regexp;
    unsigned int filter_extract;
    char **filter_expected = NULL;
    size_t n_filter_expected;
    bool use_stdout;

    unsigned int delay;
    bool wait_before_receive;

    tapi_job_t *shell_job = NULL;
    tapi_job_channel_t *filter_handle = NULL;
    tapi_job_status_t status;
    te_string script = TE_STRING_INIT;
    int timeout_ms;
    tapi_job_buffer_t buffer = TAPI_JOB_BUFFER_INIT;

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_STRING_LIST_PARAM(filter_chunks, n_filter_chunks);
    TEST_GET_BOOL_PARAM(filter_newline);
    TEST_GET_STRING_PARAM(filter_regexp);
    TEST_GET_UINT_PARAM(filter_extract);
    TEST_GET_STRING_LIST_PARAM(filter_expected, n_filter_expected);
    TEST_GET_BOOL_PARAM(use_stdout);
    TEST_GET_UINT_PARAM(delay);
    TEST_GET_BOOL_PARAM(wait_before_receive);

    /*@ admit params: 0 < n_filter_chunks <= 1000 && delay <= 1000; */

    timeout_ms = TE_SEC2MS(delay * n_filter_chunks + 1);

    build_script(&script, n_filter_chunks, filter_chunks, delay,
                 use_stdout, filter_newline);

    TEST_STEP("Initialize factory");
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory));

    TEST_STEP("Create scripting job");
    CHECK_RC(create_job(factory, script.ptr, use_stdout, filter_regexp,
                        filter_extract, &shell_job, &filter_handle));
    /*@ assert created: shell_job != \null && te_fc_job_usable(shell_job) &&
          shell_job->te_fc_state == TE_FC_LIVE &&
          shell_job->te_fc_factory == factory &&
          factory->te_fc_state == TE_FC_LIVE && filter_handle != \null; */
    /*@ assert strings: te_fc_string_init(&script) &&
          te_fc_string_init(&buffer.data); */

    TEST_STEP("Start the job");
    CHECK_RC(tapi_job_start(shell_job));

    if (wait_before_receive)
    {
        TEST_STEP("Waiting for the job to complete");
        CHECK_RC(tapi_job_wait(shell_job, timeout_ms, &status));
    }

    TEST_STEP("Get the matching output");
    check_matches(filter_handle, wait_before_receive ? 0 : timeout_ms,
                  filter_expected, n_filter_expected, &buffer);

    if (!wait_before_receive)
    {
        TEST_STEP("Waiting for the job to complete");
        CHECK_RC(tapi_job_wait(shell_job, timeout_ms, &status));
    }

    tapi_job_simple_receive(TAPI_JOB_CHANNEL_SET(filter_handle), 0, &buffer);
    if (!buffer.eos)
    {
        /*@ assert defect: !buffer.eos; */
        TEST_VERDICT("Too many messages");
    }

    if (status.type != TAPI_JOB_STATUS_EXITED || status.value != 0)
    {
        /*@ assert defect: status.type != TAPI_JOB_STATUS_EXITED ||
              status.value != 0; */
        TEST_VERDICT("The script did not terminate correctly");
    }

    /*@ assert objective: buffer.eos &&
          status.type == TAPI_JOB_STATUS_EXITED && status.value == 0; */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(tapi_job_destroy(shell_job, -1));
    tapi_job_factory_destroy(factory);
    te_string_free(&buffer.data);
    te_string_free(&script);

    /* FIXME: there should be a more elegant way */
    if (filter_chunks != NULL)
        free(filter_chunks[0]);
    free(filter_chunks);
    if (filter_expected != NULL)
        free(filter_expected[0]);
    free(filter_expected);

    TEST_END;
}

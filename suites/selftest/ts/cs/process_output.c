/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check the output settings of a process
 *
 * Copyright (C) 2026 OKTET Labs Ltd. All rights reserved.
 */

/** @page process_output Log process output at a chosen level or to a file
 *
 * @objective Check that /agent/process/output sets the level the agent
 *            logs each stream of a process at, or turns the logging off,
 *            and that it writes a stream to a file on the agent.
 *
 * By default the agent logs stdout at RING and stderr at WARN and
 * writes no file. A file is emptied when the process is started by
 * setting its status, and appended to when autorestart restarts it.
 * A file that cannot be opened, or is not a regular file, fails the
 * start. The settings may be changed while the process runs and reach
 * it at its next start.
 *
 * @par Scenario:
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "process_output"

#include "te_config.h"

#include "tapi_test.h"
#include "conf_api.h"
#include "rcf_api.h"
#include "te_sleep.h"
#include "tapi_cfg_base.h"
#include "tapi_cfg_process.h"
#include "tapi_file.h"

/** Name of the process entry */
#define PS_NAME         "process_output"

/** Line the process prints to stdout */
#define OUT_MARKER      "process_output stdout marker"

/** Line the process prints to stderr */
#define ERR_MARKER      "process_output stderr marker"

/** Content written to a file before a start that must empty it */
#define STALE_CONTENTS  "stale\n"

/** Path that cannot be opened */
#define BAD_PATH        "/nonexistent-dir/x"

/** Directory, which cannot be opened for writing */
#define DIR_PATH        "/"

/** Path that can be opened for writing but is not a regular file */
#define DEV_PATH        "/dev/null"

/** Time the process is given to exit */
#define EXIT_TIMEOUT_MS     5000

/** Time the output is given to reach a file */
#define FILE_TIMEOUT_MS     5000

/** Interval between reads of a file while waiting for it */
#define FILE_POLL_MS        100

static const char *const ta = "Agt_A";

/* For proofs only: what was counted last, and how many checks succeeded */
//@ ghost unsigned int te_fc_counted;
//@ ghost int te_fc_checked;

/** Count the occurrences of a marker in a file contents */
/*@ requires valid_read_string(contents);
    requires valid_read_string(marker) && *marker != 0;
    assigns te_fc_counted;
    ensures \result == te_fc_counted; */
static unsigned int
count_markers(const char *contents, const char *marker)
{
    unsigned int count = 0;
    const char *p;

    /*@ loop invariant p == \null ||
          (valid_read_string(p) && strlen(p) >= strlen(marker));
        loop assigns p, count;
        loop variant p == \null ? 0 : strlen(p); */
    for (p = strstr(contents, marker); p != NULL; p = strstr(p + 1, marker))
        count++;

    //@ ghost te_fc_counted = count;
    return count;
}

/**
 * Wait until a file on the agent holds @p marker at least @p count
 * times, then return its contents. On timeout, the last contents read
 * are returned.
 */
/*@ requires te_fc_str(ta) && te_fc_str(path);
    requires valid_read_string(marker) && *marker != 0;
    assigns te_fc_counted, te_fc_jump;
    ensures te_fc_result_text(\result); */
static char *
wait_for_markers(const char *path, const char *marker, unsigned int count)
{
    unsigned int waited;
    char *contents;

    /*@ loop invariant waited <= FILE_TIMEOUT_MS && waited % FILE_POLL_MS == 0;
        loop assigns waited, contents, te_fc_counted, te_fc_jump;
        loop variant FILE_TIMEOUT_MS - waited; */
    for (waited = 0; ; waited += FILE_POLL_MS)
    {
        CHECK_RC(tapi_file_read_ta(ta, path, &contents));
        /*@ assert text: valid_read_string(contents); */
        if (count_markers(contents, marker) >= count ||
            waited >= FILE_TIMEOUT_MS)
            return contents;

        free(contents);
        te_motivated_msleep(FILE_POLL_MS, "Wait for the output to reach "
                            "the file");
    }
}

/**
 * Check that the file of a stream holds exactly the line one run of the
 * process printed to the stream, that is @p marker and a newline.
 */
/*@ requires te_fc_str(ta) && te_fc_str(stream) && te_fc_str(path);
    requires valid_read_string(marker) && *marker != 0;
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_counted, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_one_run(const char *stream, const char *path, const char *marker)
{
    char *contents = wait_for_markers(path, marker, 1);
    size_t len = strlen(marker);
    const char *const newline = "\n";

    /*@ assert text: valid_read_string(contents); */
    if (strncmp(contents, marker, len) != 0 ||
        strcmp(contents + len, newline) != 0)
    {
        /*@ assert defect: !te_fc_same_strn(contents, marker, len) ||
              !te_fc_same_str(contents + len, newline); */
        TEST_VERDICT("The %s file holds '%s' instead of exactly "
                     "the line the process printed", stream, contents);
    }

    /*@ assert objective_run: te_fc_same_strn(contents, marker, len) &&
          te_fc_same_str(contents + len, newline); */
    //@ ghost te_fc_checked++;
    free(contents);
}

/*@ requires te_fc_str(ta) && te_fc_str(stream) && te_fc_str(leaf);
    requires te_fc_str(expected);
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_string_node(const char *stream, const char *leaf, const char *expected)
{
    char *value = NULL;

    CHECK_RC(cfg_get_instance_string_fmt(&value,
                                         "/agent:%s/process:%s/output:%s/%s:",
                                         ta, PS_NAME, stream, leaf));
    if (strcmp(value, expected) != 0)
    {
        /*@ assert defect: !te_fc_same_str(value, expected); */
        TEST_VERDICT("output:%s/%s reads '%s' instead of '%s'",
                     stream, leaf, value, expected);
    }

    /*@ assert objective_node: te_fc_same_str(value, expected); */
    //@ ghost te_fc_checked++;
    free(value);
}

/*@ requires te_fc_str(ta) && te_fc_str(stream) && te_fc_str(leaf);
    requires te_fc_str(value);
    assigns te_fc_cfg_state; */
static te_errno
set_string_node(const char *stream, const char *leaf, const char *value)
{
    return cfg_set_instance_fmt(CFG_VAL(STRING, value),
                                "/agent:%s/process:%s/output:%s/%s:",
                                ta, PS_NAME, stream, leaf);
}

/*@ requires te_fc_str(ta);
    assigns te_fc_cfg_state, te_fc_jump; */
static void
run_once(void)
{
    CHECK_RC(tapi_cfg_ps_start(ta, PS_NAME));
    CHECK_RC(tapi_cfg_ps_wait(ta, PS_NAME, EXIT_TIMEOUT_MS, NULL));
}

/**
 * Check that the process does not start with its stdout file set to
 * @p path, that the start fails with @p expected and that the process
 * is not running then.
 */
/*@ requires te_fc_str(ta) && te_fc_str(path);
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_cfg_state, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_bad_file(const char *path, unsigned int expected)
{
    bool is_running;
    te_errno rc;

    CHECK_RC(set_string_node("stdout", "file", path));
    rc = tapi_cfg_ps_start(ta, PS_NAME);
    if (rc == 0)
    {
        /*@ assert defect: rc == 0; */
        TEST_VERDICT("The process started with stdout file '%s'", path);
    }
    if (TE_RC_GET_ERROR(rc) != expected)
    {
        /*@ assert defect: te_fc_error(rc) != expected; */
        TEST_VERDICT("The start with stdout file '%s' failed with %r "
                     "instead of %r", path, rc, expected);
    }
    RING("The start with stdout file '%s' failed as expected: %r",
         path, rc);

    CHECK_RC(tapi_cfg_ps_get_status(ta, PS_NAME, &is_running));
    if (is_running)
    {
        /*@ assert defect: is_running; */
        TEST_VERDICT("The process runs although its start failed");
    }
    //@ ghost te_fc_checked++;
}

/** Remove a file on the agent; a file that does not exist is fine */
/*@ requires te_fc_str(ta) && te_fc_str(path);
    assigns \nothing; */
static te_errno
remove_ta_file(const char *path)
{
    te_errno rc = rcf_ta_del_file(ta, 0, path);

    return TE_RC_GET_ERROR(rc) == TE_ENOENT ? 0 : rc;
}

int
main(int argc, char *argv[])
{
    const char *const out_marker = OUT_MARKER;
    const char *const err_marker = ERR_MARKER;
    te_string name = TE_STRING_INIT;
    char *out_path = NULL;
    char *out2_path = NULL;
    char *err_path = NULL;
    cfg_handle *streams = NULL;
    unsigned int n_streams = 0;
    bool ps_added = false;
    bool is_running;
    char *contents = NULL;
    const char *stale;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    /* With contents of all literals (-t) it is not proved in hours */
    /*@ admit literal: valid_read_string(out_marker) && *out_marker != 0; */
    /*@ admit literal_err: valid_read_string(err_marker) &&
          *err_marker != 0; */
    /*@ admit table: te_fc_str(ta); */

    tapi_file_make_name(&name);
    out_path = tapi_file_resolve_ta_pathname(NULL, ta,
                                             TAPI_CFG_BASE_TA_DIR_TMP,
                                             name.ptr);
    CHECK_NOT_NULL(out_path);
    te_string_append(&name, "_2");
    out2_path = tapi_file_resolve_ta_pathname(NULL, ta,
                                              TAPI_CFG_BASE_TA_DIR_TMP,
                                              name.ptr);
    CHECK_NOT_NULL(out2_path);
    te_string_reset(&name);
    tapi_file_make_name(&name);
    err_path = tapi_file_resolve_ta_pathname(NULL, ta,
                                             TAPI_CFG_BASE_TA_DIR_TMP,
                                             name.ptr);
    CHECK_NOT_NULL(err_path);

    TEST_STEP("Add a process printing a line to stdout and another one "
              "to stderr, check that the defaults read back as RING, WARN "
              "and no files, then run it once: the agent logs both lines");
    CHECK_RC(tapi_cfg_ps_add(ta, PS_NAME, "/bin/sh", false));
    ps_added = true;
    CHECK_RC(tapi_cfg_ps_add_arg(ta, PS_NAME, 1, "-c"));
    CHECK_RC(tapi_cfg_ps_add_arg(ta, PS_NAME, 2,
                                 "echo " OUT_MARKER "; echo " ERR_MARKER
                                 " >&2"));

    CHECK_RC(cfg_find_pattern_fmt(&n_streams, &streams,
                                  "/agent:%s/process:%s/output:*",
                                  ta, PS_NAME));
    if (n_streams != 2)
    {
        /*@ assert defect: n_streams != 2; */
        TEST_VERDICT("The process has %u output streams instead of 2",
                     n_streams);
    }

    check_string_node("stdout", "log_level", "RING");
    check_string_node("stderr", "log_level", "WARN");
    check_string_node("stdout", "file", "");
    check_string_node("stderr", "file", "");

    run_once();

    TEST_STEP("Write stdout to a file in the agent tmp dir and do not log "
              "it, run the process: the file holds the line it printed");
    CHECK_RC(tapi_file_create_ta(ta, out_path, "%s", STALE_CONTENTS));
    CHECK_RC(set_string_node("stdout", "file", out_path));
    CHECK_RC(set_string_node("stdout", "log_level", "none"));
    check_string_node("stdout", "file", out_path);
    check_string_node("stdout", "log_level", "none");

    run_once();
    check_one_run("stdout", out_path, out_marker);

    TEST_STEP("Run the process again: the file is emptied, not appended to");
    /*
     * The stale line is what would be left if the start appended: the
     * marker already in the file cannot tell, since it is the expected
     * content.
     */
    CHECK_RC(tapi_file_create_ta(ta, out_path, "%s", STALE_CONTENTS));
    run_once();
    check_one_run("stdout", out_path, out_marker);

    TEST_STEP("Write stderr to a file of its own, run the process: each "
              "file holds only the line printed to its stream");
    CHECK_RC(set_string_node("stderr", "file", err_path));
    check_string_node("stderr", "file", err_path);

    run_once();
    check_one_run("stderr", err_path, err_marker);
    check_one_run("stdout", out_path, out_marker);

    /* The later steps check stdout only */
    CHECK_RC(set_string_node("stderr", "file", ""));

    TEST_STEP("Set a file that cannot be opened, then a directory, then "
              "a device: each start fails and the process is not running; "
              "restore the file");
    check_bad_file(BAD_PATH, TE_ENOENT);
    check_bad_file(DIR_PATH, TE_EISDIR);
    check_bad_file(DEV_PATH, TE_EINVAL);
    CHECK_RC(set_string_node("stdout", "file", out_path));

    TEST_STEP("Set an unknown log level: TE_EINVAL, the value is kept");
    rc = set_string_node("stdout", "log_level", "bogus");
    if (TE_RC_GET_ERROR(rc) != TE_EINVAL)
    {
        /*@ assert defect: te_fc_error(rc) != TE_EINVAL; */
        TEST_VERDICT("Setting log level 'bogus' returned %r", rc);
    }
    /* Level names are case-sensitive */
    rc = set_string_node("stdout", "log_level", "ring");
    if (TE_RC_GET_ERROR(rc) != TE_EINVAL)
    {
        /*@ assert defect: te_fc_error(rc) != TE_EINVAL; */
        TEST_VERDICT("Setting log level 'ring' returned %r", rc);
    }
    check_string_node("stdout", "log_level", "none");

    TEST_STEP("Start the process with autorestart: the start empties the "
              "file, the restarts append to it");
    CHECK_RC(tapi_file_create_ta(ta, out_path, "%s", STALE_CONTENTS));
    CHECK_RC(tapi_cfg_ps_set_autorestart(ta, PS_NAME, 1));
    CHECK_RC(tapi_cfg_ps_start(ta, PS_NAME));

    contents = wait_for_markers(out_path, out_marker, 2);
    RING("The stdout file holds:\n%s", contents);
    /*@ assert text: valid_read_string(contents); */
    if (count_markers(contents, out_marker) < 2)
    {
        /*@ assert defect: te_fc_counted < 2; */
        TEST_VERDICT("The file does not grow across autorestarts");
    }
    stale = strstr(contents, STALE_CONTENTS);
    if (stale != NULL)
    {
        /*@ assert defect: stale != \null; */
        TEST_VERDICT("The start with autorestart did not empty the file");
    }
    free(contents);
    contents = NULL;

    TEST_STEP("Change the file while the process is running: the set is "
              "accepted and the next restart writes to the new file");
    CHECK_RC(tapi_cfg_ps_get_status(ta, PS_NAME, &is_running));
    if (!is_running)
    {
        /*@ assert defect: !is_running; */
        TEST_FAIL("The autorestarted process is reported as stopped");
    }
    /* Created here so that it can be read before the agent opens it */
    CHECK_RC(tapi_file_create_ta(ta, out2_path, "%s", ""));
    CHECK_RC(set_string_node("stdout", "file", out2_path));

    contents = wait_for_markers(out2_path, out_marker, 1);
    /*@ assert text: valid_read_string(contents); */
    if (count_markers(contents, out_marker) < 1)
    {
        /*@ assert defect: te_fc_counted < 1; */
        TEST_VERDICT("A restart after the file change did not write to "
                     "the new file");
    }
    free(contents);
    contents = NULL;

    CHECK_RC(tapi_cfg_ps_stop(ta, PS_NAME));

    TEST_STEP("Delete the process: its output files stay");
    CHECK_RC(tapi_cfg_ps_del(ta, PS_NAME));
    ps_added = false;

    CHECK_RC(tapi_file_read_ta(ta, out_path, &contents));
    /*@ assert text: valid_read_string(contents); */
    if (count_markers(contents, out_marker) < 2)
    {
        /*@ assert defect: te_fc_counted < 2; */
        TEST_VERDICT("The stdout file lost its contents with the process");
    }

    /* Every check counted succeeded, see check_*() */
    /*@ assert objective: te_fc_checked == 15 && n_streams == 2 &&
          stale == \null && te_fc_counted >= 2; */
    TEST_SUCCESS;

cleanup:
    free(contents);
    free(streams);

    if (ps_added)
        CLEANUP_CHECK_RC(tapi_cfg_ps_del(ta, PS_NAME));
    if (out_path != NULL)
        CLEANUP_CHECK_RC(remove_ta_file(out_path));
    if (out2_path != NULL)
        CLEANUP_CHECK_RC(remove_ta_file(out2_path));
    if (err_path != NULL)
        CLEANUP_CHECK_RC(remove_ta_file(err_path));

    free(out_path);
    free(out2_path);
    free(err_path);
    te_string_free(&name);

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

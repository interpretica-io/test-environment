/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check process autorestart support in Configurator
 *
 * Copyright (C) 2021-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page process-autorestart Create process with autorestart feature
 *
 * @objective Check that a process will be started with specified periodicity,
 *            check that a running process will not be harmed by autorestart
 *            subsystem
 *
 * Execute `date +%T` process with autorestart value set to 3 seconds so that
 * the process is restarted every 3 seconds and prints its output to a file.
 * Then stop the process, change the autorestart value to 2 seconds and start
 * the process over. The number of lines in the file tells how many times
 * the process was executed.
 *
 * Execute `ping -w 5 -i 5 localhost` (ping will exit in 5 seconds,
 * interval between sending packets is also 5 seconds) process which will run
 * for 5 seconds. Set autorestart value to 1 second and stop the process after
 * 3 seconds. The process must be started only once.
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "process_autorestart"

#include "te_config.h"
#include "tapi_test.h"
#include "tapi_cfg_base.h"
#include "tapi_cfg_process.h"
#include "tapi_file.h"
#include "rcf_api.h"

/* For proofs only: how many checks succeeded */
//@ ghost int te_fc_checked;

/** Count the occurrences of a marker in a file contents */
/*@ requires valid_read_string(contents);
    requires valid_read_string(marker) && *marker != 0;
    assigns \nothing; */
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

    return count;
}

/**
 * Check how many times a process was started according to the file with
 * its output.
 *
 * @param ta        Test agent.
 * @param path      Path to the file.
 * @param marker    What the process prints exactly once.
 * @param min       Minimum expected number of starts.
 * @param max       Maximum expected number of starts.
 */
/*@ requires te_fc_str(ta) && te_fc_str(path);
    requires valid_read_string(marker) && *marker != 0;
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_starts(const char *ta, const char *path, const char *marker,
             unsigned int min, unsigned int max)
{
    char *contents;
    unsigned int count;

    CHECK_RC(tapi_file_read_ta(ta, path, &contents));
    /*@ assert text: valid_read_string(contents); */
    count = count_markers(contents, marker);
    free(contents);

    RING("The process was started %u times, expected from %u to %u",
         count, min, max);
    if (count < min)
    {
        /*@ assert defect: count < min; */
        TEST_VERDICT("The process was started too few times");
    }
    if (count > max)
    {
        /*@ assert defect: count > max; */
        TEST_VERDICT("The process was started too many times");
    }
    /*@ assert objective_starts: min <= count <= max; */
    //@ ghost te_fc_checked++;
}

/** Create a process that prints to a file */
/*@ requires te_fc_str(ta) && te_fc_str(name) && te_fc_str(exe);
    requires te_fc_str(path);
    assigns te_fc_cfg_state, te_fc_jump; */
static void
add_process(const char *ta, const char *name, const char *exe,
            const char *path)
{
    CHECK_RC(tapi_cfg_ps_add(ta, name, exe, false));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(STRING, path),
                                  "/agent:%s/process:%s/output:stdout/file:",
                                  ta, name));
}

int
main(int argc, char *argv[])
{
    const char *ta = "Agt_A";
    const char *date_ps = "date_ps";
    const char *ping_ps = "ping_ps";
    /* The process prints one line each time */
    const char *newline = "\n";
    /* It is in the first line of the output only */
    const char *ping_marker = "PING ";
    te_string name = TE_STRING_INIT;
    char *path = NULL;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    /*@ admit literals: valid_read_string(newline) && *newline != 0 &&
          valid_read_string(ping_marker) && *ping_marker != 0; */

    tapi_file_make_name(&name);
    CHECK_NOT_NULL(path = tapi_file_resolve_ta_pathname(NULL, ta,
                                                TAPI_CFG_BASE_TA_DIR_TMP,
                                                name.ptr));

    TEST_STEP("Create the processes with arguments and options");
    add_process(ta, date_ps, "date", path);
    CHECK_RC(tapi_cfg_ps_add_arg(ta, date_ps, 1, "+%T"));

    add_process(ta, ping_ps, "ping", path);
    CHECK_RC(tapi_cfg_ps_add_opt(ta, ping_ps, "w", "5"));
    CHECK_RC(tapi_cfg_ps_add_opt(ta, ping_ps, "i", "5"));
    CHECK_RC(tapi_cfg_ps_add_arg(ta, ping_ps, 1, "localhost"));

    TEST_STEP("Set autorestart value for the date process to 3 seconds");
    CHECK_RC(tapi_cfg_ps_set_autorestart(ta, date_ps, 3));

    TEST_STEP("Start the date process");
    CHECK_RC(tapi_cfg_ps_start(ta, date_ps));

    VSLEEP(10, "Wait for the date process to be executed for several times by "
               "the autorestart subsystem");

    TEST_STEP("Stop the date process");
    CHECK_RC(tapi_cfg_ps_stop(ta, date_ps));
    check_starts(ta, path, newline, 3, 4);

    TEST_STEP("Change autorestart value for the date process to 2 seconds");
    CHECK_RC(tapi_cfg_ps_set_autorestart(ta, date_ps, 2));

    TEST_STEP("Start the date process again");
    CHECK_RC(tapi_cfg_ps_start(ta, date_ps));

    VSLEEP(5, "Wait for the date process to be executed for several times by "
              "the autorestart subsystem");

    TEST_STEP("Delete the date process");
    CHECK_RC(tapi_cfg_ps_del(ta, date_ps));
    check_starts(ta, path, newline, 2, 3);

    TEST_STEP("Set autorestart value for the ping process to 1 second");
    CHECK_RC(tapi_cfg_ps_set_autorestart(ta, ping_ps, 1));

    TEST_STEP("Start the ping process");
    CHECK_RC(tapi_cfg_ps_start(ta, ping_ps));

    VSLEEP(3, "Wait for the ping process to run for some time");

    TEST_STEP("Delete the ping process");
    CHECK_RC(tapi_cfg_ps_del(ta, ping_ps));
    check_starts(ta, path, ping_marker, 1, 1);

    /*@ assert objective: te_fc_checked == 3; */

    TEST_SUCCESS;

cleanup:
    if (path != NULL)
        CLEANUP_CHECK_RC(tapi_file_ta_unlink_fmt(ta, "%s", path));
    free(path);
    te_string_free(&name);
    TEST_END;
}

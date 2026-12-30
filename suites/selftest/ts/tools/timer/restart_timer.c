/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_timer.h functions
 *
 * Testing a timer restart functionality.
 */

/** @page timer-restart_timer Restarting timer test
 *
 * @objective Testing a timer restart functionality.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "timer/restart_timer"

#include "te_config.h"
#include "tapi_test.h"
#include "te_timer.h"

#define TIMEOUT_ORIGINAL_S  1
#define TIMEOUT_RESTART_S   3

#if TIMEOUT_ORIGINAL_S >= TIMEOUT_RESTART_S
#error "Test cannot work properly with such timers' timeouts"
#endif

int
main(int argc, char **argv)
{
    te_timer_t timer = TE_TIMER_INIT;

    TEST_START;

    TEST_STEP("Check that timer cannot restart before starting");
    rc = te_timer_restart(&timer, TIMEOUT_RESTART_S);
    if (TE_RC_GET_ERROR(rc) != TE_EINVAL)
    {
        /*@ assert defect: te_fc_error(rc) != TE_EINVAL; */
        TEST_VERDICT("Timer can unexpectedly restart before starting");
    }

    //@ ghost te_errno idle = rc;
    TEST_STEP("Start the timer");
    CHECK_RC(te_timer_start(&timer, TIMEOUT_ORIGINAL_S));

    TEST_STEP("Check that timer cannot start again until it expires");
    rc = te_timer_start(&timer, TIMEOUT_ORIGINAL_S);
    if (TE_RC_GET_ERROR(rc) != TE_EINPROGRESS)
    {
        /*@ assert defect: te_fc_error(rc) != TE_EINPROGRESS; */
        TEST_VERDICT("Timer can start again despite it is running");
    }

    //@ ghost te_errno running = rc;
    TEST_STEP("Check that timer can stop");
    rc = te_timer_stop(&timer);
    if (rc == 0)
        RING("Timer stopped");
    else
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Timer cannot stop");
    }

    TEST_STEP("Check that timer can start after stopping");
    rc = te_timer_start(&timer, TIMEOUT_ORIGINAL_S);
    if (rc != 0)
    {
        ERROR_ARTIFACT("Starting timer failed with error %r", rc);
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to start timer after stopping");
    }

    TEST_STEP("Check that timer can restart with new timeout");
    rc = te_timer_restart(&timer, TIMEOUT_RESTART_S);
    if (rc != 0)
    {
        ERROR_ARTIFACT("Restarting timer failed with error %r", rc);
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to restart timer with new timeout");
    }

    TEST_SUBSTEP("Wait until the timer expires");
    VSLEEP(TIMEOUT_ORIGINAL_S, "waiting for original (replaced) timeout");
    rc = te_timer_expired(&timer);
    if (rc != 0)
    {
        if (TE_RC_GET_ERROR(rc) == TE_ETIMEDOUT)
        {
            /*@ assert defect: te_fc_error(rc) == TE_ETIMEDOUT; */
            TEST_VERDICT("Timer expired too early. "
                         "Probably new timeout was not applied");
        }
        else
        {
            /*@ assert defect: rc != 0 && te_fc_error(rc) != TE_ETIMEDOUT; */
            TEST_VERDICT("Unexpected timer's status: %r", rc);
        }
    }

    //@ ghost te_errno early = rc;
    VSLEEP(TIMEOUT_RESTART_S - TIMEOUT_ORIGINAL_S + 1,
           "waiting until timer finishes");
    rc = te_timer_expired(&timer);
    if (rc == 0)
    {
        /*@ assert defect: rc == 0; */
        TEST_VERDICT("Timer did not expire on time");
    }
    else if (TE_RC_GET_ERROR(rc) != TE_ETIMEDOUT)
    {
        /*@ assert defect: rc != 0 && te_fc_error(rc) != TE_ETIMEDOUT; */
        TEST_VERDICT("Unexpected timer's status: %r", rc);
    }

    //@ ghost te_errno late = rc;
    TEST_STEP("Check that timer cannot start again after it expires");
    rc = te_timer_start(&timer, TIMEOUT_ORIGINAL_S);
    if (rc == 0)
    {
        /*@ assert defect: rc == 0; */
        TEST_VERDICT("Timer can unexpectedly start again after it expires");
    }
    else if (TE_RC_GET_ERROR(rc) != TE_EINPROGRESS)
    {
        ERROR_ARTIFACT("Starting timer failed with error %r", rc);
        /*@ assert defect: rc != 0 && te_fc_error(rc) != TE_EINPROGRESS; */
        TEST_VERDICT("Unexpected timer error");
    }

    //@ ghost te_errno again = rc;
    TEST_STEP("Check that timer can restart after it expires");
    rc = te_timer_restart(&timer, TIMEOUT_ORIGINAL_S);
    if (rc != 0)
    {
        ERROR_ARTIFACT("Starting timer failed with error %r", rc);
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to start timer again after it expires");
    }

    TEST_SUBSTEP("Wait until the timer expires");
    VSLEEP(TIMEOUT_ORIGINAL_S + 1, "waiting until timer finishes");
    rc = te_timer_expired(&timer);
    if (rc == 0)
    {
        /*@ assert defect: rc == 0; */
        TEST_VERDICT("Timer did not expire on time");
    }
    else if (TE_RC_GET_ERROR(rc) != TE_ETIMEDOUT)
    {
        /*@ assert defect: rc != 0 && te_fc_error(rc) != TE_ETIMEDOUT; */
        TEST_VERDICT("Unexpected timer's status: %r", rc);
    }

    /*@ assert objective_refused: te_fc_error(idle) == TE_EINVAL &&
          te_fc_error(running) == TE_EINPROGRESS &&
          te_fc_error(again) == TE_EINPROGRESS; */
    /*@ assert objective_expired: early == 0 &&
          te_fc_error(late) == TE_ETIMEDOUT &&
          te_fc_error(rc) == TE_ETIMEDOUT; */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(te_timer_stop(&timer));
    TEST_END;
}

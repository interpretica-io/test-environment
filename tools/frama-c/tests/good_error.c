/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: number of an error, a pause
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_error"

#include "te_config.h"

#include "tapi_test.h"
#include "conf_api.h"

int
main(int argc, char **argv)
{
    te_errno failure;

    TEST_START;

    failure = cfg_set_instance_fmt(CFG_VAL(INT32, 1), "/agent:Agt_A/no:");
    if (TE_RC_GET_ERROR(failure) != TE_ENOENT)
    {
        /*@ assert defect: te_fc_error(failure) != TE_ENOENT; */
        TEST_VERDICT("Wrong error %r", failure);
    }
    VSLEEP(1, "What is known has to stay known");

    /*@ assert objective: te_fc_error(failure) == TE_ENOENT; */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

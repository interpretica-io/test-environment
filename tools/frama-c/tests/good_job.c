/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: a correct test with a job
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_job"

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "rcf_rpc.h"
#include "te_string.h"

int
main(int argc, char **argv)
{
    const char *path = NULL;
    rcf_rpc_server *pco = NULL;
    tapi_job_factory_t *factory = NULL;
    tapi_job_t *job = NULL;
    tapi_job_channel_t *out[2] = {NULL, NULL};
    tapi_job_status_t status;
    te_string cmd = TE_STRING_INIT;

    TEST_START;
    TEST_GET_STRING_PARAM(path);

    TEST_STEP("Create a job");
    te_string_append(&cmd, "cat %s", path);
    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));
    CHECK_RC(tapi_job_factory_rpc_create(pco, &factory));
    CHECK_RC(tapi_job_create(factory, NULL, "/bin/sh",
                             (const char *[]){"sh", "-c", cmd.ptr, NULL},
                             NULL, &job));
    CHECK_RC(tapi_job_alloc_output_channels(job, 2, out));

    TEST_STEP("Run it");
    CHECK_RC(tapi_job_start(job));
    CHECK_RC(tapi_job_wait(job, 1000, &status));
    if (status.value != 0)
        TEST_VERDICT("The job failed");

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(tapi_job_destroy(job, -1));
    tapi_job_factory_destroy(factory);
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));
    te_string_free(&cmd);

    TEST_END;
}

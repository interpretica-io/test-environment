/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: a job from a simple description
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_job_simple"

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "rcf_rpc.h"
#include "te_string.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    tapi_job_factory_t *factory = NULL;
    tapi_job_t *job = NULL;
    tapi_job_channel_t *filter = NULL;
    te_string version = TE_STRING_INIT;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));
    CHECK_RC(tapi_job_factory_rpc_create(pco, &factory));
    CHECK_RC(tapi_job_simple_create(factory,
                 &(tapi_job_simple_desc_t){
                     .program = "/bin/tool",
                     .argv = (const char *[]){"tool", "--version", NULL},
                     .job_loc = &job,
                     .filters = TAPI_JOB_SIMPLE_FILTERS({
                         .use_stdout = true,
                         .readable = true,
                         .filter_var = &filter
                     }),
                 }));
    CHECK_RC(tapi_job_start(job));
    CHECK_RC(tapi_job_receive_single(filter, &version, 1000));

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(tapi_job_destroy(job, -1));
    tapi_job_factory_destroy(factory);
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));
    te_string_free(&version);

    TEST_END;
}

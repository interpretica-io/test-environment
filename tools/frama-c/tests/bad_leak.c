/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: an RPC server is not destroyed
 *
 * Expected failure: leaked_rpc_server
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_leak"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    int fd = -1;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));

    fd = rpc_getpid(pco);
    RING("PID is %d", fd);

    TEST_SUCCESS;

cleanup:
    RING("Nothing is released");

    TEST_END;
}

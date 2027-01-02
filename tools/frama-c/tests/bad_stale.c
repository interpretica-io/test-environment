/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: data read into a variable are new
 *
 * Expected failure: main_assert_stale
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_stale"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    int value = 1;
    int fd = -1;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));

    fd = rpc_open(pco, "/tmp/file", RPC_O_RDONLY, 0);
    rpc_read(pco, fd, &value, sizeof(value));
    /*@ assert stale: value == 1; */
    rpc_close(pco, fd);

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));

    TEST_END;
}

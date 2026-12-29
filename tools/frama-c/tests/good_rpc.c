/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: awaited and other errors of calls
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_rpc"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    int fd = -1;
    int value = 1;
    char buf[8];

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));

    RPC_AWAIT_ERROR(pco);
    fd = rpc_open(pco, "/tmp/file", RPC_O_RDWR, 0);
    if (fd < 0)
        TEST_VERDICT("open() failed");

    rpc_write(pco, fd, &value, sizeof(value));
    rpc_read(pco, fd, buf, sizeof(buf));
    rpc_close(pco, fd);

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));

    TEST_END;
}

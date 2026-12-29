/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: more is read than the buffer has
 *
 * Expected failure: te_fc_writable_requires_buffer_too_small
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_buffer"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    char buf[8];
    int fd = -1;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));

    fd = rpc_open(pco, "/tmp/file", RPC_O_RDONLY, 0);
    rpc_read(pco, fd, buf, sizeof(buf) + 1);
    rpc_close(pco, fd);

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));

    TEST_END;
}

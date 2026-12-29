/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: a pass without TEST_SUCCESS
 *
 * Expected failure: te_fc_test_end_requires_false_pass
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_result"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"
#include "te_bufs.h"
#include "tapi_mem.h"

#define SIZE 64

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    uint8_t *data = NULL;
    uint8_t *buf = NULL;
    int fd = -1;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));
    data = te_make_buf_by_len(SIZE);
    buf = tapi_calloc(1, SIZE * 2);

    fd = rpc_open(pco, "/tmp/file", RPC_O_RDONLY, 0);
    if (rpc_read(pco, fd, buf, SIZE * 2) != SIZE * 2)
        TEST_STOP;
    rpc_close(pco, fd);

    result = EXIT_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));
    free(data);
    free(buf);

    TEST_END;
}

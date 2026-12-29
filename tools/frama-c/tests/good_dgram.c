/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: datagrams and addresses
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_dgram"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_socket.h"
#include "tapi_rpc_unistd.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    struct sockaddr_storage from;
    socklen_t from_len = sizeof(from);
    int number = 0;
    int s = -1;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));

    s = rpc_socket(pco, RPC_PF_INET, RPC_SOCK_DGRAM, RPC_PROTO_DEF);
    rpc_getsockname(pco, s, SA(&from), &from_len);
    rpc_recvfrom(pco, s, &number, sizeof(number), 0, SA(&from), &from_len);
    rpc_close(pco, s);

    if (number != 5)
    {
        /*@ assert defect: number != 5; */
        TEST_VERDICT("The number is wrong");
    }

    /*@ assert objective: number == 5; */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));

    TEST_END;
}

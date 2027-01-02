/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Simple RPC test
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

#define TE_TEST_NAME    "rpctest"

#include "rpc_suite.h"

int
main(int argc, char **argv)
{
    char ta[32];
    size_t len = sizeof(ta);

    rcf_rpc_server *srv1 = NULL, *srv2 = NULL, *srv3 = NULL;

    int s1, s2, s3;

    TEST_START;

    if ((rc = rcf_get_ta_list(ta, &len)) != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_FAIL("rcf_get_ta_list() failed: %r", rc);
    }

    if ((rc = rcf_rpc_server_create(ta, "Main", &srv1)) != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_FAIL("Cannot create server %r", rc);
    }

    if ((rc = rcf_rpc_server_fork(srv1, "Forked", &srv2)) != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_FAIL("Cannot fork server %r", rc);
    }

    if ((rc = rcf_rpc_server_thread_create(srv2, "Thread", &srv3)) != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_FAIL("Cannot create threadserver %r", rc);
    }

    s1 = rpc_socket(srv1, RPC_PF_INET, RPC_SOCK_DGRAM, RPC_IPPROTO_UDP);

    s2 = rpc_socket(srv2, RPC_PF_INET, RPC_SOCK_DGRAM, RPC_IPPROTO_UDP);

    s3 = rpc_socket(srv3, RPC_PF_INET, RPC_SOCK_DGRAM, RPC_IPPROTO_UDP);

    rpc_close(srv1, s1);
    rpc_close(srv2, s2);
    rpc_close(srv3, s3);

    /*@ assert objective: s1 >= 0 && s2 >= 0 && s3 >= 0 &&
          srv1 != srv2 && srv2 != srv3 && srv1 != srv3; */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(srv3));

    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(srv2));

    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(srv1));

    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: a function and a loop with contracts
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_helper"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"

#define N_FILES 4

/*@ requires te_fc_rpcs_live(rpcs);
    requires te_fc_rpcs_strict(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures te_fc_rpcs_strict(rpcs); */
static void
open_and_close(rcf_rpc_server *rpcs)
{
    int fd = rpc_open(rpcs, "/tmp/file", RPC_O_RDONLY, 0);

    rpc_close(rpcs, fd);
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    int i;

    TEST_START;

    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));

    /*@ loop invariant 0 <= i <= N_FILES;
        loop invariant te_fc_rpcs_strict(pco);
        loop assigns i, pco->_errno, pco->err_jump, pco->iut_err_jump,
                     te_fc_jump;
        loop variant N_FILES - i; */
    for (i = 0; i < N_FILES; i++)
        open_and_close(pco);

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));

    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI NPtcp test
 *
 * Check TAPI NPtcp
 *
 * Copyright (C) 2020-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page tapi-tool-nptcp-np_with_kill Run NPtcp and send SIGKILL to receiver
 *
 * @objective Check tapi_nptcp_kill
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "nptcp/np_with_kill"

#include "netpipe.h"

/** How long to wait for termination of the killed receiver, in seconds */
#define KILL_TIMEOUT 5

int
main(int argc, char **argv)
{
    te_errno rc_;

    rcf_rpc_server *pco_iut = NULL;
    rcf_rpc_server *pco_tst = NULL;

    const struct sockaddr *iut_addr = NULL;

    tapi_job_factory_t *factory_receiver = NULL;
    tapi_job_factory_t *factory_transmitter = NULL;

    tapi_nptcp_app *app = NULL;

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_PCO(pco_tst);
    TEST_GET_ADDR(pco_iut, iut_addr);

    TEST_STEP("Initialize tapi_job_factory on pco_iut");
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory_receiver));
    TEST_STEP("Initialize tapi_job_factory on pco_tst");
    CHECK_RC(tapi_job_factory_rpc_create(pco_tst, &factory_transmitter));

    create_nptcp(iut_addr, factory_receiver, factory_transmitter, &app);

    TEST_STEP("Start NPtcp");
    CHECK_RC(tapi_nptcp_start(app));

    TEST_STEP("Send SIGKILL to NPtcp on pco_iut");
    rc_ = tapi_nptcp_kill_receiver(app, 9);
    if (rc_ != 0)
    {
        /*@ assert defect: rc_ != 0; */
        TEST_VERDICT("Failed to kill NPtcp on pco_iut");
    }
    TEST_SUBSTEP("NPtcp was killed successfully");

    TEST_STEP("Check that NPtcp on pco_iut is terminated by the signal");
    rc_ = tapi_nptcp_wait_receiver(app, TE_SEC2MS(KILL_TIMEOUT));
    if (TE_RC_GET_ERROR(rc_) != TE_ESHCMD)
    {
        /*@ assert defect: te_fc_error(rc_) != TE_ESHCMD; */
        TEST_VERDICT("NPtcp on pco_iut is not terminated by the signal: %r",
                     rc_);
    }

    /*@ assert objective: te_fc_error(rc_) == TE_ESHCMD; */
    TEST_SUCCESS;

cleanup:
    /*@ assert nth:
          te_fc_factory_nth(factory_receiver, 0) &&
          te_fc_factory_nth(factory_transmitter, 1); */
    /*@ assert owned:
          (factory_receiver == \null ||
           te_fc_factories_live(factory_receiver)) &&
          (factory_transmitter == \null ||
           te_fc_factories_live(factory_transmitter)) &&
          (factory_receiver == \null ||
           factory_receiver != factory_transmitter) &&
          te_fc_factories_owed == (factory_receiver == \null ? 0 : 1) +
            (factory_transmitter == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_nptcp_destroy(app));

    tapi_job_factory_destroy(factory_receiver);
    /*@ assert owned_left:
          (factory_transmitter == \null ||
           te_fc_factories_live(factory_transmitter)) &&
          te_fc_factories_owed == (factory_transmitter == \null ? 0 : 1); */
    tapi_job_factory_destroy(factory_transmitter);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */

    TEST_END;
}

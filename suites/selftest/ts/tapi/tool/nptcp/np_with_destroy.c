/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI NPtcp test
 *
 * Check TAPI NPtcp
 *
 * Copyright (C) 2020-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page tapi-tool-nptcp-np_with_destroy Run NPtcp and destroy it
 *
 * @objective Check tapi_nptcp_destroy
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "nptcp/np_with_destroy"

#include "netpipe.h"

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

    TEST_STEP("Destroy NPtcp");
    rc_ = tapi_nptcp_destroy(app);
    /* Jobs are destroyed even if it fails */
    app = NULL;
    if (rc_ != 0)
    {
        /*@ assert defect: rc_ != 0; */
        TEST_VERDICT("Failed to destroy NPtcp");
    }
    TEST_SUBSTEP("NPtcp was destroyed successfully");

    /*@ assert objective: rc_ == 0 && app == \null; */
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

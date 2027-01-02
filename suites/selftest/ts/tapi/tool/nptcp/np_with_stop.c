/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI NPtcp test
 *
 * Check TAPI NPtcp
 *
 * Copyright (C) 2020-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page tapi-tool-nptcp-np_with_stop Run NPtcp, stop it, and run again
 *
 * @objective Check tapi_nptcp_stop and tapi_nptcp_start after stop
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "nptcp/np_with_stop"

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
    te_vec report = TE_VEC_INIT(tapi_nptcp_report_entry);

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

    TEST_STEP("Wait for 15 seconds");
    rc_ = tapi_nptcp_wait(app, TE_SEC2MS(15));
    if (rc_ != 0 && TE_RC_GET_ERROR(rc_) != TE_EINPROGRESS)
    {
        /*@ assert defect: rc_ != 0 && te_fc_error(rc_) != TE_EINPROGRESS; */
        TEST_FAIL("Failed to wait for NPtcp");
    }

    TEST_STEP("Stop NPtcp");
    rc_ = tapi_nptcp_stop(app);
    if (rc_ != 0)
    {
        /*@ assert defect: rc_ != 0; */
        TEST_VERDICT("Failed to stop NPtcp");
    }
    TEST_SUBSTEP("NPtcp is stopped successfully");

    TEST_STEP("Get report");
    CHECK_RC(tapi_nptcp_get_report(app, &report));

    log_report(&report);
    te_vec_free(&report);

    TEST_STEP("Start NPtcp after stop");
    rc_ = tapi_nptcp_start(app);
    if (rc_ != 0)
    {
        /*@ assert defect: rc_ != 0; */
        TEST_VERDICT("Failed to start NPtcp after it was stopped");
    }
    TEST_SUBSTEP("NPtcp was started after stop successfully");

    TEST_STEP("Wait for NPtcp completion again");
    CHECK_RC(tapi_nptcp_wait(app, TE_SEC2MS(120)));

    TEST_STEP("Get report");
    CHECK_RC(tapi_nptcp_get_report(app, &report));

    log_report(&report);

    if (te_vec_size(&report) == 0)
    {
        /*@ assert defect: report.data.len < report.element_size; */
        TEST_VERDICT("The report is empty after NPtcp was started again");
    }

    /*@ assert objective: rc_ == 0 && report.data.len > 0; */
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
    te_vec_free(&report);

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

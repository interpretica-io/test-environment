/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI TRex with wrk test
 *
 * Demonstrate the usage of TAPI TRex with wrk tool.
 */

#define TE_TEST_NAME "trex_wrk"

#include "trex.h"
#include "tapi_wrk.h"
#include "tapi_trex.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_sockaddr.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_cfg.h"

#include "te_file.h"

/** Driver name for DPDK port bounding. */
#define TE_TREX_PCI_DRIVER "uio_pci_generic"

/* Path to wrk exec. */
const char *wrk_path = "wrk";

/** Options of TRex */
static tapi_trex_opt trex_opt;
/** Report of TRex */
static tapi_trex_report trex_report;
/** ASTF template */
static char astf_template[RCF_RPC_MAX_BUF];
/** Options of wrk */
static tapi_wrk_opt wrk_opt;

/**
 * Get paths from the environment of the test and read the ASTF template.
 * The test is skipped if there is no TRex.
 */
/*@ requires te_fc_jump == 0;
    assigns te_fc_jump, trex_opt.trex_exec, astf_template[0 .. RCF_RPC_MAX_BUF - 1];
    ensures te_fc_jump == 0 && te_fc_str(trex_opt.trex_exec);
    ensures te_fc_str(&astf_template[0]); */
static void
read_environment(void)
{
    const char *astf_template_path;

    trex_opt.trex_exec = getenv("TE_TREX_EXEC");
    if (te_str_is_null_or_empty(trex_opt.trex_exec))
        TEST_SKIP("Path to TRex exec is not specified in environment");

    astf_template_path = getenv("TE_TREX_ASTF_TEMPLATE_PATH");
    if (te_str_is_null_or_empty(astf_template_path))
    {
        /*@ assert defect: astf_template_path == \null ||
              astf_template_path[0] == '\0'; */
        TEST_FAIL("Path to TRex ASTF template is not specified in environment");
    }

    CHECK_RC(te_file_read_text(astf_template_path, astf_template,
                               sizeof(astf_template)));
}

/** Check that there was traffic in both directions. */
/*@ requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0;
    ensures trex_report.tx_pkts > 0 && trex_report.rx_pkts > 0; */
static void
check_report(void)
{
    if (trex_report.tx_pkts == 0 || trex_report.rx_pkts == 0)
    {
        /*@ assert defect:
              trex_report.tx_pkts == 0 || trex_report.rx_pkts == 0; */
        TEST_VERDICT("TRex %s no packets",
                     trex_report.tx_pkts == 0 ? "sent" : "received");
    }
}

/**
 * Run both applications and get the report of TRex.
 *
 * @param trex_app      TRex.
 * @param wrk_app       wrk.
 */
/*@ requires te_fc_trex_usable(trex_app) && te_fc_wrk_usable(wrk_app);
    requires te_fc_jump == 0;
    assigns te_fc_jump, trex_report;
    ensures te_fc_jump == 0; */
static void
run_traffic(tapi_trex_app *trex_app, tapi_wrk_app *wrk_app)
{
    TEST_STEP("Start TRex and wrk instances");

    TEST_SUBSTEP("Start TRex instance on tst");
    CHECK_RC(tapi_trex_start(trex_app));

    TEST_SUBSTEP("Start wrk instance on iut");
    CHECK_RC(tapi_wrk_start(wrk_app));

    TEST_STEP("Wait for TRex and wrk instances to finish");

    TEST_STEP("Wait for wrk instance completion");
    CHECK_RC(tapi_wrk_wait(wrk_app, -1));

    TEST_STEP("Wait for TRex instance completion");
    CHECK_RC(tapi_trex_wait(trex_app, -1));

    TEST_STEP("Stop TRex instance on tst");
    CHECK_RC(tapi_trex_stop(trex_app));

    TEST_STEP("Get TRex report on tst");
    CHECK_RC(tapi_trex_get_report(trex_app, &trex_report));
    CHECK_RC(tapi_trex_report_mi_log(&trex_report));
}

/**
 * Make the URL of a server.
 *
 * @param addr      Address of the server.
 *
 * @return URL, should be freed.
 */
/*@ requires \valid_read(addr) && te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0 && te_fc_result_str(\result); */
static char *
make_url(const struct sockaddr *addr)
{
    char *ip;
    char *url;

    CHECK_NOT_NULL(ip = te_ip2str(addr));
    url = te_string_fmt("http://%s:80", ip);
    free(ip);

    return url;
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    rcf_rpc_server *pco_tst = NULL;

    tapi_job_factory_t *factory_iut = NULL;
    tapi_job_factory_t *factory_tst = NULL;

    tapi_trex_app *trex_app = NULL;

    tapi_wrk_app *wrk_app = NULL;

    const struct sockaddr *iut_addr = NULL;
    const struct sockaddr *tst_addr = NULL;

    const struct if_nameindex *tst_if = NULL;

    char *trex_host = NULL;

    double trex_duration;
    unsigned wrk_connections;

    TEST_START;

    trex_opt = tapi_trex_default_opt;
    trex_report = (tapi_trex_report){ 0 };
    wrk_opt = tapi_wrk_default_opt;

    TEST_STEP("Get parameters from environment");

    TEST_GET_PCO(pco_iut);
    TEST_GET_PCO(pco_tst);

    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_ADDR(pco_tst, tst_addr);

    TEST_GET_IF(tst_if);

    TEST_GET_DOUBLE_PARAM(trex_duration);
    TEST_GET_UINT_PARAM(wrk_connections);
    /*@ admit params: 2 < trex_duration < 100000; */

    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory_iut));
    CHECK_RC(tapi_job_factory_rpc_create(pco_tst, &factory_tst));

    TEST_STEP("Configure TRex and wrk instances");

    TEST_SUBSTEP("Initialize TRex instances params on tst");

    read_environment();

    trex_opt.driver = TE_TREX_PCI_DRIVER;
    trex_opt.astf_template = astf_template;
    trex_opt.force_close_at_end = true;
    trex_opt.no_monitors = true;
    trex_opt.astf_server_only = true;
    trex_opt.lro_disable = true;
    trex_opt.duration = TAPI_JOB_OPT_DOUBLE_VAL(trex_duration);

    trex_opt.servers = TAPI_TREX_SERVERS(
        TAPI_TREX_SERVER(
            .common.interface = TAPI_TREX_PCI_BY_IFACE(pco_tst->ta,
                                                       tst_if->if_name),
            .common.ip = tst_addr,
            .common.gw = iut_addr,
            .common.ip_range_beg = tst_addr,
            .common.ip_range_end = tst_addr,
            .common.payload = "HTTP/1.1 200 OK\r\n"
                    "Content-Type: text/html\r\nConnection: keep-alive\r\n"
                    "Content-Length: 18\r\n\r\n<html>Hello</html>"
        )
    );

    trex_host = make_url(tst_addr);

    TEST_SUBSTEP("Initialize wrk params on iut");
    wrk_opt.duration_s = trex_duration - 2;
    wrk_opt.connections = wrk_connections;
    wrk_opt.host = trex_host;

    TEST_STEP("Create TRex and wrk instances");

    TEST_SUBSTEP("Create TRex instance on tst");
    CHECK_RC(tapi_trex_create(factory_tst, &trex_opt, &trex_app));

    TEST_SUBSTEP("Create wrk instance on iut");
    CHECK_RC(tapi_wrk_create(factory_iut, &wrk_opt, &wrk_app));

    run_traffic(trex_app, wrk_app);

    TEST_STEP("Check that there was traffic in both directions");
    check_report();

    /*@ assert objective:
          trex_report.tx_pkts > 0 && trex_report.rx_pkts > 0; */
    TEST_SUCCESS;

cleanup:
    /*@ assert trex_nth: te_fc_app_nth(trex_app, 0); */
    /*@ assert wrk_nth: te_fc_app_nth(wrk_app, 1); */
    /*@ assert wrk_usable: wrk_app == \null || te_fc_wrk_usable(wrk_app); */
    /*@ assert trex_usable:
          trex_app == \null || te_fc_trex_usable(trex_app); */
    /*@ assert apps_differ: wrk_app == \null || trex_app == \null ||
          wrk_app->job != trex_app->job; */
    /*@ assert apps: te_fc_jobs_owed ==
          (wrk_app == \null ? 0 : 1) + (trex_app == \null ? 0 : 1); */
    /*@ assert nth:
          te_fc_factory_nth(factory_iut, 0) &&
          te_fc_factory_nth(factory_tst, 1); */
    /*@ assert owned_iut_live:
          factory_iut == \null || te_fc_factories_live(factory_iut); */
    /*@ assert owned_tst_live:
          factory_tst == \null || te_fc_factories_live(factory_tst); */
    /*@ assert owned_differ:
          factory_iut == \null || factory_iut != factory_tst; */
    /*@ assert owned: te_fc_factories_owed ==
          (factory_iut == \null ? 0 : 1) +
          (factory_tst == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_wrk_destroy(wrk_app));
    /*@ assert trex_left:
          trex_app == \null || te_fc_trex_usable(trex_app); */
    /*@ assert app_left: te_fc_jobs_owed == (trex_app == \null ? 0 : 1); */
    if (trex_app != NULL)
    {
        CLEANUP_CHECK_RC(tapi_trex_destroy(pco_tst->ta, trex_app,
                                           &trex_opt));
    }
    CLEANUP_CHECK_RC(tapi_trex_destroy_report(&trex_report));

    /* Applications are not factories, so nothing is changed above */
    /*@ assert still_iut_live:
          factory_iut == \null || te_fc_factories_live(factory_iut); */
    /*@ assert still_tst_live:
          factory_tst == \null || te_fc_factories_live(factory_tst); */
    tapi_job_factory_destroy(factory_tst);
    /*@ assert owned_left:
          (factory_iut == \null || te_fc_factories_live(factory_iut)) &&
          te_fc_factories_owed == (factory_iut == \null ? 0 : 1); */
    tapi_job_factory_destroy(factory_iut);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */

    free(trex_host);

    TEST_END;
}

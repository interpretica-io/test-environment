/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI TRex with Nginx test
 *
 * Demonstrate the usage of TAPI TRex with Nginx server.
 */

#define TE_TEST_NAME "trex_nginx"

#include "trex.h"
#include "tapi_trex.h"
#include "tapi_cfg_nginx.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_sockaddr.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_cfg.h"

#include "te_file.h"

#define NGINX_NAME "webserver"
#define SRV_NAME "dflt"
#define LISTEN_NAME "1"

/** Driver name for DPDK port bounding. */
#define TE_TREX_PCI_DRIVER "uio_pci_generic"

/* Path to nginx exec. */
const char *nginx_path = "nginx";

/** Options of TRex */
static tapi_trex_opt trex_opt;
/** Report of TRex */
static tapi_trex_report trex_report;
/** ASTF template */
static char astf_template[RCF_RPC_MAX_BUF];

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
 * Add an HTTP server to nginx.
 *
 * @param ta        Test Agent.
 * @param port_num  Port to listen at.
 */
/*@ requires te_fc_str(ta) && te_fc_jump == 0;
    assigns te_fc_jump, te_fc_cfg_state;
    ensures te_fc_jump == 0; */
static void
configure_nginx(const char *ta, unsigned int port_num)
{
    char *port = NULL;

    TEST_SUBSTEP("Add nginx HTTP server on iut");
    CHECK_RC(tapi_cfg_nginx_http_server_add(ta, NGINX_NAME, SRV_NAME));

    TEST_SUBSTEP("Add nginx listening entry on iut");
    port = te_string_fmt("%u", port_num);
    CHECK_RC(tapi_cfg_nginx_http_listen_entry_add(ta, NGINX_NAME,
                                                  SRV_NAME, LISTEN_NAME,
                                                  port));
    free(port);
}

/**
 * Run both applications and get the report of TRex.
 *
 * @param ta            Test Agent with nginx.
 * @param trex_app      TRex.
 */
/*@ requires te_fc_str(ta) && te_fc_trex_usable(trex_app);
    requires te_fc_jump == 0;
    assigns te_fc_jump, te_fc_cfg_state, trex_report;
    ensures te_fc_jump == 0; */
static void
run_traffic(const char *ta, tapi_trex_app *trex_app)
{
    TEST_STEP("Start TRex and nginx instances");

    TEST_SUBSTEP("Start nginx instance on iut");
    CHECK_RC(tapi_cfg_nginx_enable(ta, NGINX_NAME));

    TEST_SUBSTEP("Start TRex instance on tst");
    CHECK_RC(tapi_trex_start(trex_app));

    TEST_STEP("Wait for TRex and nginx apps to finish");

    TEST_STEP("Wait for TRex instance completion");
    CHECK_RC(tapi_trex_wait(trex_app, -1));

    TEST_STEP("Stop TRex and nginx instances");

    TEST_SUBSTEP("Stop TRex instance on tst");
    CHECK_RC(tapi_trex_stop(trex_app));

    TEST_SUBSTEP("Stop nginx instance on iut");
    CHECK_RC(tapi_cfg_nginx_disable(ta, NGINX_NAME));

    TEST_STEP("Get TRex instance report on tst");
    CHECK_RC(tapi_trex_get_report(trex_app, &trex_report));
    CHECK_RC(tapi_trex_report_mi_log(&trex_report));
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    rcf_rpc_server *pco_tst = NULL;

    tapi_job_factory_t *factory_iut = NULL;
    tapi_job_factory_t *factory_tst = NULL;

    tapi_trex_app *trex_app = NULL;

    const struct sockaddr *iut_addr;
    const struct sockaddr *tst_addr;

    const struct if_nameindex *tst_if = NULL;

    double trex_duration;
    double trex_multiplier;

    unsigned nginx_port;
    bool nginx_added = false;

    TEST_START;

    trex_opt = tapi_trex_default_opt;
    trex_report = (tapi_trex_report){ 0 };

    TEST_STEP("Get parameters from environment");

    TEST_GET_PCO(pco_iut);
    TEST_GET_PCO(pco_tst);

    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_ADDR(pco_tst, tst_addr);

    TEST_GET_IF(tst_if);

    TEST_GET_UINT_PARAM(nginx_port);
    TEST_GET_DOUBLE_PARAM(trex_duration);
    TEST_GET_DOUBLE_PARAM(trex_multiplier);

    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory_iut));
    CHECK_RC(tapi_job_factory_rpc_create(pco_tst, &factory_tst));

    TEST_STEP("Configure nginx and TRex instances");

    TEST_SUBSTEP("Initialize TRex params on tst");

    read_environment();

    trex_opt.driver = TE_TREX_PCI_DRIVER;
    trex_opt.astf_template = astf_template;
    trex_opt.lro_disable = true;
    trex_opt.no_monitors = true;
    trex_opt.duration = TAPI_JOB_OPT_DOUBLE_VAL(trex_duration);
    trex_opt.rate_multiplier = TAPI_JOB_OPT_DOUBLE_VAL(trex_multiplier);

    trex_opt.clients = TAPI_TREX_CLIENTS(
        TAPI_TREX_CLIENT(
            .common.interface = TAPI_TREX_PCI_BY_IFACE(pco_tst->ta,
                                                       tst_if->if_name),
            .common.ip = tst_addr,
            .common.gw = iut_addr,
            .common.ip_range_beg = tst_addr,
            .common.ip_range_end = tst_addr,
            .common.port = TAPI_JOB_OPT_UINT_VAL(nginx_port),
            .common.payload = "GET /3384 HTTP/1.1\r\nHo"
        )
    );

    trex_opt.servers = TAPI_TREX_SERVERS(
        TAPI_TREX_SERVER(
            .common.ip = tst_addr,
            .common.gw = iut_addr,
            .common.ip_range_beg = iut_addr,
            .common.ip_range_end = iut_addr,
            .common.port = TAPI_JOB_OPT_UINT_VAL(nginx_port)
        )
    );

    TEST_STEP("Create TRex and nginx instances");

    TEST_SUBSTEP("Add nginx instance on iut");
    CHECK_RC(tapi_cfg_nginx_add(pco_iut->ta, NGINX_NAME));
    nginx_added = true;

    configure_nginx(pco_iut->ta, nginx_port);

    TEST_SUBSTEP("Create TRex instance on tst");
    CHECK_RC(tapi_trex_create(factory_tst, &trex_opt, &trex_app));

    run_traffic(pco_iut->ta, trex_app);

    TEST_STEP("Check that there was traffic in both directions");
    check_report();

    /*@ assert objective:
          trex_report.tx_pkts > 0 && trex_report.rx_pkts > 0; */
    TEST_SUCCESS;

cleanup:
    /*@ assert apps:
          (trex_app == \null || te_fc_trex_usable(trex_app)) &&
          te_fc_jobs_owed == (trex_app == \null ? 0 : 1); */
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
    if (nginx_added)
        CLEANUP_CHECK_RC(tapi_cfg_nginx_del(pco_iut->ta, NGINX_NAME));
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
    tapi_job_factory_destroy(factory_iut);
    /*@ assert owned_left:
          (factory_tst == \null || te_fc_factories_live(factory_tst)) &&
          te_fc_factories_owed == (factory_tst == \null ? 0 : 1); */
    tapi_job_factory_destroy(factory_tst);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */

    TEST_END;
}

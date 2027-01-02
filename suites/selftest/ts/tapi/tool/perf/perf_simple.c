/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI network performance test
 *
 * Demonstrate the usage of TAPI perf tool.
 */

#define TE_TEST_NAME "perf_simple"

#include "perf.h"
#include "tapi_performance.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_sockaddr.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_cfg.h"

#include "te_file.h"
#include "te_units.h"

#define PROTO_TYPE_MAPPING_LIST \
    { "TCP", (int)RPC_IPPROTO_TCP }, \
    { "UDP", (int)RPC_IPPROTO_UDP }

#define TEST_GET_PROTO_TYPE_PARAM(var_name_) \
    TEST_GET_ENUM_PARAM(var_name_, PROTO_TYPE_MAPPING_LIST)

#define BANDWIDTH_MAX_MBITS 1000

/** Options of the tool */
static tapi_perf_opts perf_opts;
/** Report of the server */
static tapi_perf_report perf_server_report;
/** Report of the client */
static tapi_perf_report perf_client_report;

/**
 * Fill in options of the tool.
 *
 * @param addr          Address of the server.
 * @param proto         Protocol.
 * @param stream_n      Number of streams.
 * @param duration_s    Duration, in seconds.
 */
/*@ requires \valid_read(addr) && stream_n > 0;
    requires te_fc_jump == 0;
    assigns te_fc_jump, perf_opts;
    ensures te_fc_jump == 0; */
static void
fill_opts(const struct sockaddr *addr, unsigned int proto,
          unsigned int stream_n, unsigned int duration_s)
{
    const void *netaddr;
    const char *ip;

    tapi_perf_opts_init(&perf_opts);

    CHECK_NOT_NULL(netaddr = te_sockaddr_get_netaddr(addr));
    CHECK_NOT_NULL(ip = te_sockaddr_netaddr_to_string(AF_INET, netaddr));
    perf_opts.host = TE_STRDUP(ip);
    perf_opts.protocol = proto;
    perf_opts.port = te_sockaddr_get_port(addr);
    perf_opts.streams = stream_n;
    perf_opts.bandwidth_bits = TE_UNITS_DEC_M2U(BANDWIDTH_MAX_MBITS) /
                               perf_opts.streams;
    perf_opts.duration_sec = duration_s;
    perf_opts.interval_sec = perf_opts.duration_sec;
}

/**
 * Run the tool and get reports.
 *
 * @param server        Server.
 * @param client        Client.
 */
/*@ requires not_released: te_fc_perf_usable(server);
    requires not_released_too: te_fc_perf_usable(client);
    requires te_fc_jump == 0;
    assigns te_fc_jump, perf_server_report, perf_client_report;
    ensures te_fc_jump == 0; */
static void
run_perf(tapi_perf_server *server, tapi_perf_client *client)
{
    CHECK_RC(tapi_perf_server_start(server));
    CHECK_RC(tapi_perf_client_start(client));
    CHECK_RC(tapi_perf_client_wait(client, TAPI_PERF_TIMEOUT_DEFAULT));

    VSLEEP(1, "ensure perf server has printed its report");

    CHECK_RC(tapi_perf_client_get_dump_check_report(client, "client",
                                                    &perf_client_report));
    CHECK_RC(tapi_perf_server_get_dump_check_report(server, "server",
                                                    &perf_server_report));

    CHECK_RC(tapi_perf_client_report_mi_log(client, &perf_client_report));
    CHECK_RC(tapi_perf_server_report_mi_log(server, &perf_server_report));
}

/** Check that data were transferred. */
/*@ requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0;
    ensures perf_client_report.bytes > 0 && perf_server_report.bytes > 0; */
static void
check_reports(void)
{
    if (perf_client_report.bytes == 0)
    {
        /*@ assert defect: perf_client_report.bytes == 0; */
        TEST_VERDICT("The client has sent nothing");
    }
    if (perf_server_report.bytes == 0)
    {
        /*@ assert defect: perf_server_report.bytes == 0; */
        TEST_VERDICT("The server has received nothing");
    }
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut;
    rcf_rpc_server *pco_tst;
    const struct sockaddr *iut_addr;
    const struct sockaddr *tst_addr;

    unsigned int duration_s = 0;
    unsigned int proto;
    unsigned int tool;
    unsigned int stream_n = 0;

    tapi_perf_server *perf_server = NULL;
    tapi_perf_client *perf_client = NULL;
    tapi_job_factory_t *client_factory = NULL;
    tapi_job_factory_t *server_factory = NULL;

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_PCO(pco_tst);
    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_ADDR(pco_tst, tst_addr);

    TEST_GET_UINT_PARAM(duration_s);
    TEST_GET_PROTO_TYPE_PARAM(proto);
    TEST_GET_PERF_BENCH(tool);
    TEST_GET_UINT_PARAM(stream_n);
    /*@ admit params: stream_n > 0; */

    fill_opts(iut_addr, proto, stream_n, duration_s);

    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &server_factory));
    CHECK_RC(tapi_job_factory_rpc_create(pco_tst, &client_factory));

    perf_server = tapi_perf_server_create(tool, &perf_opts, server_factory);
    perf_client = tapi_perf_client_create(tool, &perf_opts, client_factory);

    run_perf(perf_server, perf_client);

    check_reports();

    /*@ assert objective: perf_client_report.bytes > 0 &&
          perf_server_report.bytes > 0; */
    TEST_SUCCESS;

cleanup:
    /*@ assert apps: (perf_client == \null || te_fc_perf_usable(perf_client)) &&
          (perf_server == \null || te_fc_perf_usable(perf_server)) &&
          (perf_client == \null || perf_server == \null ||
           perf_client->app.job != perf_server->app.job) &&
          te_fc_jobs_owed == (perf_client == \null ? 0 : 1) +
            (perf_server == \null ? 0 : 1); */
    /*@ assert nth:
          te_fc_factory_nth(server_factory, 0) &&
          te_fc_factory_nth(client_factory, 1); */
    /*@ assert owned_client:
          client_factory == \null || te_fc_factories_live(client_factory); */
    /*@ assert owned_server:
          server_factory == \null || te_fc_factories_live(server_factory); */
    /*@ assert owned_both:
          client_factory == \null || client_factory != server_factory; */
    /*@ assert owned: te_fc_factories_owed ==
          (client_factory == \null ? 0 : 1) +
          (server_factory == \null ? 0 : 1); */
    tapi_perf_client_destroy(perf_client);
    /*@ assert app_left:
          (perf_server == \null || te_fc_perf_usable(perf_server)) &&
          te_fc_jobs_owed == (perf_server == \null ? 0 : 1); */
    tapi_perf_server_destroy(perf_server);
    tapi_job_factory_destroy(client_factory);
    /*@ assert owned_left:
          (server_factory == \null || te_fc_factories_live(server_factory)) &&
          te_fc_factories_owed == (server_factory == \null ? 0 : 1); */
    tapi_job_factory_destroy(server_factory);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */
    free(perf_opts.host);

    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI Job test suite starts Unbound DNS server by RPC.
 *
 * TAPI Job test suite starts Unbound DNS server by RPC.
 */

/** @page dns-dns_unbound TAPI Job test suite starts Unbound DNS server by RPC.
 *
 * @objective TAPI Job test suite starts Unbound DNS server by RPC.
 *
 * @par Test sequence:
 *
 * @author Ivan Khodyrev <Ivan.Khodyrev@oktetlabs.ru>
 */

#ifndef DOXYGEN_TEST_SPEC

/** Logging subsystem entity name */
#define TE_TEST_NAME    "dns_unbound"

#ifndef TEST_START_VARS
/**
 * Test suite specific variables of the test @b main() function.
 */
#define TEST_START_VARS TEST_START_ENV_VARS
#endif

#ifndef TEST_START_SPECIFIC
/**
 * Test suite specific the first actions of the test.
 */
#define TEST_START_SPECIFIC TEST_START_ENV
#endif

#ifndef TEST_END_SPECIFIC
/**
 * Test suite specific part of the last action of the test @b main() function.
 */
#define TEST_END_SPECIFIC TEST_END_ENV
#endif

#include "te_config.h"
#include "tapi_test.h"
#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"
#include "tapi_env.h"
#include "tapi_dns_unbound.h"
#include "tapi_cfg_base.h"
#include "tapi_dns_zone_file.h"

#include "tapi_file.h"
#include "tapi_sockaddr.h"

#include <arpa/inet.h>

#define VERBOSE_LEVEL_MAPPING_LIST \
    { "NOT_VERBOSE", (int)TAPI_DNS_UNBOUND_NOT_VERBOSE },  \
    { "VERBOSE", (int)TAPI_DNS_UNBOUND_VERBOSE },          \
    { "MORE_VERBOSE", (int)TAPI_DNS_UNBOUND_MORE_VERBOSE }

#define TEST_GET_VERBOSE_LEVEL_PARAM(var_name_) \
    TEST_GET_ENUM_PARAM(var_name_, VERBOSE_LEVEL_MAPPING_LIST)

#define OPT_CHROOT ""
#define OPT_WORKDIR ""
#define OPT_USERNAME ""
#define OPT_ADDR "127.0.0.1"
#define OPT_OUTSIDE_ADDR "10.0.0.1"
#define OPT_PRIVATE_DOMAIN "private_domain."
#define OPT_SUBNET_PREFIX_LEN 8
#define OPT_NUM_THREADS 4
#define OPT_NUM_QUERIES_PER_THREAD 10
#define OPT_JOSTLE_TIMEOUT 10
#define OPT_INCOMING_NUM_TCP 4
#define OPT_OUTGOING_NUM_TCP 4
#define OPT_CACHE_MAX_TTL 2
#define OPT_CACHE_MIN_TTL 1
#define OPT_SO_RCVBUF 1024
#define OPT_SO_SNDBUF 1024

#define OPT_AUTH_ZONE_TTL 40

#define START_DNS_UNBOUND_TIMEOUT TE_SEC2MS(1)

/* Whether the server is found running and stopped then */
//@ ghost int te_fc_running;

/*@ requires te_fc_str(ta) && te_fc_str(filename);
    assigns \nothing; */
static void
log_file(const char *ta, const char *filename)
{
    char *buf = NULL;
    te_errno rc;

    rc = tapi_file_read_ta(ta, filename, &buf);
    if (rc != 0)
        return;

    RING("%s", buf);
    free(buf);
}

/*@ requires te_fc_str(ta);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0;
    ensures te_fc_result_str(\result); */
static char *
create_zone_file_example(const char *ta)
{
    tapi_dns_zone_file_rr resource[4] = { 0 };
    struct sockaddr_in addr = { 0 };
    char *res_path = NULL;

    addr.sin_family = AF_INET;
    inet_aton(OPT_ADDR, &addr.sin_addr);

    resource[0].owner = "example.";
    resource[0].ttl = TAPI_JOB_OPT_UINT_VAL(OPT_AUTH_ZONE_TTL);
    resource[0].class = TAPI_DNS_ZONE_FILE_RRC_IN;
    resource[0].rdata.type = TAPI_DNS_ZONE_FILE_RRT_SOA;
    resource[0].rdata.u.soa.primary_name_server = "ns.example.";
    resource[0].rdata.u.soa.hostmaster_email = "hostmaster.example.";
    resource[0].rdata.u.soa.serial = 20230530;
    resource[0].rdata.u.soa.refresh = 5;
    resource[0].rdata.u.soa.retry = 6;
    resource[0].rdata.u.soa.expire = 7;
    resource[0].rdata.u.soa.minimum = 8;

    resource[1].owner = "example.";
    resource[1].ttl = TAPI_JOB_OPT_UINT_VAL(OPT_AUTH_ZONE_TTL);
    resource[1].class = TAPI_DNS_ZONE_FILE_RRC_IN;
    resource[1].rdata.type = TAPI_DNS_ZONE_FILE_RRT_NS;
    resource[1].rdata.u.ns.nsdname = "ns";

    resource[2].owner = "ns";
    resource[2].ttl = TAPI_JOB_OPT_UINT_VAL(OPT_AUTH_ZONE_TTL);
    resource[2].class = TAPI_DNS_ZONE_FILE_RRC_IN;
    resource[2].rdata.type = TAPI_DNS_ZONE_FILE_RRT_A;
    resource[2].rdata.u.a = (tapi_dns_zone_file_rr_a){
                                .addr = (struct sockaddr *)&addr
                            };

    resource[3].owner = "www";
    resource[3].ttl = TAPI_JOB_OPT_UINT_VAL(OPT_AUTH_ZONE_TTL);
    resource[3].class = TAPI_DNS_ZONE_FILE_RRC_IN;
    resource[3].rdata.type = TAPI_DNS_ZONE_FILE_RRT_A;
    resource[3].rdata.u.a = (tapi_dns_zone_file_rr_a){
                                .addr = (struct sockaddr *)&addr
                            };

    CHECK_RC(tapi_dns_zone_file_create(ta, resource, 4, NULL, NULL,
                                       &res_path));

    return res_path;
}

/** Options of Unbound */
static tapi_dns_unbound_opt opts;
/** Configuration of Unbound and what it points to */
static tapi_dns_unbound_cfg_opt cfg_opts;
static struct sockaddr_in outside_addr;
static const struct sockaddr *addresses[1];
static tapi_dns_unbound_cfg_address address[2];
static tapi_dns_unbound_cfg_auth_zone auth_zone[2];
static tapi_dns_unbound_cfg_ac access_control;
static te_sockaddr_subnet private_address;
static const char *zone_url;
/** Files included to the configuration */
static char *includes[2];

/**
 * Create empty files to be included to the configuration.
 *
 * @param rpcs      RPC server.
 * @param dir       Directory.
 */
/*@ requires not_released: te_fc_rpcs_live(rpcs) && te_fc_rpcs_strict(rpcs);
    requires te_fc_str(dir) && te_fc_jump == 0;
    assigns te_fc_jump, includes[0 .. 1], rpcs->_errno, rpcs->err_jump,
            rpcs->iut_err_jump;
    ensures te_fc_rpcs_strict(rpcs) && te_fc_jump == 0;
    ensures te_fc_result_str(includes[0]) && te_fc_result_str(includes[1]); */
static void
create_includes(rcf_rpc_server *rpcs, const char *dir)
{
    te_string path = TE_STRING_INIT;
    int fd;

    te_string_append(&path, "%s/include.XXXXXX", dir);
    fd = rpc_mkstemp(rpcs, path.ptr, &includes[0]);
    rpc_close(rpcs, fd);
    fd = rpc_mkstemp(rpcs, path.ptr, &includes[1]);
    rpc_close(rpcs, fd);
    te_string_free(&path);
}

/**
 * Fill in options of Unbound.
 *
 * @param if_name       Interface to listen at.
 * @param port          Port to listen at.
 * @param zone_file     Zone file.
 * @param zone_name     Name of the zone.
 * @param url           URL of the zone.
 * @param verbosity     Verbosity.
 */
/*@ assigns opts, cfg_opts, outside_addr, addresses[0], address[0 .. 1],
            auth_zone[0 .. 1], access_control, private_address, zone_url;
    ensures opts.cfg_opt == &cfg_opts; */
static void
fill_opts(const char *if_name, unsigned int port, const char *zone_file,
          const char *zone_name, const char *url,
          tapi_dns_unbound_verbose verbosity)
{
    opts = tapi_dns_unbound_default_opt;
    cfg_opts = tapi_dns_unbound_cfg_default_opt;
    zone_url = url;

    outside_addr = (struct sockaddr_in){ 0 };
    outside_addr.sin_family = AF_INET;
    inet_aton(OPT_OUTSIDE_ADDR, &outside_addr.sin_addr);

    auth_zone[0] = (tapi_dns_unbound_cfg_auth_zone){
                       .name = zone_name,
                       .primaries.n = 0,
                       .primary_urls.n = 0,
                       .zonefile = zone_file,
                   };
    auth_zone[1] = (tapi_dns_unbound_cfg_auth_zone){
                       .name = zone_name,
                       .primaries.n = 0,
                       .primary_urls.url = &zone_url,
                       .primary_urls.n = 1,
                       .zonefile = NULL,
                   };
    cfg_opts.auth_zones.zone = auth_zone;
    cfg_opts.auth_zones.n = 2;

    /* Set interfaces for example. */
    address[0] = (tapi_dns_unbound_cfg_address){ .addr = if_name };
    address[1] = (tapi_dns_unbound_cfg_address){
                     .addr = OPT_ADDR,
                     .port = TAPI_JOB_OPT_UINT_VAL(port),
                 };
    cfg_opts.interfaces.addr = address;
    cfg_opts.interfaces.n = 2;

    /* Set access control rules for example. */
    access_control = (tapi_dns_unbound_cfg_ac){
                         .action = TAPI_DNS_UNBOUND_CFG_AC_ALLOW,
                         .subnet.addr = (struct sockaddr *)&outside_addr,
                         .subnet.prefix_len = OPT_SUBNET_PREFIX_LEN,
                     };
    cfg_opts.access_controls.rule = &access_control;
    cfg_opts.access_controls.n = 1;

    cfg_opts.includes.filename = (const char **)includes;
    cfg_opts.includes.n = TE_ARRAY_LEN(includes);

    /* Set outgoing interface and private address for example. */
    addresses[0] = (struct sockaddr *)&outside_addr;
    cfg_opts.outgoing_interfaces.addr = addresses;
    cfg_opts.outgoing_interfaces.n = 1;
    private_address = (te_sockaddr_subnet){
        .addr = (struct sockaddr *)&outside_addr,
        .prefix_len = OPT_SUBNET_PREFIX_LEN,
    };
    cfg_opts.private_addresses.addr = &private_address;
    cfg_opts.private_addresses.n = 1;

    /* Set the remaining options for example. */
    cfg_opts.chroot = OPT_CHROOT;
    cfg_opts.directory = OPT_WORKDIR;
    cfg_opts.username = OPT_USERNAME;
    cfg_opts.private_domain = OPT_PRIVATE_DOMAIN;
    cfg_opts.port = TAPI_JOB_OPT_UINT_VAL(port);
    cfg_opts.num_threads = TAPI_JOB_OPT_UINT_VAL(OPT_NUM_THREADS);
    cfg_opts.num_queries_per_thread =
        TAPI_JOB_OPT_UINT_VAL(OPT_NUM_QUERIES_PER_THREAD);
    cfg_opts.jostle_timeout = TAPI_JOB_OPT_UINT_VAL(OPT_JOSTLE_TIMEOUT);
    cfg_opts.incoming_num_tcp = TAPI_JOB_OPT_UINT_VAL(OPT_INCOMING_NUM_TCP);
    cfg_opts.outgoing_num_tcp = TAPI_JOB_OPT_UINT_VAL(OPT_OUTGOING_NUM_TCP);
    cfg_opts.cache_max_ttl = TAPI_JOB_OPT_UINT_VAL(OPT_CACHE_MAX_TTL);
    cfg_opts.cache_min_ttl = TAPI_JOB_OPT_UINT_VAL(OPT_CACHE_MIN_TTL);
    cfg_opts.so_rcvbuf = TAPI_JOB_OPT_UINT_VAL(OPT_SO_RCVBUF);
    cfg_opts.so_sndbuf = TAPI_JOB_OPT_UINT_VAL(OPT_SO_SNDBUF);
    cfg_opts.verbosity = verbosity;

    /* Set program arguments. */
    opts.verbose = TAPI_DNS_UNBOUND_NOT_VERBOSE;
    opts.cfg_file = NULL;
    opts.cfg_opt = &cfg_opts;
}

/**
 * Start Unbound, check that it is running and stop it.
 *
 * @param app       Unbound.
 */
/*@ requires te_fc_dns_unbound_usable(app) && te_fc_jump == 0;
    assigns te_fc_jump, te_fc_running;
    ensures te_fc_jump == 0;
    ensures te_fc_running == 1; */
static void
run_unbound(tapi_dns_unbound_app *app)
{
    te_errno rc;

    TEST_STEP("Start unbound app");
    rc = tapi_dns_unbound_start(app);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to start unbound server");
    }

    TEST_STEP("Wait for the process to run");
    rc = tapi_dns_unbound_wait(app, START_DNS_UNBOUND_TIMEOUT);
    if (TE_RC_GET_ERROR(rc) != TE_EINPROGRESS)
    {
        /*@ assert defect: te_fc_error(rc) != TE_EINPROGRESS; */
        TEST_VERDICT("Unbound DNS server crashed");
    }

    rc = tapi_dns_unbound_kill(app, SIGKILL);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to stop unbound server");
    }
    //@ ghost te_fc_running = 1;
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    const struct if_nameindex  *if_a = NULL;
    tapi_job_factory_t *factory = NULL;
    char *ta_dir = NULL;

    tapi_dns_unbound_app *app = NULL;
    const struct sockaddr *iut_addr;
    unsigned int port;
    tapi_dns_unbound_verbose verbosity;
    size_t i = 0;

    char *zone_file = NULL;
    const char *auth_zone_name;
    const char *auth_zone_url;

    TEST_START;
    //@ ghost te_fc_running = 0;
    includes[0] = NULL;
    includes[1] = NULL;

    TEST_GET_PCO(pco_iut);
    TEST_GET_IF(if_a);
    TEST_GET_VERBOSE_LEVEL_PARAM(verbosity);
    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_STRING_PARAM(auth_zone_name);
    TEST_GET_STRING_PARAM(auth_zone_url);

    port = ntohs(SIN(iut_addr)->sin_port);

    TEST_STEP("Initialize factory");
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory));
    ta_dir = tapi_cfg_base_get_ta_dir(pco_iut->ta, TAPI_CFG_BASE_TA_DIR_TMP);
    CHECK_NOT_NULL(ta_dir);

    TEST_STEP("Create zone file");
    zone_file = create_zone_file_example(pco_iut->ta);
    log_file(pco_iut->ta, zone_file);

    TEST_STEP("Create unbound app");
    create_includes(pco_iut, ta_dir);
    fill_opts(if_a->if_name, port, zone_file, auth_zone_name, auth_zone_url,
              verbosity);
    CHECK_RC(tapi_dns_unbound_create(factory, &opts, &app));
    log_file(pco_iut->ta, app->generated_cfg_file);

    run_unbound(app);

    /*@ assert objective: te_fc_running == 1; */
    TEST_SUCCESS;

cleanup:
    /*@ assert app: (app == \null || te_fc_dns_unbound_usable(app)) &&
          te_fc_jobs_owed == (app == \null ? 0 : 1); */
    /*@ assert nth: te_fc_factory_nth(factory, 0); */
    /*@ assert owned: (factory == \null || te_fc_factories_live(factory)) &&
          te_fc_factories_owed == (factory == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_dns_unbound_destroy(app));
    if (zone_file != NULL)
        CLEANUP_CHECK_RC(tapi_dns_zone_file_destroy(pco_iut->ta, zone_file));
    /*@ assert owned_left:
          (factory == \null || te_fc_factories_live(factory)) &&
          te_fc_factories_owed == (factory == \null ? 0 : 1); */
    tapi_job_factory_destroy(factory);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */
    /*@ assert passed: result == EXIT_SUCCESS ==> te_fc_passed != 0; */
    free(ta_dir);
    /*@ loop invariant 0 <= i <= 2;
        loop invariant te_fc_jump == 0;
        loop invariant result == EXIT_SUCCESS ==> te_fc_passed != 0;
        loop assigns i, result, te_fc_jump;
        loop variant 2 - i; */
    for (i = 0; i < TE_ARRAY_LEN(includes); i++)
    {
        if (includes[i] != NULL)
        {
            CLEANUP_CHECK_RC(tapi_file_ta_unlink_fmt(pco_iut->ta, "%s",
                                                     includes[i]));
        }
        free(includes[i]);
    }
    free(zone_file);

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

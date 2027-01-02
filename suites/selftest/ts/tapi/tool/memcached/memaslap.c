/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI memaslap test
 *
 * Demonstrate the usage of TAPI memaslap.
 *
 * Copyright (C) 2022-2022 OKTET Labs Ltd. All rights reserved.
 */

#define TE_TEST_NAME "memaslap"

#include <arpa/inet.h>

#include "memcached.h"
#include "tapi_memaslap.h"
#include "tapi_memcached.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_rpc_misc.h"
#include "tapi_sockaddr.h"
#include "tapi_test.h"
#include "tapi_env.h"

/* How long test checks that memcached is running in seconds. */
#define MEMCACHED_WAIT_TIMEOUT 5
/* How long memaslap test runs in seconds. */
#define MEMASLAP_RUN_TIMEOUT 30

/* Path to memaslap exec. */
static const char default_memaslap_path[] = "memaslap";
static const char debian_memaslap_path[] = "memcaslap";

/** Options of memcached */
static tapi_memcached_opt memcached_opts;
/** Options of memaslap */
static tapi_memaslap_opt memaslap_opts;
/** Configuration of memaslap */
static tapi_memaslap_cfg_opt memaslap_cfg_opts;
/** Report of memaslap */
static tapi_memaslap_report memaslap_report;

/**
 * Fill in options of both tools.
 *
 * @param addr              Address of memcached.
 * @param key_len_min       Minimum length of a key.
 * @param key_len_max       Maximum length of a key.
 * @param value_len_min     Minimum length of a value.
 * @param value_len_max     Maximum length of a value.
 */
/*@ assigns memcached_opts, memaslap_opts, memaslap_cfg_opts; */
static void
fill_opts(const struct sockaddr *addr, size_t key_len_min, size_t key_len_max,
          size_t value_len_min, size_t value_len_max)
{
    memcached_opts = tapi_memcached_default_opt;
    memaslap_opts = tapi_memaslap_default_opt;
    memaslap_cfg_opts = tapi_memaslap_default_cfg_opt;

    memcached_opts.tcp_port = addr;
    /*
     * Memcached requires to specify the user when it is stared by root.
     * At the same time, memcached ignores this parameter when started
     * as non-root. We always want to run memcached under the current user,
     * and -u root does this.
     */
    memcached_opts.username = "root";

    /* Set work time for memaslap. */
    memaslap_opts.time.value   = MEMASLAP_RUN_TIMEOUT;
    memaslap_opts.time.defined = true;

    /* Set servers = 127.0.0.1:11212 and number of servers = 1. */
    memaslap_opts.servers[0]   = addr;
    memaslap_opts.n_servers    = 1;

    /* Set key and value lengths */
    memaslap_opts.cfg_opts = &memaslap_cfg_opts;
    memaslap_opts.cfg_opts->key_len_min = key_len_min;
    memaslap_opts.cfg_opts->key_len_max = key_len_max;
    memaslap_opts.cfg_opts->value_len_min = value_len_min;
    memaslap_opts.cfg_opts->value_len_max = value_len_max;
}

int
main(int argc, char **argv)
{
    te_errno                rc_wait             = 0;
    size_t                  key_len_min         = 0;
    size_t                  key_len_max         = 0;
    size_t                  value_len_min       = 0;
    size_t                  value_len_max       = 0;
    rcf_rpc_server         *iut_rpcs            = NULL;
    tapi_job_factory_t     *memcached_factory   = NULL;
    tapi_job_factory_t     *memaslap_factory    = NULL;

    tapi_memcached_app     *memcached_app       = NULL;
    tapi_memaslap_app      *memaslap_app        = NULL;
    const struct sockaddr  *iut_addr            = NULL;
    const char             *path                = NULL;

    TEST_START;
    TEST_GET_UINT_PARAM(key_len_min);
    TEST_GET_UINT_PARAM(key_len_max);
    TEST_GET_UINT_PARAM(value_len_min);
    TEST_GET_UINT_PARAM(value_len_max);

    TEST_STEP("Configure and start memcached and memaslap on iut");

    TEST_GET_PCO(iut_rpcs);
    TEST_GET_ADDR(iut_rpcs, iut_addr);

    TEST_SUBSTEP("Check if memaslap is on iut");

    if (rpc_te_file_check_executable(iut_rpcs, default_memaslap_path) == 0)
    {
        path = default_memaslap_path;
    }
    else if (rpc_te_file_check_executable(iut_rpcs,
                                          debian_memaslap_path) == 0)
    {
        path = debian_memaslap_path;
    }
    else
    {
        TEST_SKIP("There is no memaslap app on iut");
    }

    TEST_SUBSTEP("Initialize params of both tools");
    fill_opts(iut_addr, key_len_min, key_len_max, value_len_min,
              value_len_max);
    memaslap_opts.memaslap_path = path;
    memaslap_report = (tapi_memaslap_report){ 0 };

    CHECK_RC(tapi_job_factory_rpc_create(iut_rpcs, &memcached_factory));
    CHECK_RC(tapi_job_factory_rpc_create(iut_rpcs, &memaslap_factory));

    TEST_SUBSTEP("Create memcached app on iut");
    CHECK_RC(tapi_memcached_create(memcached_factory, &memcached_opts,
                                   &memcached_app));

    TEST_SUBSTEP("Create memaslap app on iut");
    CHECK_RC(tapi_memaslap_create(memaslap_factory, &memaslap_opts,
                                  &memaslap_app));

    TEST_SUBSTEP("Start memcached on iut");
    CHECK_RC(tapi_memcached_start(memcached_app));

    TEST_SUBSTEP("Start memaslap on iut");
    CHECK_RC(tapi_memaslap_start(memaslap_app));

    TEST_STEP("Wait for memaslap completion");
    CHECK_RC(tapi_memaslap_wait(memaslap_app, -1));

    TEST_STEP("Check that memcached is running");
    rc_wait = tapi_memcached_wait(memcached_app,
                                  TE_SEC2MS(MEMCACHED_WAIT_TIMEOUT));

    /* Zero means that the process has finished */
    if (TE_RC_GET_ERROR(rc_wait) != TE_EINPROGRESS)
    {
        /*@ assert defect: te_fc_error(rc_wait) != TE_EINPROGRESS; */
        TEST_FAIL("memcached is not running");
    }

    TEST_STEP("Stop memcached on iut");
    CHECK_RC(tapi_memcached_stop(memcached_app));

    TEST_STEP("Get memaslap report on iut");
    CHECK_RC(tapi_memaslap_get_report(memaslap_app, &memaslap_report));

    TEST_STEP("MI log memaslap report on iut");
    CHECK_RC(tapi_memaslap_report_mi_log(&memaslap_report));

    TEST_STEP("Stop memaslap on iut");
    CHECK_RC(tapi_memaslap_stop(memaslap_app));

    TEST_STEP("Check that memaslap did something");
    if (memaslap_report.tps == 0)
    {
        /*@ assert defect: memaslap_report.tps == 0; */
        TEST_VERDICT("memaslap made no operations");
    }

    /*@ assert objective: te_fc_error(rc_wait) == TE_EINPROGRESS &&
          memaslap_report.tps > 0; */
    TEST_SUCCESS;

cleanup:
    /*@ assert apps: (memcached_app == \null || \valid(memcached_app)) &&
          (memaslap_app == \null || te_fc_memaslap_usable(memaslap_app)) &&
          te_fc_jobs_owed == (memaslap_app == \null ? 0 : 1); */
    /*@ assert nth:
          te_fc_factory_nth(memcached_factory, 0) &&
          te_fc_factory_nth(memaslap_factory, 1); */
    /*@ assert owned:
          (memcached_factory == \null ||
           te_fc_factories_live(memcached_factory)) &&
          (memaslap_factory == \null ||
           te_fc_factories_live(memaslap_factory)) &&
          (memcached_factory == \null ||
           memcached_factory != memaslap_factory) &&
          te_fc_factories_owed ==
            (memcached_factory == \null ? 0 : 1) +
            (memaslap_factory == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_memcached_destroy(memcached_app));
    tapi_job_factory_destroy(memcached_factory);
    /*@ assert app_left:
          (memaslap_app == \null || te_fc_memaslap_usable(memaslap_app)) &&
          te_fc_jobs_owed == (memaslap_app == \null ? 0 : 1); */
    /*@ assert owned_left:
          (memaslap_factory == \null ||
           te_fc_factories_live(memaslap_factory)) &&
          te_fc_factories_owed == (memaslap_factory == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_memaslap_destroy(memaslap_app));
    tapi_job_factory_destroy(memaslap_factory);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */
    CLEANUP_CHECK_RC(tapi_memaslap_destroy_report(&memaslap_report));

    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI HAProxy test
 *
 * Test the usage of HAProxy TAPI.
 */

#define TE_TEST_NAME "haproxy"

#include "haproxy.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_haproxy.h"
#include "tapi_haproxy_cfg.h"
#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_file.h"
#include "te_sockaddr.h"

#define BACKEND_EXAMPLE_ADDR "127.0.0.1"
#define SRV_PORT_START 1050

/** How long HAProxy has to be running, in seconds */
#define WAIT_TIMEOUT 2

/*@ requires te_fc_str(ta) && te_fc_str(filename);
    assigns \nothing; */
static te_errno
log_file(const char *ta, const char *filename)
{
    char *buf = NULL;
    te_errno rc;

    rc = tapi_file_read_ta(ta, filename, &buf);
    if (rc != 0)
    {
        ERROR("%s(): failed to read '%s' on '%s': %r", __FUNCTION__, filename,
              ta, rc);
        return rc;
    }

    RING("%s", buf);
    free(buf);

    return 0;
}

/** The greatest possible number of backends */
#define MAX_BACKENDS 64

/** Backends in the configuration */
static tapi_haproxy_cfg_backend backends[MAX_BACKENDS];
/** Configuration of HAProxy */
static tapi_haproxy_cfg_opt cfg_opt;
/** Options of HAProxy */
static tapi_haproxy_opt opt;

/**
 * Fill in the configuration of HAProxy.
 *
 * @param addr          Address of the frontend.
 * @param threads_num   Number of threads.
 * @param backends_num  Number of backends.
 */
/*@ requires \valid_read(addr);
    requires 0 < backends_num <= MAX_BACKENDS;
    assigns opt, cfg_opt, backends[0 .. MAX_BACKENDS - 1];
    ensures opt.cfg_opt == &cfg_opt;
    ensures cfg_opt.backend.backends == &backends[0];
    ensures cfg_opt.backend.n == backends_num; */
static void
fill_config(const struct sockaddr *addr, unsigned int threads_num,
            unsigned int backends_num)
{
    unsigned int i;

    opt = tapi_haproxy_default_opt;
    cfg_opt = tapi_haproxy_cfg_default_opt;

    cfg_opt.nbthread = TAPI_JOB_OPT_UINT_VAL(threads_num);
    cfg_opt.frontend.name = "MyFrontend";
    cfg_opt.frontend.frontend_addr.addr = te_sockaddr_get_ipstr(addr);
    cfg_opt.frontend.frontend_addr.port =
        TAPI_JOB_OPT_UINT_VAL(ntohs(te_sockaddr_get_port(addr)));

    /*@ loop invariant 0 <= i <= backends_num;
        loop assigns i, backends[0 .. MAX_BACKENDS - 1];
        loop variant backends_num - i; */
    for (i = 0; i < backends_num; i++)
    {
        backends[i].name = te_string_fmt("WebServer%d", SRV_PORT_START + i);
        backends[i].backend_addr.addr = BACKEND_EXAMPLE_ADDR;
        backends[i].backend_addr.port =
            TAPI_JOB_OPT_UINT_VAL(SRV_PORT_START + i);
    }
    cfg_opt.backend.name = "MyBackend";
    cfg_opt.backend.n = backends_num;
    cfg_opt.backend.backends = backends;

    opt.cfg_opt = &cfg_opt;
    opt.verbose = true;
}

/** Free names of backends */
/*@ assigns \nothing; */
static void
free_backends(void)
{
    unsigned int i;

    /*@ loop invariant 0 <= i <= MAX_BACKENDS;
        loop assigns i;
        loop variant MAX_BACKENDS - i; */
    for (i = 0; i < MAX_BACKENDS; i++)
        free(backends[i].name);
}

int
main(int argc, char **argv)
{
    rcf_rpc_server             *iut_rpcs = NULL;
    const struct sockaddr      *iut_addr = NULL;
    tapi_job_factory_t         *factory = NULL;
    tapi_haproxy_app           *app = NULL;
    unsigned int                threads_num;
    unsigned int                backends_num;
    te_errno                    rc_wait;

    TEST_START;

    TEST_GET_PCO(iut_rpcs);
    TEST_GET_ADDR(iut_rpcs, iut_addr);

    TEST_GET_UINT_PARAM(threads_num);
    TEST_GET_UINT_PARAM(backends_num);

    if (backends_num == 0 || backends_num > MAX_BACKENDS)
    {
        /*@ assert defect: backends_num == 0 || backends_num > MAX_BACKENDS; */
        TEST_FAIL("backends_num is out of range");
    }

    TEST_STEP("Configure HAProxy");
    fill_config(iut_addr, threads_num, backends_num);

    TEST_STEP("Start HAProxy on IUT");
    CHECK_RC(tapi_job_factory_rpc_create(iut_rpcs, &factory));
    CHECK_RC(tapi_haproxy_create(factory, &opt, &app));
    TEST_STEP_PUSH_INFO("Begin of HAProxy configuration file");
    CHECK_NOT_NULL(app->generated_cfg_file);
    CHECK_RC(log_file(iut_rpcs->ta, app->generated_cfg_file));
    TEST_STEP_POP_INFO("End of HAProxy configuration file");
    CHECK_RC(tapi_haproxy_start(app));

    TEST_STEP("Check that HAProxy is running");
    rc_wait = tapi_haproxy_wait(app, TE_SEC2MS(WAIT_TIMEOUT));
    /* Zero means that the process has finished */
    if (TE_RC_GET_ERROR(rc_wait) != TE_EINPROGRESS)
    {
        /*@ assert defect: te_fc_error(rc_wait) != TE_EINPROGRESS; */
        TEST_VERDICT("HAProxy is not running");
    }

    /*@ assert objective: te_fc_error(rc_wait) == TE_EINPROGRESS; */
    TEST_SUCCESS;

cleanup:
    /*@ assert app: (app == \null || te_fc_haproxy_usable(app)) &&
          te_fc_jobs_owed == (app == \null ? 0 : 1); */
    /*@ assert owned: (factory == \null || te_fc_factories_live(factory)) &&
          te_fc_factories_owed == (factory == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_haproxy_destroy(app));
    tapi_job_factory_destroy(factory);
    free_backends();

    TEST_END;
}
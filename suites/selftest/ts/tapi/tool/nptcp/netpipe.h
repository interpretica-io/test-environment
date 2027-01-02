/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI NPtcp test
 *
 * Common includes and definitions.
 *
 * Copyright (C) 2020-2022 OKTET Labs Ltd. All rights reserved.
 */

#ifndef __NETPIPE_H__
#define __NETPIPE_H__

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
 * Test suite specific part of the last action of the test @b main()
 * function.
 */
#define TEST_END_SPECIFIC TEST_END_ENV
#endif

#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_sockaddr.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_nptcp.h"

/**
 * Create NPtcp: the receiver is on IUT, the transmitter is on TST.
 *
 * @param iut_addr              Address of IUT.
 * @param factory_receiver      Job factory on IUT.
 * @param factory_transmitter   Job factory on TST.
 * @param app                   Where to put the handle.
 */
/*@ requires te_fc_factory_usable(factory_receiver);
    requires te_fc_factory_usable(factory_transmitter);
    requires \valid_read(iut_addr) && \valid(app);
    requires te_fc_room(te_fc_jobs_num) && te_fc_jump == 0;
    assigns te_fc_jump, *app, te_fc_jobs_owed, te_fc_jobs_num,
            te_fc_nptcp_apps[te_fc_jobs_num].job_receiver,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures te_fc_jump == 0;
    ensures *app == &te_fc_nptcp_apps[\old(te_fc_jobs_num)];
    ensures te_fc_nptcp_apps[\old(te_fc_jobs_num)].job_receiver ==
      &te_fc_jobs[\old(te_fc_jobs_num)];
    ensures te_fc_jobs_num == \old(te_fc_jobs_num) + 1;
    ensures te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1;
    ensures te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE;
    ensures te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory ==
      factory_receiver; */
static inline void
create_nptcp(const struct sockaddr *iut_addr,
             tapi_job_factory_t *factory_receiver,
             tapi_job_factory_t *factory_transmitter,
             tapi_nptcp_app **app)
{
    tapi_nptcp_opt opt_receiver = tapi_nptcp_default_opt;
    tapi_nptcp_opt opt_transmitter = tapi_nptcp_default_opt;
    const char *iut_ip;

    TEST_STEP("Get IUT ip");
    iut_ip = te_sockaddr_get_ipstr(iut_addr);
    if (iut_ip == NULL)
    {
        /*@ assert defect: iut_ip == \null; */
        TEST_FAIL("Failed to get pco_iut ip address");
    }

    RING("IUT ip is: %s", iut_ip);
    opt_transmitter.host = iut_ip;

    TEST_STEP("Initialize tapi_nptcp_app");
    CHECK_RC(tapi_nptcp_create(factory_receiver, factory_transmitter,
                               &opt_receiver, &opt_transmitter, app));
}

/**
 * Log a report.
 *
 * @param report    Report.
 */
/*@ requires \valid_read(report);
    requires report->element_size == sizeof(tapi_nptcp_report_entry);
    assigns te_fc_vec_iter; */
static inline void
log_report(const te_vec *report)
{
    const tapi_nptcp_report_entry *entry;

    /*@ loop invariant entry == \null || \valid_read(entry);
        loop invariant entry != \null ==>
          te_fc_vec_iter < report->data.len / report->element_size;
        loop invariant entry == \null ||
          te_fc_vec_iter <= report->data.len / report->element_size;
        loop assigns entry, te_fc_vec_iter;
        loop variant entry == \null ? 0 :
          report->data.len / report->element_size - te_fc_vec_iter; */
    TE_VEC_FOREACH(report, entry)
    {
        RING("Entry %d: %d bytes, %d times, "
             "throughput = %lf Mbps, rtt = %lf usec",
             entry->number, entry->bytes, entry->times,
             entry->throughput, entry->rtt);
    }
}

#endif /* !__NETPIPE_H__ */

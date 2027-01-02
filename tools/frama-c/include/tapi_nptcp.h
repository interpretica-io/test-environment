/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: NPtcp
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_NPTCP_H__
#define __TE_FC_TAPI_NPTCP_H__

#include_next "tapi_nptcp.h"

#include <te_framac.h>
#include <tapi_job.h>
#include <te_vector.h>

/*
 * An application owns its jobs. One of them is enough to know whether it
 * is released and whether its factory is still there.
 */
extern tapi_nptcp_app te_fc_nptcp_apps[TE_FC_MAX];

#define te_fc_nptcp_usable(app_) \
    (\valid(app_) && te_fc_job_usable((app_)->job_receiver))

/*@ requires factory_not_released: te_fc_factory_usable(factory_receiver);
    requires factory_not_released: te_fc_factory_usable(factory_transmitter);
    requires \valid_read(opt_receiver);
    requires \valid_read(opt_transmitter);
    requires no_host: opt_transmitter->host != \null;
    requires \valid(app);
    requires te_fc_room(te_fc_jobs_num);
    assigns *app,
            te_fc_nptcp_apps[te_fc_jobs_num].job_receiver,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *app == \old(*app) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *app == &te_fc_nptcp_apps[\old(te_fc_jobs_num)] &&
      te_fc_nptcp_apps[\old(te_fc_jobs_num)].job_receiver ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory_receiver; */
extern te_errno tapi_nptcp_create(tapi_job_factory_t *factory_receiver,
                                  tapi_job_factory_t *factory_transmitter,
                                  const tapi_nptcp_opt *opt_receiver,
                                  const tapi_nptcp_opt *opt_transmitter,
                                  tapi_nptcp_app **app);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_start(tapi_nptcp_app *app);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_wait(tapi_nptcp_app *app, int timeout_ms);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_wait_receiver(tapi_nptcp_app *app, int timeout_ms);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_wait_transmitter(tapi_nptcp_app *app,
                                            int timeout_ms);

/*
 * The vector is overwritten: what it had is lost. That there is something in
 * the report is not promised.
 */
/*@ requires not_released: te_fc_nptcp_usable(app);
    requires \valid(report);
    requires empty: report->data.ptr == \null;
    assigns report->data.ptr, report->data.size, report->data.len,
            report->element_size;
    ensures report->element_size == sizeof(tapi_nptcp_report_entry); */
extern te_errno tapi_nptcp_get_report(tapi_nptcp_app *app, te_vec *report);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_kill_receiver(tapi_nptcp_app *app, int signum);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_kill_transmitter(tapi_nptcp_app *app, int signum);

/*@ requires not_released: te_fc_nptcp_usable(app);
    assigns \nothing; */
extern te_errno tapi_nptcp_stop(tapi_nptcp_app *app);

/* Jobs are released even if it fails, so it must not be tried again */
/*@ requires not_released: app == \null || te_fc_nptcp_usable(app);
    assigns te_fc_jobs[0 .. TE_FC_MAX - 1].te_fc_state, te_fc_jobs_owed;
    ensures others: \forall integer i; 0 <= i < TE_FC_MAX &&
      (app == \null || &te_fc_jobs[i] != \old(app->job_receiver)) ==>
      te_fc_jobs[i].te_fc_state == \old(te_fc_jobs[i].te_fc_state);
    ensures app == \null ==>
      \result == 0 && te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures released: app != \null ==>
      app->job_receiver->te_fc_state == TE_FC_NONE &&
      te_fc_jobs_owed ==
        te_fc_released(\old(te_fc_jobs_owed),
                       \old(app->job_receiver->te_fc_state)); */
extern te_errno tapi_nptcp_destroy(tapi_nptcp_app *app);

#endif /* !__TE_FC_TAPI_NPTCP_H__ */

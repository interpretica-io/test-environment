/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: HAProxy
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_HAPROXY_H__
#define __TE_FC_TAPI_HAPROXY_H__

#include_next "tapi_haproxy.h"

#include <te_framac.h>
#include <tapi_job.h>

extern tapi_haproxy_app te_fc_haproxy_apps[TE_FC_MAX];

#define te_fc_haproxy_usable(app_) \
    (\valid(app_) && te_fc_job_usable((app_)->job))

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires opt == \null || \valid_read(opt);
    requires backends: opt != \null && opt->cfg_opt != \null ==>
      \valid_read(opt->cfg_opt) &&
      \valid_read(opt->cfg_opt->backend.backends +
                  (0 .. opt->cfg_opt->backend.n - 1));
    requires \valid(app);
    requires te_fc_room(te_fc_jobs_num);
    assigns *app,
            te_fc_haproxy_apps[te_fc_jobs_num].job,
            te_fc_haproxy_apps[te_fc_jobs_num].generated_cfg_file,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *app == \old(*app) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *app == &te_fc_haproxy_apps[\old(te_fc_jobs_num)] &&
      te_fc_haproxy_apps[\old(te_fc_jobs_num)].job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      (te_fc_haproxy_apps[\old(te_fc_jobs_num)].generated_cfg_file ==
         \null ||
       te_fc_result_str(
         te_fc_haproxy_apps[\old(te_fc_jobs_num)].generated_cfg_file)) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_haproxy_create(tapi_job_factory_t *factory,
                                    const tapi_haproxy_opt *opt,
                                    tapi_haproxy_app **app);

/*@ requires not_released: te_fc_haproxy_usable(app);
    assigns \nothing; */
extern te_errno tapi_haproxy_start(tapi_haproxy_app *app);

/* The result is zero only if the process is finished */
/*@ requires not_released: te_fc_haproxy_usable(app);
    assigns \nothing; */
extern te_errno tapi_haproxy_wait(tapi_haproxy_app *app, int timeout_ms);

/*@ requires not_released: te_fc_haproxy_usable(app);
    assigns \nothing; */
extern te_errno tapi_haproxy_kill(tapi_haproxy_app *app, int signo);

/* The application is released even if it fails */
/*@ requires not_released: app == \null || te_fc_haproxy_usable(app);
    assigns te_fc_jobs[0 .. TE_FC_MAX - 1].te_fc_state, te_fc_jobs_owed;
    ensures others: \forall integer i; 0 <= i < TE_FC_MAX &&
      (app == \null || &te_fc_jobs[i] != \old(app->job)) ==>
      te_fc_jobs[i].te_fc_state == \old(te_fc_jobs[i].te_fc_state);
    ensures app == \null ==>
      \result == 0 && te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures released: app != \null ==>
      app->job->te_fc_state == TE_FC_NONE &&
      te_fc_jobs_owed ==
        te_fc_released(\old(te_fc_jobs_owed), \old(app->job->te_fc_state)); */
extern te_errno tapi_haproxy_destroy(tapi_haproxy_app *app);

#endif /* !__TE_FC_TAPI_HAPROXY_H__ */

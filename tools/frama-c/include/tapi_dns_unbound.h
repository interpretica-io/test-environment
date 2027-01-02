/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: unbound DNS server
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_DNS_UNBOUND_H__
#define __TE_FC_TAPI_DNS_UNBOUND_H__

#include_next "tapi_dns_unbound.h"

#include <te_framac.h>
#include <tapi_job.h>

extern tapi_dns_unbound_app te_fc_dns_unbound_apps[TE_FC_MAX];

#define te_fc_dns_unbound_usable(app_) \
    (\valid(app_) && te_fc_job_usable((app_)->job))

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(opt);
    requires \valid(app);
    requires te_fc_room(te_fc_jobs_num);
    assigns *app,
            te_fc_dns_unbound_apps[te_fc_jobs_num].job,
            te_fc_dns_unbound_apps[te_fc_jobs_num].generated_cfg_file,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *app == \old(*app) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *app == &te_fc_dns_unbound_apps[\old(te_fc_jobs_num)] &&
      te_fc_dns_unbound_apps[\old(te_fc_jobs_num)].job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_result_str(
        te_fc_dns_unbound_apps[\old(te_fc_jobs_num)].generated_cfg_file) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_dns_unbound_create(tapi_job_factory_t *factory,
                                        const tapi_dns_unbound_opt *opt,
                                        tapi_dns_unbound_app **app);

/*@ requires not_released: te_fc_dns_unbound_usable(app);
    assigns \nothing; */
extern te_errno tapi_dns_unbound_start(tapi_dns_unbound_app *app);

/*@ requires not_released: te_fc_dns_unbound_usable(app);
    assigns \nothing; */
extern te_errno tapi_dns_unbound_wait(tapi_dns_unbound_app *app,
                                      int timeout_ms);

/*@ requires not_released: te_fc_dns_unbound_usable(app);
    assigns \nothing; */
extern te_errno tapi_dns_unbound_kill(tapi_dns_unbound_app *app,
                                      int signum);

/*@ requires not_released: te_fc_dns_unbound_usable(app);
    assigns \nothing; */
extern te_errno tapi_dns_unbound_stop(tapi_dns_unbound_app *app);

/* The application is released even if it fails */
/*@ requires not_released: app == \null || te_fc_dns_unbound_usable(app);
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
extern te_errno tapi_dns_unbound_destroy(tapi_dns_unbound_app *app);

#endif /* !__TE_FC_TAPI_DNS_UNBOUND_H__ */

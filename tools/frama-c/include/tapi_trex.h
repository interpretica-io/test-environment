/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: TRex
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_TREX_H__
#define __TE_FC_TAPI_TREX_H__

#include_next "tapi_trex.h"

#include <te_framac.h>
#include <tapi_job.h>

extern tapi_trex_app te_fc_trex_apps[TE_FC_MAX];

#define te_fc_trex_usable(app_) \
    (\valid(app_) && te_fc_job_usable((app_)->job))

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(opt);
    requires \valid(app);
    requires te_fc_room(te_fc_jobs_num);
    assigns *app,
            te_fc_trex_apps[te_fc_jobs_num].job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *app == \old(*app) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *app == &te_fc_trex_apps[\old(te_fc_jobs_num)] &&
      te_fc_trex_apps[\old(te_fc_jobs_num)].job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_trex_create(tapi_job_factory_t *factory,
                                 const tapi_trex_opt *opt,
                                 tapi_trex_app **app);

/*@ requires not_released: te_fc_trex_usable(app);
    assigns \nothing; */
extern te_errno tapi_trex_start(const tapi_trex_app *app);

/*@ requires not_released: te_fc_trex_usable(app);
    assigns \nothing; */
extern te_errno tapi_trex_wait(const tapi_trex_app *app,
                               int timeout_ms);

/*@ requires not_released: te_fc_trex_usable(app);
    assigns \nothing; */
extern te_errno tapi_trex_stop(const tapi_trex_app *app);

/*@ requires not_released: te_fc_trex_usable(app);
    assigns \nothing; */
extern te_errno tapi_trex_kill(const tapi_trex_app *app,
                               int signum);

/* The application is released even if it fails */
/*@ requires not_released: app == \null || te_fc_trex_usable(app);
    requires te_fc_str(ta);
    requires \valid(opt);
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
extern te_errno tapi_trex_destroy(const char *ta,
                                  tapi_trex_app *app,
                                  tapi_trex_opt *opt);

/*@ requires not_released: te_fc_trex_usable(app);
    requires \valid(report);
    assigns *report; */
extern te_errno tapi_trex_get_report(tapi_trex_app *app,
                                     tapi_trex_report *report);

/*@ requires \valid_read(report);
    assigns \nothing; */
extern te_errno tapi_trex_report_mi_log(const tapi_trex_report *report);

/*@ requires \valid(report);
    assigns *report; */
extern te_errno tapi_trex_destroy_report(tapi_trex_report *report);





/* WP does not use contracts of variadic functions */
/*@ assigns \nothing;
    ensures \result == \null || \valid(\result); */
extern tapi_trex_interface *te_fc_trex_interface(void);
#define tapi_trex_interface_init_oid(args_...) te_fc_trex_interface()

#endif /* !__TE_FC_TAPI_TREX_H__ */

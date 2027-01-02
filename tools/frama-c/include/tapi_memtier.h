/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: memtier_benchmark
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_MEMTIER_H__
#define __TE_FC_TAPI_MEMTIER_H__

#include_next "tapi_memtier.h"

#include <te_framac.h>
#include <tapi_job.h>

extern tapi_memtier_app te_fc_memtier_apps[TE_FC_MAX];

#define te_fc_memtier_usable(app_) \
    (\valid(app_) && te_fc_job_usable((app_)->job))

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(opt);
    requires \valid(app);
    requires te_fc_room(te_fc_jobs_num);
    assigns *app,
            te_fc_memtier_apps[te_fc_jobs_num].job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *app == \old(*app) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *app == &te_fc_memtier_apps[\old(te_fc_jobs_num)] &&
      te_fc_memtier_apps[\old(te_fc_jobs_num)].job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_memtier_create(tapi_job_factory_t *factory,
                                    const tapi_memtier_opt *opt,
                                    tapi_memtier_app **app);

/*@ requires not_released: te_fc_memtier_usable(app);
    assigns \nothing; */
extern te_errno tapi_memtier_start(const tapi_memtier_app *app);

/*@ requires not_released: te_fc_memtier_usable(app);
    assigns \nothing; */
extern te_errno tapi_memtier_wait(const tapi_memtier_app *app,
                                  int timeout_ms);

/*@ requires not_released: te_fc_memtier_usable(app);
    assigns \nothing; */
extern te_errno tapi_memtier_stop(const tapi_memtier_app *app);

/*@ requires not_released: te_fc_memtier_usable(app);
    assigns \nothing; */
extern te_errno tapi_memtier_kill(const tapi_memtier_app *app,
                                  int signum);

/* The application is released even if it fails */
/*@ requires not_released: app == \null || te_fc_memtier_usable(app);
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
extern te_errno tapi_memtier_destroy(tapi_memtier_app *app);

/*@ requires not_released: te_fc_memtier_usable(app);
    requires \valid(report);
    assigns *report; */
extern te_errno tapi_memtier_get_report(tapi_memtier_app *app,
                                        tapi_memtier_report *report);

/*@ requires \valid_read(report);
    assigns \nothing; */
extern te_errno tapi_memtier_report_mi_log(const tapi_memtier_report *report);

/*@ requires \valid(report);
    assigns *report; */
extern void tapi_memtier_destroy_report(tapi_memtier_report *report);

#endif /* !__TE_FC_TAPI_MEMTIER_H__ */

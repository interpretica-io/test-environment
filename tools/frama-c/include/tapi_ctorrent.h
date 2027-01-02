/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ctorrent
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CTORRENT_H__
#define __TE_FC_TAPI_CTORRENT_H__

#include_next "tapi_ctorrent.h"

#include <te_framac.h>
#include <tapi_job.h>
#include <tapi_bttrack.h>

/* The type is opaque for tests, so the model defines it */
struct tapi_ctorrent_app {
    tapi_job_t *job;
};

extern tapi_ctorrent_app te_fc_ctorrent_apps[TE_FC_MAX];

#define te_fc_ctorrent_usable(app_) \
    (\valid(app_) && te_fc_job_usable((app_)->job))

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires te_fc_bttrack_usable(tracker);
    requires te_fc_str(metainfo_file) && te_fc_str(target);
    assigns \nothing; */
extern te_errno tapi_ctorrent_create_metainfo_file(
                    tapi_job_factory_t *factory,
                    tapi_bttrack_app *tracker,
                    const char *metainfo_file,
                    const char *target,
                    int timeout_ms);

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(opt);
    requires \valid(app);
    requires te_fc_room(te_fc_jobs_num);
    assigns *app,
            te_fc_ctorrent_apps[te_fc_jobs_num].job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *app == \old(*app) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *app == &te_fc_ctorrent_apps[\old(te_fc_jobs_num)] &&
      te_fc_ctorrent_apps[\old(te_fc_jobs_num)].job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_ctorrent_create_app(tapi_job_factory_t *factory,
                                         tapi_ctorrent_opt *opt,
                                         tapi_ctorrent_app **app);

/*@ requires not_released: te_fc_ctorrent_usable(app);
    assigns \nothing; */
extern te_errno tapi_ctorrent_start(tapi_ctorrent_app *app);

/*@ requires not_released: te_fc_ctorrent_usable(app);
    assigns \nothing; */
extern te_errno tapi_ctorrent_kill(tapi_ctorrent_app *app,
                                   int signum);

/*@ requires not_released: te_fc_ctorrent_usable(app);
    assigns \nothing; */
extern te_errno tapi_ctorrent_stop(tapi_ctorrent_app *app,
                                   int timeout_ms);

/* The application is released even if it fails */
/*@ requires not_released: app == \null || te_fc_ctorrent_usable(app);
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
extern te_errno tapi_ctorrent_destroy(tapi_ctorrent_app *app,
                                      int timeout_ms);

/*@ requires not_released: te_fc_ctorrent_usable(app);
    requires \valid(completed);
    assigns *completed; */
extern te_errno tapi_ctorrent_check_completion(tapi_ctorrent_app *app,
                                               int receive_timeout_ms,
                                               bool *completed);

/*@ requires not_released: te_fc_ctorrent_usable(app);
    assigns \nothing; */
extern te_errno tapi_ctorrent_wait_completion(tapi_ctorrent_app *app,
                                              int receive_timeout_ms);

#endif /* !__TE_FC_TAPI_CTORRENT_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: fio
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_FIO_H__
#define __TE_FC_TAPI_FIO_H__

#include_next "tapi_fio.h"

#include <te_framac.h>
#include <tapi_job.h>

extern tapi_fio te_fc_fios[TE_FC_MAX];

#define te_fc_fio_usable(fio_) \
    (\valid(fio_) && te_fc_job_usable((fio_)->app.job))

/* It never fails: the job itself is created when it is started */
/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(options);
    requires te_fc_str(path);
    requires te_fc_room(te_fc_jobs_num);
    assigns te_fc_fios[te_fc_jobs_num].app.job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures created:
      \result == &te_fc_fios[\old(te_fc_jobs_num)] &&
      te_fc_fios[\old(te_fc_jobs_num)].app.job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern tapi_fio *tapi_fio_create(const tapi_fio_opts *options,
                                 tapi_job_factory_t *factory,
                                 const char *path);

/*@ requires not_released: fio == \null || te_fc_fio_usable(fio);
    assigns te_fc_jobs[0 .. TE_FC_MAX - 1].te_fc_state, te_fc_jobs_owed;
    ensures others: \forall integer i; 0 <= i < TE_FC_MAX &&
      (fio == \null || &te_fc_jobs[i] != \old(fio->app.job)) ==>
      te_fc_jobs[i].te_fc_state == \old(te_fc_jobs[i].te_fc_state);
    ensures fio == \null ==> te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures released: fio != \null ==>
      fio->app.job->te_fc_state == TE_FC_NONE &&
      te_fc_jobs_owed ==
        te_fc_released(\old(te_fc_jobs_owed),
                       \old(fio->app.job->te_fc_state)); */
extern void tapi_fio_destroy(tapi_fio *fio);

/*@ requires not_released: fio == \null || te_fc_fio_usable(fio);
    assigns \nothing;
    ensures fio == \null ==> \result != 0; */
extern te_errno tapi_fio_start(tapi_fio *fio);

/*@ requires not_released: fio == \null || te_fc_fio_usable(fio);
    assigns \nothing;
    ensures fio == \null ==> \result != 0; */
extern te_errno tapi_fio_wait(tapi_fio *fio, int16_t timeout_sec);

/*@ requires not_released: fio == \null || te_fc_fio_usable(fio);
    assigns \nothing;
    ensures fio == \null ==> \result != 0; */
extern te_errno tapi_fio_stop(tapi_fio *fio);

/* What is in the report is not known, numbers may be not finite */
/*@ requires not_released: fio == \null || te_fc_fio_usable(fio);
    requires \valid(report);
    assigns *report;
    ensures fio == \null ==> \result != 0; */
extern te_errno tapi_fio_get_report(tapi_fio *fio, tapi_fio_report *report);

/*@ requires \valid_read(report);
    assigns \nothing; */
extern void tapi_fio_log_report(tapi_fio_report *report);

#endif /* !__TE_FC_TAPI_FIO_H__ */

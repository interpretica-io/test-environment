/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: memcached
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_MEMCACHED_H__
#define __TE_FC_TAPI_MEMCACHED_H__

#include_next "tapi_memcached.h"

#include "te_framac.h"
#include "tapi_job.h"

/*
 * That the application is destroyed is not tracked. What it does is not
 * known, it is what tests check.
 */
/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(opt);
    requires \valid(app);
    assigns *app;
    ensures \result != 0 ==> *app == \old(*app);
    ensures \result == 0 ==> \valid(*app); */
extern te_errno tapi_memcached_create(tapi_job_factory_t *factory,
                                      const tapi_memcached_opt *opt,
                                      tapi_memcached_app **app);

/*@ requires \valid_read(app);
    assigns \nothing; */
extern te_errno tapi_memcached_start(const tapi_memcached_app *app);

/* The result is zero only if the process is finished */
/*@ requires \valid_read(app);
    assigns \nothing; */
extern te_errno tapi_memcached_wait(const tapi_memcached_app *app,
                                    int timeout_ms);

/*@ requires \valid_read(app);
    assigns \nothing; */
extern te_errno tapi_memcached_stop(const tapi_memcached_app *app);

/*@ requires app == \null || \valid(app);
    assigns \nothing; */
extern te_errno tapi_memcached_destroy(tapi_memcached_app *app);

#endif /* !__TE_FC_TAPI_MEMCACHED_H__ */

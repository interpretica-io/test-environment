/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: network throughput test tools
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_PERFORMANCE_H__
#define __TE_FC_TAPI_PERFORMANCE_H__

#include_next "tapi_performance.h"

#include <te_framac.h>
#include <tapi_job.h>
#include <tapi_jmp.h>

extern tapi_perf_server te_fc_perf_servers[TE_FC_MAX];
extern tapi_perf_client te_fc_perf_clients[TE_FC_MAX];

#define te_fc_perf_usable(tool_) \
    (\valid(tool_) && te_fc_job_usable((tool_)->app.job))

/*@ requires \valid(opts);
    assigns *opts; */
extern void tapi_perf_opts_init(tapi_perf_opts *opts);

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(options);
    requires te_fc_room(te_fc_jobs_num);
    assigns te_fc_jump,
            te_fc_perf_servers[te_fc_jobs_num].app.job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: te_fc_jump != 0 ==>
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: te_fc_jump == 0 ==>
      \result == &te_fc_perf_servers[\old(te_fc_jobs_num)] &&
      te_fc_perf_servers[\old(te_fc_jobs_num)].app.job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern tapi_perf_server *tapi_perf_server_create(tapi_perf_bench bench,
                                                 const tapi_perf_opts *options,
                                                 tapi_job_factory_t *factory);
#define tapi_perf_server_create(args_...) \
    TE_FC_CALL(tapi_perf_server_create(args_))

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires \valid_read(options);
    requires te_fc_room(te_fc_jobs_num);
    assigns te_fc_jump,
            te_fc_perf_clients[te_fc_jobs_num].app.job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: te_fc_jump != 0 ==>
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: te_fc_jump == 0 ==>
      \result == &te_fc_perf_clients[\old(te_fc_jobs_num)] &&
      te_fc_perf_clients[\old(te_fc_jobs_num)].app.job ==
        &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern tapi_perf_client *tapi_perf_client_create(tapi_perf_bench bench,
                                                 const tapi_perf_opts *options,
                                                 tapi_job_factory_t *factory);
#define tapi_perf_client_create(args_...) \
    TE_FC_CALL(tapi_perf_client_create(args_))

/*@ requires not_released: server == \null || te_fc_perf_usable(server);
    assigns te_fc_jobs[0 .. TE_FC_MAX - 1].te_fc_state, te_fc_jobs_owed;
    ensures others: \forall integer i; 0 <= i < TE_FC_MAX &&
      (server == \null || &te_fc_jobs[i] != \old(server->app.job)) ==>
      te_fc_jobs[i].te_fc_state == \old(te_fc_jobs[i].te_fc_state);
    ensures server == \null ==> te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures released: server != \null ==>
      server->app.job->te_fc_state == TE_FC_NONE &&
      te_fc_jobs_owed ==
        te_fc_released(\old(te_fc_jobs_owed),
                       \old(server->app.job->te_fc_state)); */
extern void tapi_perf_server_destroy(tapi_perf_server *server);

/*@ requires not_released: client == \null || te_fc_perf_usable(client);
    assigns te_fc_jobs[0 .. TE_FC_MAX - 1].te_fc_state, te_fc_jobs_owed;
    ensures others: \forall integer i; 0 <= i < TE_FC_MAX &&
      (client == \null || &te_fc_jobs[i] != \old(client->app.job)) ==>
      te_fc_jobs[i].te_fc_state == \old(te_fc_jobs[i].te_fc_state);
    ensures client == \null ==> te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures released: client != \null ==>
      client->app.job->te_fc_state == TE_FC_NONE &&
      te_fc_jobs_owed ==
        te_fc_released(\old(te_fc_jobs_owed),
                       \old(client->app.job->te_fc_state)); */
extern void tapi_perf_client_destroy(tapi_perf_client *client);

/*@ requires not_released: server == \null || te_fc_perf_usable(server);
    assigns \nothing;
    ensures server == \null ==> \result != 0; */
extern te_errno tapi_perf_server_start(tapi_perf_server *server);

/*@ requires not_released: client == \null || te_fc_perf_usable(client);
    assigns \nothing;
    ensures client == \null ==> \result != 0; */
extern te_errno tapi_perf_client_start(tapi_perf_client *client);

/*@ requires not_released: client == \null || te_fc_perf_usable(client);
    assigns \nothing;
    ensures client == \null ==> \result != 0; */
extern te_errno tapi_perf_client_wait(tapi_perf_client *client,
                                      int16_t timeout);

/* What is in reports is not known, numbers may be not finite */
/*@ requires not_released: te_fc_perf_usable(server);
    requires te_fc_str(tag);
    requires report == \null || \valid(report);
    assigns *report; */
extern te_errno tapi_perf_server_get_dump_check_report(
                    tapi_perf_server *server, const char *tag,
                    tapi_perf_report *report);

/*@ requires not_released: te_fc_perf_usable(client);
    requires te_fc_str(tag);
    requires report == \null || \valid(report);
    assigns *report; */
extern te_errno tapi_perf_client_get_dump_check_report(
                    tapi_perf_client *client, const char *tag,
                    tapi_perf_report *report);

/*@ requires not_released: te_fc_perf_usable(server);
    requires \valid_read(report);
    assigns \nothing; */
extern te_errno tapi_perf_server_report_mi_log(
                    const tapi_perf_server *server,
                    const tapi_perf_report *report);

/*@ requires not_released: te_fc_perf_usable(client);
    requires \valid_read(report);
    assigns \nothing; */
extern te_errno tapi_perf_client_report_mi_log(
                    const tapi_perf_client *client,
                    const tapi_perf_report *report);

#endif /* !__TE_FC_TAPI_PERFORMANCE_H__ */

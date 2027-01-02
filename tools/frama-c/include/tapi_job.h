/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: jobs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_JOB_H__
#define __TE_FC_TAPI_JOB_H__

#include_next "tapi_job.h"

#include <te_framac.h>
#include <te_string.h>
#include <rcf_rpc.h>

/* The type is opaque for tests, so the model defines it */
struct tapi_job_factory_t {
    int te_fc_state;
    rcf_rpc_server *te_fc_rpcs; /* NULL if it is not over RPC */
};

extern tapi_job_factory_t te_fc_factories[TE_FC_MAX];
extern int te_fc_factories_num;
extern int te_fc_factories_owed;

#define te_fc_factories_live(p_) \
    ((p_) != \null && \valid(p_) && (p_)->te_fc_state != TE_FC_NONE)

struct tapi_job_t {
    int te_fc_state;
    tapi_job_factory_t *te_fc_factory;
};

extern tapi_job_t te_fc_jobs[TE_FC_MAX];
extern int te_fc_jobs_num;
extern int te_fc_jobs_owed;

#define te_fc_jobs_live(p_) \
    ((p_) != \null && \valid(p_) && (p_)->te_fc_state != TE_FC_NONE)

/*
 * A job works through its factory and the RPC server of the factory, they
 * have to be destroyed after the job.
 */
#define te_fc_factory_usable(p_) \
    (te_fc_factories_live(p_) && \
     ((p_)->te_fc_rpcs == \null || te_fc_rpcs_live((p_)->te_fc_rpcs)))

/** A factory is not created, or it is the one which is created n'th */
#define te_fc_factory_nth(p_, n_) \
    ((p_) == \null || (p_) == &te_fc_factories[n_])

/** An application is not created, or its job is the one created n'th */
#define te_fc_app_nth(app_, n_) \
    ((app_) == \null || (app_)->job == &te_fc_jobs[n_])

#define te_fc_job_usable(p_) \
    (te_fc_jobs_live(p_) && \
     te_fc_factory_usable((p_)->te_fc_factory))

/*@ requires not_released: factory == \null || te_fc_factories_live(factory);
    assigns factory->te_fc_state, te_fc_factories_owed;
    ensures factory == \null ==>
      te_fc_factories_owed == \old(te_fc_factories_owed);
    ensures released: factory != \null ==>
      factory->te_fc_state == TE_FC_NONE &&
      te_fc_factories_owed ==
        te_fc_released(\old(te_fc_factories_owed),
                       \old(factory->te_fc_state)); */
extern void tapi_job_factory_destroy(tapi_job_factory_t *factory);

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires te_fc_str(program);
    requires \valid_read(argv);
    requires \valid(job);
    requires te_fc_room(te_fc_jobs_num);
    assigns *job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *job == \old(*job) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *job == &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_job_create(tapi_job_factory_t *factory,
                                const char *spawner,
                                const char *program,
                                const char **argv,
                                const char **env,
                                tapi_job_t **job);

/*
 * A job with a name may be left running, tapi_job_recreate() finds it in
 * another test, or it is stopped together with its RPC server. So a test does
 * not have to destroy it.
 */
/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires te_fc_str(program);
    requires name == \null || te_fc_str(name);
    requires \valid_read(argv);
    requires \valid(job);
    requires te_fc_room(te_fc_jobs_num);
    assigns *job,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *job == \old(*job) &&
      te_fc_jobs_num == \old(te_fc_jobs_num);
    ensures created: \result == 0 ==>
      *job == &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LINGERS &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_job_create_named(tapi_job_factory_t *factory,
                                      const char *name,
                                      const char *spawner,
                                      const char *program,
                                      const char **argv,
                                      const char **env,
                                      tapi_job_t **job);

/*@ requires not_released: te_fc_job_usable(job);
    assigns \nothing; */
extern te_errno tapi_job_set_autorestart(tapi_job_t *job,
                                         unsigned int value);

/*@ requires factory_not_released: te_fc_factory_usable(factory);
    requires identifier != \null;
    requires \valid(job);
    requires te_fc_room(te_fc_jobs_num);
    assigns *job,
            te_fc_jobs_owed,
            te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *job == \old(*job) &&
      te_fc_jobs_num == \old(te_fc_jobs_num) &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *job == &te_fc_jobs[\old(te_fc_jobs_num)] &&
      te_fc_jobs_num == \old(te_fc_jobs_num) + 1 &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
extern te_errno tapi_job_recreate(tapi_job_factory_t *factory,
                                  const void *identifier, tapi_job_t **job);

/*@ requires \valid_read(desc);
    requires \valid(desc->job_loc);
    requires job_not_set: *desc->job_loc == \null;
    requires desc->stdin_loc == \null || \valid(desc->stdin_loc);
    requires desc->stdout_loc == \null || \valid(desc->stdout_loc);
    requires desc->stderr_loc == \null || \valid(desc->stderr_loc);
    requires desc->filters == \null || \valid_read(desc->filters);
    assigns \nothing; */
extern void te_fc_job_simple_desc(const tapi_job_simple_desc_t *desc);

/* Contracts and not conditions: every condition doubles the ways to prove */

/*@ requires loc == \null || \valid(loc);
    assigns *loc;
    ensures loc != \null ==> *loc != \null; */
extern void te_fc_job_put_channel(tapi_job_channel_t **loc);

/*@ requires before ==> \valid_read(filter);
    assigns \nothing;
    ensures \result <==>
      before && (filter->use_stdout || filter->use_stderr); */
extern bool te_fc_job_filter_used(const tapi_job_simple_filter_t *filter,
                                  bool before);

/*@ requires used ==> \valid_read(filter);
    assigns \nothing;
    ensures used ==> \result == filter->filter_var;
    ensures !used ==> \result == \null; */
extern tapi_job_channel_t **te_fc_job_filter_loc(
                                const tapi_job_simple_filter_t *filter,
                                bool used);

/* Where to put filter num_, if it is there; before_ is for the previous one */
#define TE_FC_JOB_FILTER(filters_, before_, num_) \
    bool te_fc_used_ ## num_ =                                      \
        te_fc_job_filter_used((filters_) + (num_), before_);        \
    tapi_job_channel_t **te_fc_var_ ## num_ =                       \
        te_fc_job_filter_loc((filters_) + (num_), te_fc_used_ ## num_)

/*
 * It is expanded to creation of a job: WP can follow what is in the
 * description only this way, and only if it is read before the call. The
 * fifth filter and the next ones are left without a channel, that is their
 * use is not proved.
 */
#define tapi_job_simple_create(factory_, desc_...) \
    ({                                                              \
        const tapi_job_simple_desc_t *te_fc_desc_ = (desc_);        \
        const tapi_job_simple_filter_t *te_fc_filters_ =            \
            te_fc_desc_->filters;                                   \
        tapi_job_channel_t **te_fc_stdin_ = te_fc_desc_->stdin_loc; \
        tapi_job_channel_t **te_fc_stdout_ = te_fc_desc_->stdout_loc; \
        tapi_job_channel_t **te_fc_stderr_ = te_fc_desc_->stderr_loc; \
        TE_FC_JOB_FILTER(te_fc_filters_, te_fc_filters_ != NULL, 0); \
        TE_FC_JOB_FILTER(te_fc_filters_, te_fc_used_0, 1);          \
        TE_FC_JOB_FILTER(te_fc_filters_, te_fc_used_1, 2);          \
        TE_FC_JOB_FILTER(te_fc_filters_, te_fc_used_2, 3);          \
        te_errno te_fc_rc_;                                         \
                                                                    \
        te_fc_job_simple_desc(te_fc_desc_);                         \
        te_fc_rc_ = tapi_job_create(factory_, te_fc_desc_->spawner, \
                                    te_fc_desc_->program,           \
                                    te_fc_desc_->argv,              \
                                    te_fc_desc_->env,               \
                                    te_fc_desc_->job_loc);          \
        if (te_fc_rc_ == 0)                                         \
        {                                                           \
            te_fc_job_put_channel(te_fc_stdin_);                    \
            te_fc_job_put_channel(te_fc_stdout_);                   \
            te_fc_job_put_channel(te_fc_stderr_);                   \
            te_fc_job_put_channel(te_fc_var_0);                     \
            te_fc_job_put_channel(te_fc_var_1);                     \
            te_fc_job_put_channel(te_fc_var_2);                     \
            te_fc_job_put_channel(te_fc_var_3);                     \
        }                                                           \
        te_fc_rc_;                                                  \
    })

/*@ requires not_released: job == \null || te_fc_jobs_live(job);
    requires factory_not_released: job != \null ==>
      te_fc_job_usable(job);
    assigns job->te_fc_state, te_fc_jobs_owed;
    ensures job == \null ==>
      \result == 0 && te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures released: job != \null ==>
      job->te_fc_state == (\result == 0 ? TE_FC_NONE : TE_FC_LINGERS) &&
      te_fc_jobs_owed ==
        te_fc_released(\old(te_fc_jobs_owed), \old(job->te_fc_state)); */
extern te_errno tapi_job_destroy(tapi_job_t *job, int term_timeout_ms);

/*@ requires not_released: te_fc_job_usable(job);
    assigns \nothing; */
extern te_errno tapi_job_start(tapi_job_t *job);

/*@ requires not_released: te_fc_job_usable(job);
    assigns \nothing; */
extern te_errno tapi_job_kill(tapi_job_t *job, int signo);

/*@ requires not_released: te_fc_job_usable(job);
    assigns \nothing; */
extern te_errno tapi_job_killpg(tapi_job_t *job, int signo);

/*@ requires not_released: te_fc_job_usable(job);
    assigns \nothing; */
extern te_errno tapi_job_stop(tapi_job_t *job, int signo, int term_timeout_ms);

/*@ requires not_released: te_fc_job_usable(job);
    requires status == \null || \valid(status);
    assigns *status; */
extern te_errno tapi_job_wait(tapi_job_t *job, int timeout_ms,
                              tapi_job_status_t *status);

/*@ requires not_released: te_fc_job_usable(job);
    assigns te_fc_jump; */
extern bool tapi_job_is_running(tapi_job_t *job);

#define tapi_job_is_running(args_...) TE_FC_CALL(tapi_job_is_running(args_))

/*@ requires not_released: te_fc_job_usable(job);
    requires \valid(channels + (0 .. n_channels - 1));
    assigns channels[0 .. n_channels - 1];
    ensures \result == 0 ==> \forall integer i;
      0 <= i < n_channels ==> channels[i] != \null; */
extern te_errno tapi_job_alloc_input_channels(tapi_job_t *job,
                                              unsigned int n_channels,
                                              tapi_job_channel_t *
                                              channels[n_channels]);

/*@ requires not_released: te_fc_job_usable(job);
    requires \valid(channels + (0 .. n_channels - 1));
    assigns channels[0 .. n_channels - 1];
    ensures \result == 0 ==> \forall integer i;
      0 <= i < n_channels ==> channels[i] != \null; */
extern te_errno tapi_job_alloc_output_channels(tapi_job_t *job,
                                               unsigned int n_channels,
                                               tapi_job_channel_t *
                                               channels[n_channels]);

/*@ requires \valid_read(&channels[0]);
    requires no_channel: channels[0] != \null;
    requires filter == \null || \valid(filter);
    assigns *filter;
    ensures \result == 0 && filter != \null ==> *filter != \null;
    ensures \result != 0 && filter != \null ==> *filter == \old(*filter); */
extern te_errno tapi_job_attach_filter(tapi_job_channel_set_t channels,
                                       const char *filter_name,
                                       bool readable,
                                       te_log_level log_level,
                                       tapi_job_channel_t **filter);

/*@ requires filter != \null;
    requires te_fc_str(re);
    assigns \nothing; */
extern te_errno tapi_job_filter_add_regexp(tapi_job_channel_t *filter,
                                           const char *re,
                                           unsigned int extract);

/*@ requires channel != \null;
    requires te_fc_string_init(str);
    assigns \nothing; */
extern te_errno tapi_job_send(tapi_job_channel_t *channel,
                              const te_string *str);

/*@ requires \valid_read(&wait_set[0]);
    requires no_channel: wait_set[0] != \null;
    assigns \nothing; */
extern te_errno tapi_job_poll(const tapi_job_channel_set_t wait_set,
                              int timeout_ms);

/*@ requires \valid_read(&filters[0]);
    requires no_channel: filters[0] != \null;
    requires \valid(buffer);
    requires initialised: te_fc_string_init(&buffer->data);
    assigns buffer->channel, buffer->filter, buffer->dropped, buffer->eos,
            buffer->data.ptr, buffer->data.size, buffer->data.len;
    ensures te_fc_string(&buffer->data);
    ensures \result == 0 && !buffer->eos ==>
      te_fc_string_set(&buffer->data); */
extern te_errno tapi_job_receive(const tapi_job_channel_set_t filters,
                                 int timeout_ms,
                                 tapi_job_buffer_t *buffer);

/*@ requires \valid_read(&filters[0]);
    requires no_channel: filters[0] != \null;
    requires \valid(buffer);
    requires initialised: te_fc_string_init(&buffer->data);
    assigns buffer->channel, buffer->filter, buffer->dropped, buffer->eos,
            buffer->data.ptr, buffer->data.size, buffer->data.len,
            te_fc_jump;
    ensures te_fc_string(&buffer->data);
    ensures te_fc_jump == 0 && !buffer->eos ==>
      te_fc_string_set(&buffer->data); */
extern void tapi_job_simple_receive(const tapi_job_channel_set_t filters,
                                    int timeout_ms,
                                    tapi_job_buffer_t *buffer);
#define tapi_job_simple_receive(args_...) \
    TE_FC_CALL_VOID(tapi_job_simple_receive(args_))

/*
 * The value is overwritten: a string that had something is lost
 */
/*@ requires filter != \null;
    requires initialised: te_fc_string_init(val);
    requires empty: val->ptr == \null;
    assigns val->ptr, val->size, val->len;
    ensures \result == 0 ==> te_fc_string(val);
    ensures \result == 0 && val->len > 0 ==>
      \valid_read(val->ptr + (0 .. val->len));
    ensures \result != 0 ==> val->ptr == \null; */
extern te_errno tapi_job_receive_single(tapi_job_channel_t *filter,
                                        te_string *val, int timeout_ms);

#endif /* !__TE_FC_TAPI_JOB_H__ */

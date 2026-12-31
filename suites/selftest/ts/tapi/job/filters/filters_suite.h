#ifndef __FILTERS_SUITE_H__
#define __FILTERS_SUITE_H__ 1

#ifndef TEST_START_VARS
#define TEST_START_VARS TEST_START_ENV_VARS
#endif

#ifndef TEST_START_SPECIFIC
#define TEST_START_SPECIFIC TEST_START_ENV
#endif

#ifndef TEST_END_SPECIFIC
#define TEST_END_SPECIFIC TEST_END_ENV
#endif

#include "te_config.h"

#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "te_string.h"

/**
 * Create a job that writes a file to its standard output, with a filter
 * attached to the output.
 *
 * @param[in]  factory      Job factory.
 * @param[in]  path         Path to the file on the agent.
 * @param[in]  block_size   Block size of the output.
 * @param[in]  re           Regular expression of the filter.
 * @param[out] job          Location for the job.
 * @param[out] filter       Location for the filter.
 *
 * @return Status code.
 */
/*@ requires te_fc_factory_usable(factory);
    requires te_fc_str(path) && te_fc_str(re);
    requires \valid(job) && \valid(filter);
    requires \separated(job, filter, factory, &te_fc_jobs[te_fc_jobs_num]);
    requires *job == \null;
    requires te_fc_room(te_fc_jobs_num);
    assigns *job, *filter, te_fc_jobs_owed, te_fc_jobs_num,
            te_fc_jobs[te_fc_jobs_num].te_fc_state,
            te_fc_jobs[te_fc_jobs_num].te_fc_factory;
    ensures failed: \result != 0 ==>
      *job == \null && te_fc_jobs_owed == \old(te_fc_jobs_owed);
    ensures created: \result == 0 ==>
      *job == &te_fc_jobs[\old(te_fc_jobs_num)] && *filter != \null &&
      te_fc_jobs_owed == \old(te_fc_jobs_owed) + 1 &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_jobs[\old(te_fc_jobs_num)].te_fc_factory == factory; */
static inline te_errno
filters_create_dd_job(tapi_job_factory_t *factory, const char *path,
                      size_t block_size, const char *re,
                      tapi_job_t **job, tapi_job_channel_t **filter)
{
    tapi_job_channel_t *output_channel = NULL;
    te_string if_param = TE_STRING_INIT;
    te_string bs_param = TE_STRING_INIT;
    te_errno rc;

    te_string_append(&if_param, "if=%s", path);
    te_string_append(&bs_param, "bs=%zu", block_size);

    rc = tapi_job_simple_create(factory, &(tapi_job_simple_desc_t){
                .program = "/usr/bin/dd",
                .argv = (const char *[]){"dd", if_param.ptr, bs_param.ptr,
                                         NULL},
                .job_loc = job,
                .stdout_loc = &output_channel,
                .filters = TAPI_JOB_SIMPLE_FILTERS(
                    {.readable = true,
                     .use_stdout = true,
                     .re = re,
                     .extract = 0,
                     .filter_var = filter,
                    }),
            });

    te_string_free(&if_param);
    te_string_free(&bs_param);

    return rc;
}

/**
 * Check that the filter gets the expected data once and that the job
 * terminates successfully. If it is not so, the test fails.
 *
 * @param[in]  job          Started job.
 * @param[in]  filter       Filter of the job.
 * @param[in]  needle       Expected data.
 * @param[in]  needle_len   Length of the expected data.
 * @param[out] matched      Empty string for the matched data, the caller
 *                          has to free it.
 */
/*@ requires te_fc_job_usable(job) && filter != \null;
    requires \valid_read(needle + (0 .. needle_len - 1));
    requires \valid(matched) && te_fc_string_init(matched);
    requires matched->ptr == \null;
    assigns matched->ptr, matched->size, matched->len, te_fc_jump;
    ensures te_fc_string_init(matched);
    ensures same_data: matched->len == needle_len &&
      te_fc_same_bytes(needle, needle_len, 1, matched->ptr); */
static inline void
filters_check_job(tapi_job_t *job, tapi_job_channel_t *filter,
                  const char *needle, size_t needle_len, te_string *matched)
{
    tapi_job_status_t status;

    CHECK_RC(tapi_job_receive_single(filter, matched, -1));

    if (!te_compare_bufs(needle, needle_len, 1, matched->ptr, matched->len,
                         TE_LL_ERROR))
    {
        /*@ assert defect: matched->len != needle_len ||
              !te_fc_same_bytes(needle, needle_len, 1, matched->ptr); */
        TEST_VERDICT("Invalid matched string");
    }

    CHECK_RC(tapi_job_wait(job, -1, &status));

    if (status.type != TAPI_JOB_STATUS_EXITED || status.value != 0)
    {
        /*@ assert defect: status.type != TAPI_JOB_STATUS_EXITED ||
              status.value != 0; */
        TEST_VERDICT("The script did not terminate correctly");
    }

    /*@ assert objective_job: matched->len == needle_len &&
          te_fc_same_bytes(needle, needle_len, 1, matched->ptr) &&
          status.type == TAPI_JOB_STATUS_EXITED && status.value == 0; */
}

#endif /* __FILTERS_SUITE_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: test body and parameters
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_TEST_H__
#define __TE_FC_TAPI_TEST_H__

#include_next "tapi_test.h"

#include <te_framac_all.h>

/*@ assigns te_fc_jump, te_fc_passed,
            te_fc_rpcs_num, te_fc_rpcs_owed,
            te_fc_factories_num, te_fc_factories_owed,
            te_fc_jobs_num, te_fc_jobs_owed,
            te_fc_mi_num, te_fc_mi_owed;
    ensures te_fc_jump == 0 && te_fc_passed == 0;
    ensures te_fc_rpcs_num == 0 && te_fc_rpcs_owed == 0;
    ensures te_fc_factories_num == 0 && te_fc_factories_owed == 0;
    ensures te_fc_jobs_num == 0 && te_fc_jobs_owed == 0;
    ensures te_fc_mi_num == 0 && te_fc_mi_owed == 0; */
extern void te_fc_test_start(void);

/*@ requires leaked_rpc_server: te_fc_rpcs_owed == 0;
    requires leaked_job: te_fc_jobs_owed == 0;
    requires leaked_job_factory: te_fc_factories_owed == 0;
    requires leaked_mi_logger: te_fc_mi_owed == 0;
    requires false_pass: result == EXIT_SUCCESS ==> te_fc_passed != 0;
    assigns \nothing; */
extern void te_fc_test_end(int result);

/* Without it WP forgets all it knows after VSLEEP() and the like */
/*@ assigns \nothing;
    ensures \result < TE_MAX_SCALE; */
static inline unsigned int test_sleep_scale(void);

/* argc and argv are not shifted: the parameters do not depend on them */
#undef TEST_START
#define TEST_START \
    int rc;                                                         \
    int result = EXIT_FAILURE;                                      \
    TEST_START_VARS                                                 \
                                                                    \
    UNUSED(rc);                                                     \
    UNUSED(argc);                                                   \
    UNUSED(argv);                                                   \
    te_fc_test_start();                                             \
    TE_FC_NEXT_SCOPE                                                \
    TEST_START_SPECIFIC;                                            \
    TE_FC_NEXT_SCOPE                                                \
    TEST_STEP_RESET()

#undef TEST_END
#define TEST_END \
cleanup_specific:                                                   \
    TEST_END_SPECIFIC;                                              \
    te_fc_test_end(result);                                               \
    return result

/*
 * The label of the cleanup, this is where jumps change their meaning.
 * That is why "goto cleanup" is not to be written in a test.
 */
#define cleanup TE_FC_NEXT_SCOPE te_fc_cleanup

#undef CHECK_RC
#define CHECK_RC(expr_) \
    do {                                                            \
        if ((expr_) != 0)                                           \
            TEST_STOP;                                              \
    } while (0)

#undef CHECK_RC_VERDICT
#define CHECK_RC_VERDICT(expr_, verdict_...) \
    do {                                                            \
        if ((expr_) != 0)                                           \
            TEST_FAIL(verdict_);                                    \
    } while (0)

#undef CHECK_RC_ARTIFACT
#define CHECK_RC_ARTIFACT(expr_, artifact_...) \
    do {                                                            \
        if ((expr_) != 0)                                           \
        {                                                           \
            TEST_ARTIFACT(artifact_);                               \
            TEST_STOP;                                              \
        }                                                           \
    } while (0)

#undef CLEANUP_CHECK_RC
#define CLEANUP_CHECK_RC(expr_) \
    do {                                                            \
        if ((expr_) != 0)                                           \
            result = EXIT_FAILURE;                                  \
    } while (0)

/*
 * Parameters. If a mandatory one is missing or malformed the test is
 * terminated.
 */

/*@ requires te_fc_str(name);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *test_find_param(int argc, char *argv[], const char *name);

/*@ requires te_fc_str(name);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *test_get_param(int argc, char *argv[], const char *name);

/*@ requires te_fc_str(name);
    requires \valid_read(maps);
    assigns te_fc_jump;
    ensures in_map: te_fc_jump == 0 ==>
      \exists integer i; 0 <= i && \result == maps[i].num_val &&
        (\forall integer j; 0 <= j <= i ==> maps[j].str_val != \null); */
extern int test_get_enum_param(int argc, char **argv, const char *name,
                               const struct param_map_entry *maps);
#define test_get_enum_param(args_...) TE_FC_CALL(test_get_enum_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump;
    ensures te_fc_jump == 0 ==> te_fc_result_str(\result); */
extern const char *test_get_string_param(int argc, char **argv,
                                         const char *name);
#define test_get_string_param(args_...) \
    TE_FC_CALL(test_get_string_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump;
    ensures te_fc_jump == 0 ==>
      \result == \null || te_fc_result_str(\result); */
extern const char *test_get_opt_string_param(int argc, char **argv,
                                             const char *name);
#define test_get_opt_string_param(args_...) \
    TE_FC_CALL(test_get_opt_string_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern int test_get_int_param(int argc, char **argv, const char *name);
#define test_get_int_param(args_...) TE_FC_CALL(test_get_int_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern unsigned int test_get_uint_param(int argc, char **argv,
                                        const char *name);
#define test_get_uint_param(args_...) TE_FC_CALL(test_get_uint_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern int64_t test_get_int64_param(int argc, char **argv,
                                    const char *name);
#define test_get_int64_param(args_...) TE_FC_CALL(test_get_int64_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern uint64_t test_get_uint64_param(int argc, char **argv,
                                      const char *name);
#define test_get_uint64_param(args_...) \
    TE_FC_CALL(test_get_uint64_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump;
    ensures te_fc_jump == 0 ==> \is_finite(\result); */
extern double test_get_double_param(int argc, char **argv, const char *name);
#define test_get_double_param(args_...) \
    TE_FC_CALL(test_get_double_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern uintmax_t test_get_value_bin_unit_param(int argc, char **argv,
                                               const char *name);
#define test_get_value_bin_unit_param(args_...) \
    TE_FC_CALL(test_get_value_bin_unit_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern te_optional_uintmax_t test_get_opt_value_bin_unit_param(
                                int argc, char **argv, const char *name);
#define test_get_opt_value_bin_unit_param(args_...) \
    TE_FC_CALL(test_get_opt_value_bin_unit_param(args_))

/*
 * Values of all lists are here. They are never changed, neither by the
 * mocks nor, as they can only be read, by a test.
 */
extern char *te_fc_lists[TE_FC_POOL_SIZE];

/*
 * A list of @p len_ strings which TAPI returned. All elements of the array
 * are strings: provers find an element of it easier than one of the list.
 */
#define te_fc_result_list(list_, len_) \
    ((\exists integer k_; 0 <= k_ <= TE_FC_POOL_SIZE - (len_) && \
      (list_) == &te_fc_lists[k_]) && \
     \valid_read((list_) + (0 .. (len_) - 1)) && \
     (\forall integer n_; 0 <= n_ < TE_FC_POOL_SIZE ==> \
      te_fc_result_str(te_fc_lists[n_])))

/*@ requires te_fc_str(list);
    assigns \nothing;
    ensures \result >= 1; */
extern int te_fc_list_len(const char *list);

/*@ requires len >= 1;
    assigns \nothing;
    ensures te_fc_result_list(\result, len); */
extern char **te_fc_list(int len);

/*
 * The list is assigned here and not by the contract: then WP does not need
 * the address of the variable, and it is easier for provers.
 */
#define test_split_param_list(list_, sep_, array_p_) \
    ({                                                  \
        int te_fc_len_ = te_fc_list_len(list_);         \
                                                        \
        *(array_p_) = te_fc_list(te_fc_len_);           \
        te_fc_len_;                                     \
    })

/*@ requires te_fc_str(name);
    assigns te_fc_jump;
    ensures te_fc_jump == 0 ==> \is_finite(\result); */
extern double test_get_value_unit_param(int argc, char **argv,
                                        const char *name);
#define test_get_value_unit_param(args_...) \
    TE_FC_CALL(test_get_value_unit_param(args_))

/* Optional parameters: whether there is a value is not known */
/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern te_optional_uint_t test_get_opt_uint_param(
                int argc, char **argv, const char *name);
#define test_get_opt_uint_param(args_...) \
    TE_FC_CALL(test_get_opt_uint_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern te_optional_uintmax_t test_get_opt_uint64_param(
                int argc, char **argv, const char *name);
#define test_get_opt_uint64_param(args_...) \
    TE_FC_CALL(test_get_opt_uint64_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern te_optional_double_t test_get_opt_double_param(
                int argc, char **argv, const char *name);
#define test_get_opt_double_param(args_...) \
    TE_FC_CALL(test_get_opt_double_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern te_optional_double_t test_get_opt_value_unit_param(
                int argc, char **argv, const char *name);
#define test_get_opt_value_unit_param(args_...) \
    TE_FC_CALL(test_get_opt_value_unit_param(args_))

/*@ requires te_fc_str(name);
    assigns te_fc_jump; */
extern te_bool3 test_get_opt_bool3_param(
                int argc, char **argv, const char *name);
#define test_get_opt_bool3_param(args_...) \
    TE_FC_CALL(test_get_opt_bool3_param(args_))

/** What tapi_test_check_expected_result() compares */
/*@ axiomatic te_fc_expected_results {
      predicate te_fc_as_expected_by_value{L}(integer error_module,
                                              integer error_code,
                                              char *expected,
                                              integer rc, char *output)
        reads expected[0 ..], output[0 ..];
    } */
#define te_fc_as_expected(expected_, rc_, output_) \
    te_fc_as_expected_by_value((expected_)->error_module, \
                               (expected_)->error_code, \
                               (expected_)->output, rc_, output_)

/*@ assigns \nothing;
    ensures \result.output == \null || te_fc_result_str(\result.output); */
extern tapi_test_expected_result te_fc_expected_result(void);
#undef TEST_EXPECTED_RESULT_PARAM
#define TEST_EXPECTED_RESULT_PARAM(var_name_) te_fc_expected_result()

/*@ requires \valid_read(expected);
    requires expected->output == \null || te_fc_str(expected->output);
    requires output == \null || te_fc_str(output);
    assigns \nothing;
    ensures \result <==> te_fc_as_expected(expected, rc, output); */
extern bool tapi_test_check_expected_result(
                const tapi_test_expected_result *expected,
                te_errno rc, const char *output);

/*@ requires \valid_read(expected);
    requires expected->output == \null || te_fc_str(expected->output);
    assigns \nothing; */
extern bool tapi_test_check_expected_int_result(
                const tapi_test_expected_result *expected,
                te_errno rc, intmax_t ival);

/* How many values there are is not promised */
/*@ requires \valid(vec);
    requires vec->element_size > 0;
    assigns vec->data.ptr, vec->data.size, vec->data.len, te_fc_jump; */
extern void te_fc_get_params_vector(te_vec *vec);
#undef TEST_GET_PARAMS_VECTOR
#define TEST_GET_PARAMS_VECTOR(var_name_, accessor_, args_...) \
    TE_FC_CALL_VOID(te_fc_get_params_vector(&(var_name_)))

#endif /* !__TE_FC_TAPI_TEST_H__ */

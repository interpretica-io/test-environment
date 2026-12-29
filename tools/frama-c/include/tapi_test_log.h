/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: verdicts and artifacts
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_TEST_LOG_H__
#define __TE_FC_TAPI_TEST_LOG_H__

#include_next "tapi_test_log.h"

#include "te_framac.h"

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern void te_test_verdict(const char *file, unsigned int line,
                            unsigned int level, const char *fmt, ...);

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern void te_test_artifact(const char *file, unsigned int line,
                             unsigned int level, const char *fmt, ...);

/*@ assigns \nothing; */
extern void te_test_fail_state_update(const char *fmt, ...);

/*@ assigns \nothing; */
extern void te_test_fail_substate_update(const char *fmt, ...);

/*
 * The macros below are used many times in a test, so they are cut down to
 * what matters for the proof: a call to check the arguments and a jump.
 */
#undef TEST_STEP_RESET
#define TEST_STEP_RESET() do { } while (0)

#undef TEST_STEP
#define TEST_STEP(fs_...) te_test_fail_state_update(fs_)

#undef TEST_SUBSTEP
#define TEST_SUBSTEP(fs_...) te_test_fail_substate_update(fs_)

/*
 * All what a test knows when it gives a verdict is known here. If false can
 * be proved from it, the verdict is never given or the contracts contradict
 * each other.
 */
#ifdef TE_FC_PROBE
/*@ requires contradiction: \false;
    assigns \nothing; */
extern void te_fc_probe(void);
#else
#define te_fc_probe() do { } while (0)
#endif

/** Not zero if the test came to TEST_SUCCESS */
extern int te_fc_passed;

/*@ assigns te_fc_passed;
    ensures te_fc_passed == 1; */
extern void te_fc_test_passed(void);

#undef TEST_SUCCESS
#define TEST_SUCCESS \
    do {                                                            \
        te_fc_probe();                                              \
        te_fc_test_passed();                                        \
        TAPI_JMP_DO(0);                                             \
    } while (0)

#undef TEST_VERDICT
#define TEST_VERDICT(fmt_...) \
    do {                                                            \
        te_fc_probe();                                              \
        ERROR_VERDICT(fmt_);                                        \
        TEST_STOP;                                                  \
    } while (0)

#undef TEST_FAIL
#define TEST_FAIL(fmt_...) \
    do {                                                            \
        te_fc_probe();                                              \
        ERROR_VERDICT(fmt_);                                        \
        TEST_STOP;                                                  \
    } while (0)

#undef TEST_SKIP
#define TEST_SKIP(...) \
    do {                                                            \
        RING_VERDICT("" __VA_ARGS__);                               \
        TAPI_JMP_DO(TE_ESKIP);                                      \
    } while (0)

#endif /* !__TE_FC_TAPI_TEST_LOG_H__ */

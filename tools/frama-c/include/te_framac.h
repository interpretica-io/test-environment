/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: common definitions
 *
 * State of the objects TAPI hands out, predicates used by the contracts
 * and the model of jumps to the cleanup of a test.
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FRAMAC_H__
#define __TE_FRAMAC_H__

#ifndef __FRAMAC__
#error "The mocks are for Frama-C only, do not build tests with them"
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "te_defs.h"
#include "te_errno.h"

/** Number of objects of one kind the model has room for */
#define TE_FC_MAX 65536

/*
 * Objects TAPI hands out. All objects of a kind are in an array, a new one
 * takes the next element, so two objects are never the same and an element
 * is not used again. The state is in a field of the object.
 *
 * A release that failed leaves the object alive, but the test has done its
 * duty: this is not reported as a leak.
 *
 * te_fc_<kind>_num is the number of objects created so far,
 * te_fc_<kind>_owed is how many of them the test still has to release.
 */
#define TE_FC_NONE      0   /**< Is released */
#define TE_FC_LIVE      1   /**< Is to be released by the test */
#define TE_FC_LINGERS   2   /**< Release was tried and failed */

/** Not zero after a call which in reality jumps to the cleanup */
extern int te_fc_jump;

/**
 * Characters the strings from TAPI point to. They are never written by
 * the mocks: a mock that changes a string returns a pointer to some other
 * string in here.
 */
extern char te_fc_pool[];

/*
 * Terms used in the contracts. They are macros and not ACSL predicates:
 * this way most of the goals are solved by WP itself, while for a predicate
 * it needs a prover, which gets lost in tests of a real size.
 */

/** A string argument: not NULL and readable */
#define te_fc_str(s_) \
    ((s_) != \null && \valid_read(s_))

/** A string which TAPI returned */
#define te_fc_result_str(s_) \
    ((s_) != \null && valid_read_string(s_) && \
     (\exists integer k_; 0 <= k_ && (s_) == &te_fc_pool[k_]))

/** One more object can be created */
#define te_fc_room(num_) \
    (0 <= (num_) && (num_) < TE_FC_MAX)

/** Objects to release after a release */
#define te_fc_released(owed_, old_state_) \
    ((old_state_) == TE_FC_LIVE ? (owed_) - 1 : (owed_))

/*
 * Jumps.
 *
 * In TE a failed check makes longjmp() to the cleanup of the test, which
 * WP cannot follow. Here TE_FC_JUMP(rc) stands for the jump. What it does
 * depends on the place in the file, as the jump points of TE do:
 * - in a function before the test body it does not return, so a caller
 *   sees only the case of success;
 * - in TEST_START_SPECIFIC it is a goto to cleanup_specific;
 * - in the test body it is a goto to cleanup;
 * - in the cleanup no jump point is left, so tapi_jmp_do() logs an error
 *   and returns: the cleanup goes on.
 * The definitions are stacked here and TEST_START and the cleanup label
 * take the next one with pop_macro.
 */

/*@ assigns \nothing;
    ensures \false; */
extern void te_fc_no_return(int rc);

/*@ assigns te_fc_jump;
    ensures te_fc_jump == 0; */
extern void te_fc_jump_done(void);

/*@ assigns \nothing;
    ensures result != EXIT_SUCCESS && result != EXIT_FAILURE ==>
      \result == result;
    ensures result == EXIT_SUCCESS || result == EXIT_FAILURE ==>
      \result == (rc == 0 ? EXIT_SUCCESS :
                  rc == TE_ESKIP ? TE_EXIT_SKIP : EXIT_FAILURE); */
extern int te_fc_test_result(int result, int rc);

/* The cleanup */
#define TE_FC_JUMP(rc_) te_fc_jump_done()
#pragma push_macro("TE_FC_JUMP")
#undef TE_FC_JUMP

/* The test body */
#define TE_FC_JUMP(rc_) \
    do {                                                            \
        te_fc_jump_done();                                          \
        result = te_fc_test_result(result, rc_);                    \
        if (result == EXIT_SUCCESS)                                 \
            TEST_ON_JMP_DO_IF_SUCCESS;                              \
        else if (result == EXIT_FAILURE)                            \
            TEST_ON_JMP_DO_IF_FAILURE;                              \
        goto te_fc_cleanup;                                         \
    } while (0)
#pragma push_macro("TE_FC_JUMP")
#undef TE_FC_JUMP

/* TEST_START_SPECIFIC */
#define TE_FC_JUMP(rc_) \
    do {                                                            \
        te_fc_jump_done();                                          \
        result = (rc_) == TE_ESKIP ? TE_EXIT_SKIP : EXIT_FAILURE;   \
        goto cleanup_specific;                                      \
    } while (0)
#pragma push_macro("TE_FC_JUMP")
#undef TE_FC_JUMP

/* Functions before the test body */
#define TE_FC_JUMP(rc_) te_fc_no_return(rc_)

/** Go on to the next meaning of TE_FC_JUMP() */
#define TE_FC_NEXT_SCOPE _Pragma("pop_macro(\"TE_FC_JUMP\")")

/** Call a function that may jump and returns a value */
#define TE_FC_CALL(call_) \
    ({                                                              \
        __typeof__(call_) te_fc_ret_ = (call_);                     \
        if (te_fc_jump != 0)                                        \
            TE_FC_JUMP(TE_EFAIL);                                   \
        te_fc_ret_;                                                 \
    })

/** Call a function that may jump and returns nothing */
#define TE_FC_CALL_VOID(call_) \
    do {                                                            \
        call_;                                                      \
        if (te_fc_jump != 0)                                        \
            TE_FC_JUMP(TE_EFAIL);                                   \
    } while (0)

/*
 * Buffers passed as void *. WP counts memory in cells: an int is one cell
 * and not four bytes. So the size is given in elements of the type the test
 * has, and contracts of the functions check only the first cell.
 */

/*@ requires buffer_too_small: buf == \null || num == 0 ||
      \valid_read((char *)buf + (0 .. num - 1));
    assigns \nothing;
    ensures \result == buf; */
extern const void *te_fc_readable(const void *buf, size_t num);

/*@ requires buffer_too_small: buf == \null || num == 0 ||
      \valid((char *)buf + (0 .. num - 1));
    assigns \nothing;
    ensures \result == buf; */
extern void *te_fc_writable(void *buf, size_t num);

#define TE_FC_IN(buf_, size_) \
    te_fc_readable(buf_, (size_) / sizeof(*(buf_)))
#define TE_FC_OUT(buf_, size_) \
    te_fc_writable(buf_, (size_) / sizeof(*(buf_)))

/*
 * free() of Frama-C needs \freeable(), which WP cannot prove for memory
 * that came from a mock. Memory of this kind is not tracked: neither a
 * double free nor a leak of it is found.
 */
/*@ assigns \nothing; */
extern void te_fc_free(void *ptr);
#define free(ptr_) te_fc_free(ptr_)

/*
 * WP does not know the contents of literals (-wp-no-init-const), so
 * valid_read_string() of the standard contracts cannot be proved for them.
 */

/*@ requires te_fc_str(s1);
    requires te_fc_str(s2);
    assigns \nothing; */
extern int te_fc_strcmp(const char *s1, const char *s2);
#define strcmp(s1_, s2_) te_fc_strcmp(s1_, s2_)

/*@ requires te_fc_str(s1);
    requires te_fc_str(s2);
    assigns \nothing; */
extern int te_fc_strncmp(const char *s1, const char *s2, size_t n);
#define strncmp(s1_, s2_, n_) te_fc_strncmp(s1_, s2_, n_)

/*@ requires te_fc_str(haystack);
    requires te_fc_str(needle);
    assigns \nothing;
    ensures \result == \null || valid_read_string(\result); */
extern char *te_fc_strstr(const char *haystack, const char *needle);
#define strstr(haystack_, needle_) te_fc_strstr(haystack_, needle_)

#endif /* !__TE_FRAMAC_H__ */

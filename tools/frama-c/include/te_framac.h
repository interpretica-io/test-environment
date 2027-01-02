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
#include <limits.h>

#include "te_defs.h"
#include "te_errno.h"

/*
 * The original compares types with _Generic, and Frama-C refuses arrays of
 * constant pointers there. The compiler still checks it when TE is built.
 */
#undef TE_ARRAY_LEN
#define TE_ARRAY_LEN(array_) (sizeof(array_) / sizeof((array_)[0]))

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

/*
 * Error number without the module. There is no overflow in annotations, so
 * the macro would mean something else there: use te_fc_error() instead.
 */
/*@ logic integer te_fc_error(integer rc) = rc % 0x1000000; */

/*@ assigns \nothing;
    ensures \result == te_fc_error(rc); */
extern te_errno te_fc_get_error(te_errno rc);
#undef TE_RC_GET_ERROR
#define TE_RC_GET_ERROR(rc_) te_fc_get_error(rc_)

/** Not zero after a call which in reality jumps to the cleanup */
extern int te_fc_jump;

/**
 * Characters the strings from TAPI point to. They are never written by
 * the mocks: a mock that changes a string returns a pointer to some other
 * string in here.
 */
#define TE_FC_POOL_SIZE (1UL << 40)
extern char te_fc_pool[TE_FC_POOL_SIZE];

/*
 * Terms used in the contracts. They are macros and not ACSL predicates:
 * this way most of the goals are solved by WP itself, while for a predicate
 * it needs a prover, which gets lost in tests of a real size.
 */

/** A string argument: not NULL and readable */
#define te_fc_str(s_) \
    ((s_) != \null && \valid_read(s_))

/**
 * Memory which TAPI returned. WP forgets that a string is valid when a
 * function with local variables returns, but not this: use it in contracts
 * of helpers which give strings to their caller.
 */
#define te_fc_result_ptr(s_) \
    (\exists integer k_; 0 <= k_ < TE_FC_POOL_SIZE && (s_) == &te_fc_pool[k_])

/** The same about a buffer, all of it is there */
#define te_fc_result_buf(s_, len_) \
    (\exists integer k_; 0 <= k_ && k_ + (len_) <= TE_FC_POOL_SIZE && \
     (char *)(s_) == &te_fc_pool[k_])

/** The same about a string, all of it is there */
#define te_fc_result_text(s_) \
    (0 <= strlen(s_) && \
     \exists integer k_; 0 <= k_ && k_ + strlen(s_) < TE_FC_POOL_SIZE && \
     (s_) == &te_fc_pool[k_])

/** A string which TAPI returned */
#define te_fc_result_str(s_) \
    ((s_) != \null && valid_read_string(s_) && \
     (\exists integer k_; 0 <= k_ < TE_FC_POOL_SIZE && (s_) == &te_fc_pool[k_]))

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
 * Buffers passed as void *.
 *
 * WP keeps values of every type in a memory of its own: what is written
 * through char * is not seen through int *, and an old value would be
 * "proved" to be still there. So:
 * - bytes are char and uint8_t, run.sh makes them the same type;
 *   contracts tell what is in them;
 * - when a buffer of any other type is filled, all is forgotten that was
 *   known about it, in every type;
 * - void * is taken for bytes, but is forgotten in every type, too.
 *
 * WP counts memory in elements and not in bytes, so elements at both ends
 * of a buffer are checked with a read of their own type.
 */

/** The argument is a pointer to bytes */
#define TE_FC_BYTES(buf_) \
    _Generic((buf_),                                                \
             char *: true, const char *: true,                      \
             uint8_t *: true, const uint8_t *: true,                \
             void *: true, const void *: true,                      \
             default: false)

/** The argument is void * */
#define TE_FC_VOID(buf_) \
    _Generic((buf_), void *: true, const void *: true, default: false)

/** The argument with a type that can be dereferenced */
#define TE_FC_TYPED(buf_) \
    _Generic((buf_),                                                \
             void *: (char *)(buf_), const void *: (const char *)(buf_), \
             default: (buf_))

/** Index of the last element of a buffer of size_ bytes */
#define TE_FC_LAST(buf_, size_) \
    (((size_) - 1) / sizeof(*TE_FC_TYPED(buf_)))

/*@ requires buffer_too_small: buf == \null || size == 0 ||
      \valid_read((char *)buf + (0 .. size - 1));
    assigns \nothing; */
extern void te_fc_readable(const void *buf, size_t size);

/*@ requires buffer_too_small: buf == \null || size == 0 ||
      \valid((char *)buf + (0 .. size - 1));
    assigns \nothing; */
extern void te_fc_writable(void *buf, size_t size);

/** Something unknown is put into the memory */
/*@ assigns ((char *)buf)[0 .. size - 1],
            ((signed char *)buf)[0 .. size - 1],
            ((_Bool *)buf)[0 .. size - 1],
            ((short *)buf)[0 .. size - 1],
            ((unsigned short *)buf)[0 .. size - 1],
            ((int *)buf)[0 .. size - 1],
            ((unsigned int *)buf)[0 .. size - 1],
            ((long *)buf)[0 .. size - 1],
            ((unsigned long *)buf)[0 .. size - 1],
            ((long long *)buf)[0 .. size - 1],
            ((unsigned long long *)buf)[0 .. size - 1],
            ((float *)buf)[0 .. size - 1],
            ((double *)buf)[0 .. size - 1],
            ((void **)buf)[0 .. size - 1]; */
extern void te_fc_forget(void *buf, size_t size);

/** Check a buffer which is read by a function */
#define TE_FC_CHECK_IN(buf_, size_) \
    do {                                                            \
        if (TE_FC_BYTES(buf_))                                      \
        {                                                           \
            te_fc_readable(buf_, size_);                            \
        }                                                           \
        else if ((size_) != 0)                                      \
        {                                                           \
            __typeof__(*TE_FC_TYPED(buf_)) te_fc_first_ =           \
                TE_FC_TYPED(buf_)[0];                               \
            __typeof__(*TE_FC_TYPED(buf_)) te_fc_last_ =            \
                TE_FC_TYPED(buf_)[TE_FC_LAST(buf_, size_)];         \
                                                                    \
            UNUSED(te_fc_first_);                                   \
            UNUSED(te_fc_last_);                                    \
        }                                                           \
    } while (0)

/** Check a buffer which is filled by a function */
#define TE_FC_CHECK_OUT(buf_, size_) \
    do {                                                            \
        if (TE_FC_BYTES(buf_))                                      \
            te_fc_writable(buf_, size_);                            \
        else                                                        \
            TE_FC_CHECK_IN(buf_, size_);                            \
        if (!TE_FC_BYTES(buf_) || TE_FC_VOID(buf_))                 \
            te_fc_forget(buf_, size_);                              \
    } while (0)

/*
 * Arguments of a function which reads or fills a buffer. The pointer is not
 * NULL only for bytes: the contract has nothing to say about other types.
 */
#define TE_FC_IN(buf_, size_) \
    ({                                                              \
        TE_FC_CHECK_IN(buf_, size_);                                \
        TE_FC_BYTES(buf_) ? (const void *)(buf_) : NULL;            \
    })
#define TE_FC_OUT(buf_, size_) \
    ({                                                              \
        TE_FC_CHECK_OUT(buf_, size_);                               \
        TE_FC_BYTES(buf_) ? (void *)(buf_) : NULL;                  \
    })

/** n_ copies of exp_len_ bytes at exp_ are at buf_ */
#define te_fc_same_bytes(exp_, exp_len_, n_, buf_) \
    (\forall integer c_, i_; 0 <= c_ < (n_) && 0 <= i_ < (exp_len_) ==> \
     (buf_)[c_ * (exp_len_) + i_] == (exp_)[i_])

/*
 * The same for functions of libc. A comparison of anything but bytes gives
 * an unknown result.
 */

/*@ assigns \nothing; */
extern int te_fc_any(void);

/*@ requires \valid(dst + (0 .. n - 1));
    assigns dst[0 .. n - 1];
    ensures n > 0 ==> \forall integer i; 0 <= i < n ==>
      dst[i] == (uint8_t)c; */
extern void te_fc_memset(uint8_t *dst, int c, size_t n);
#define memset(dst_, c_, n_) \
    ({                                                              \
        TE_FC_CHECK_OUT(dst_, n_);                                  \
        if (TE_FC_BYTES(dst_))                                      \
            te_fc_memset((uint8_t *)(dst_), c_, n_);                \
        (void *)(dst_);                                             \
    })

/*@ requires \valid(dst + (0 .. n - 1));
    requires \valid_read(src + (0 .. n - 1));
    assigns dst[0 .. n - 1];
    ensures \forall integer i; 0 <= i < n ==>
      dst[i] == \old(src[i]); */
extern void te_fc_memmove(uint8_t *dst, const uint8_t *src, size_t n);
#define memmove(dst_, src_, n_) \
    ({                                                              \
        TE_FC_CHECK_IN(src_, n_);                                   \
        TE_FC_CHECK_OUT(dst_, n_);                                  \
        if (TE_FC_BYTES(dst_) && TE_FC_BYTES(src_))                 \
            te_fc_memmove((uint8_t *)(dst_), (const uint8_t *)(src_), n_); \
        else if (TE_FC_BYTES(dst_))                                 \
            te_fc_forget(dst_, n_);                                 \
        (void *)(dst_);                                             \
    })
#define memcpy(dst_, src_, n_) memmove(dst_, src_, n_)

/*@ requires \valid_read(s1 + (0 .. n - 1));
    requires \valid_read(s2 + (0 .. n - 1));
    assigns \nothing;
    ensures \result == 0 <==> te_fc_same_bytes(s1, n, 1, s2); */
extern int te_fc_memcmp(const uint8_t *s1, const uint8_t *s2, size_t n);

/** The argument is a pointer to flags */
#define TE_FC_FLAGS(buf_) \
    _Generic((buf_), bool *: true, const bool *: true, default: false)

/*@ requires \valid_read(s1 + (0 .. n - 1));
    requires \valid_read(s2 + (0 .. n - 1));
    assigns \nothing;
    ensures \result == 0 <==>
      \forall integer i; 0 <= i < n ==> s1[i] == s2[i]; */
extern int te_fc_memcmp_flags(const bool *s1, const bool *s2, size_t n);
#define memcmp(s1_, s2_, n_) \
    ({                                                              \
        TE_FC_CHECK_IN(s1_, n_);                                    \
        TE_FC_CHECK_IN(s2_, n_);                                    \
        TE_FC_BYTES(s1_) && TE_FC_BYTES(s2_) ?                      \
            te_fc_memcmp((const uint8_t *)(s1_),                    \
                         (const uint8_t *)(s2_), n_) :              \
        TE_FC_FLAGS(s1_) && TE_FC_FLAGS(s2_) ?                      \
            te_fc_memcmp_flags((const bool *)(s1_),                 \
                               (const bool *)(s2_), n_) :           \
            te_fc_any();                                            \
    })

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

/**
 * Tell provers that a literal of n characters is a string, they do not find
 * it out themselves in a large test. Only for run.sh -t. The function is
 * proved in the self-test, it is not trusted:
 * //@ ghost te_fc_literal(name, 4);
 */
/*@ ghost
    /@ requires end: \valid_read(s + (0 .. n)) && s[n] == 0;
       assigns \nothing;
       ensures valid_read_string(s);
       ensures strlen(s) <= n; @/
    static void
    te_fc_literal(const char *s, size_t n)
    {
        /@ assert length: 0 <= strlen(s) <= n; @/
        return;
    }
*/

/*
 * The strings are the same now. What is in them is not known, only that it
 * may change together with the characters.
 */
/*@ axiomatic te_fc_strings {
      predicate te_fc_same_str{L}(char *s1, char *s2)
        reads s1[0 ..], s2[0 ..];
    } */

/*@ requires te_fc_str(s1);
    requires te_fc_str(s2);
    assigns \nothing;
    ensures \result == 0 <==> te_fc_same_str(s1, s2); */
extern int te_fc_strcmp(const char *s1, const char *s2);
#define strcmp(s1_, s2_) te_fc_strcmp(s1_, s2_)

/** The first n characters are the same, or the strings end before */
/*@ axiomatic te_fc_string_starts {
      predicate te_fc_same_strn{L}(char *s1, char *s2, integer n)
        reads s1[0 .. n - 1], s2[0 .. n - 1];
    } */

/*@ requires te_fc_str(s1);
    requires te_fc_str(s2);
    assigns \nothing;
    ensures \result == 0 <==> te_fc_same_strn(s1, s2, n);
    ensures \result == 0 && valid_read_string(s1) &&
      valid_read_string(s2) && n <= strlen(s2) ==> n <= strlen(s1); */
extern int te_fc_strncmp(const char *s1, const char *s2, size_t n);
#define strncmp(s1_, s2_, n_) te_fc_strncmp(s1_, s2_, n_)

/*@ requires te_fc_str(haystack);
    requires te_fc_str(needle);
    assigns \nothing;
    ensures \result == \null ||
      (valid_read_string(\result) &&
       \base_addr(\result) == \base_addr(haystack) &&
       0 <= \result - haystack <= INT_MAX);
    ensures \result != \null && valid_read_string(needle) ==>
      strlen(needle) <= strlen(\result);
    ensures \result != \null && valid_read_string(haystack) ==>
      strlen(\result) <= strlen(haystack); */
extern char *te_fc_strstr(const char *haystack, const char *needle);
#define strstr(haystack_, needle_) te_fc_strstr(haystack_, needle_)

/*@ requires te_fc_str(s);
    assigns \nothing;
    ensures \result == \null ||
      (valid_read_string(\result) && *\result == (char)c &&
       \base_addr(\result) == \base_addr(s) &&
       0 <= \result - s <= INT_MAX); */
extern char *te_fc_strrchr(const char *s, int c);
#define strrchr(s_, c_) te_fc_strrchr(s_, c_)

/*
 * Only for strings from TAPI: a call with NULL changes the string given
 * before, and it is not known which one it was.
 */
/*@ requires from_tapi: str == \null || te_fc_result_str(str);
    requires te_fc_str(delim);
    assigns te_fc_pool[0 .. TE_FC_POOL_SIZE - 1];
    ensures str != \null ==> valid_read_string(str) && strlen(str) < SIZE_MAX;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_fc_strtok(char *str, const char *delim);
#define strtok(str_, delim_) te_fc_strtok(str_, delim_)

/*@ requires te_fc_str(name);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_fc_getenv(const char *name);
#define getenv(name_) te_fc_getenv(name_)

/*@ requires te_fc_str(template) && \valid(template);
    assigns template[0 ..];
    ensures \result >= -1; */
extern int te_fc_mkstemp(char *template);
#define mkstemp(template_) te_fc_mkstemp(template_)

/*@ requires valid_fd: fd >= 0;
    assigns \nothing; */
extern int te_fc_close(int fd);
#define close(fd_) te_fc_close(fd_)

/* It is an inline function with a loop inside, WP cannot see through it */
/*@ requires min <= max;
    assigns \nothing;
    ensures min <= \result <= max; */
extern int te_fc_rand_range(int min, int max);
#define rand_range(min_, max_) te_fc_rand_range(min_, max_)

/* The one of libc changes a variable that a loop would have to mention */
/*@ assigns \nothing;
    ensures 0 <= \result <= RAND_MAX; */
extern int te_fc_rand(void);
#define rand() te_fc_rand()

/* Only arrays of intmax_t are sorted by tests. The order is not promised. */
/*@ requires num == 0 || \valid(base + (0 .. num - 1));
    requires size == sizeof(*base);
    assigns base[0 .. num - 1]; */
extern void te_fc_qsort(intmax_t *base, size_t num, size_t size,
                        int (*compar)(const void *v1, const void *v2));
#define qsort(args_...) te_fc_qsort(args_)

/*
 * Threads. What the function of a thread demands from its argument is not
 * checked here, so the test should assert it before the call.
 */
#include <pthread.h>

/*@ requires \valid(thread);
    assigns *thread; */
extern int te_fc_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                                void *(*start_routine)(void *), void *arg);
#define pthread_create(args_...) te_fc_pthread_create(args_)

/*@ requires \valid(retval);
    assigns *retval; */
extern int te_fc_pthread_join(pthread_t thread, void **retval);
#define pthread_join(args_...) te_fc_pthread_join(args_)

/* It is an inline function with a huge switch */
/*@ assigns \nothing;
    ensures err == 0 <==> \result == 0; */
extern te_errno te_fc_rc_os2te(int err);
#define te_rc_os2te(err_) te_fc_rc_os2te(err_)

/** What te_fc_error() means, for ghost code: it cannot call functions */
#define TE_FC_GHOST_ERROR(rc_) ((rc_) % 0x1000000)

#endif /* !__TE_FRAMAC_H__ */

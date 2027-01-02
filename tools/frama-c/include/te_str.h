/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: helpers for strings
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_STR_H__
#define __TE_FC_TE_STR_H__

#define te_str_is_null_or_empty te_fc_real_te_str_is_null_or_empty
#define te_str_empty_if_null te_fc_real_te_str_empty_if_null
#define te_str_strip_prefix te_fc_real_te_str_strip_prefix
#include_next "te_str.h"
#undef te_str_strip_prefix
#undef te_str_is_null_or_empty
#undef te_str_empty_if_null

#include <te_framac.h>

/*@ requires str == \null || te_fc_str(str);
    assigns \nothing;
    ensures \result <==> (str == \null || *str == '\0'); */
extern bool te_str_is_null_or_empty(const char *str);

/*@ requires str == \null || te_fc_str(str);
    assigns \nothing;
    ensures str != \null ==> \result == str;
    ensures te_fc_str(\result); */
extern const char *te_str_empty_if_null(const char *str);

/** What te_str_strip_prefix() finds */
/*@ axiomatic te_fc_prefixes {
      predicate te_fc_has_prefix{L}(char *str, char *prefix)
        reads str[0 ..], prefix[0 ..];
    } */

/*@ requires te_fc_str(str) && te_fc_str(prefix);
    assigns \nothing;
    ensures \result != \null <==> te_fc_has_prefix(str, prefix);
    ensures \result != \null ==> valid_read_string(\result) &&
      strlen(\result) < SIZE_MAX; */
extern const char *te_str_strip_prefix(const char *str, const char *prefix);

/*
 * What is found is not promised, it is what tests of these functions check.
 * As in TE, the location is set to NULL after a failure, too.
 */
/*@ requires te_fc_str(str);
    requires seps == \null || te_fc_str(seps);
    requires result == \null || \valid(result);
    assigns *result;
    ensures result != \null ==>
      *result == \null || valid_read_string(*result); */
extern te_errno te_strpbrk_balanced(const char *str, char opening,
                                    char closing, char escape,
                                    const char *seps, const char **result);

/*@ requires te_fc_str(str);
    requires seps == \null || te_fc_str(seps);
    requires result == \null || \valid(result);
    assigns *result;
    ensures result != \null ==>
      *result == \null || valid_read_string(*result); */
extern te_errno te_strpbrk_rev_balanced(const char *str, char opening,
                                        char closing, char escape,
                                        const char *seps,
                                        const char **result);

/* The result is not set after a failure */
/*@ requires te_fc_str(v1) && te_fc_str(v2);
    requires \valid(res);
    assigns *res;
    ensures \result == 0 ==> \initialized(res); */
extern te_errno te_str_compare_versions(const char *v1, const char *v2,
                                        int *res);

/* It is taken for granted that the format can be printed */
/*@ requires size > 0 && \valid(dst + (0 .. size - 1));
    requires fmt_not_null: te_fc_str(fmt);
    assigns dst[0 .. size - 1];
    ensures valid_read_string(dst); */
extern te_errno te_snprintf(char *dst, size_t size, const char *fmt, ...);

#undef TE_SNPRINTF
#define TE_SNPRINTF(dst_, size_, fmt_...) te_snprintf(dst_, size_, fmt_)

/*@ requires first == \null || te_fc_str(first);
    requires second == \null || te_fc_str(second);
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *te_str_concat(const char *first, const char *second);

/* The result is not changed after a failure */
/*@ requires te_fc_str(str);
    requires \valid(value);
    assigns *value;
    ensures \result != 0 ==> *value == \old(*value); */
extern te_errno te_strtoumax(const char *str, int base, uintmax_t *value);

/** What te_str_is_equal_nospace() compares */
/*@ axiomatic te_fc_nospace {
      predicate te_fc_same_nospace{L}(char *str1, char *str2)
        reads str1[0 ..], str2[0 ..];
    } */

/*@ requires te_fc_str(str1) && te_fc_str(str2);
    assigns \nothing;
    ensures \result <==> te_fc_same_nospace(str1, str2); */
extern bool te_str_is_equal_nospace(const char *str1, const char *str2);

/* How long the prefix is, is not promised: there is a test of it */
/*@ requires str1 == \null || te_fc_str(str1);
    requires str2 == \null || te_fc_str(str2);
    assigns \nothing; */
extern size_t te_str_common_prefix(const char *str1, const char *str2);

/*@ requires te_fc_str(str);
    requires \valid(value);
    assigns *value; */
extern te_errno te_strtoul(const char *str, int base,
                           unsigned long int *value);

/*@ requires te_fc_str(str);
    requires value == \null || \valid(value);
    assigns value[0 .. (value == \null ? -1 : 0)]; */
extern te_errno te_strtoui(const char *str, int base, unsigned int *value);

/* The real one is an inline function without a contract */
/*@ requires s1 == \null || te_fc_str(s1);
    requires s2 == \null || te_fc_str(s2);
    assigns \nothing;
    ensures \result == 0 <==>
      (s1 == \null && s2 == \null) ||
      (s1 != \null && s2 != \null && te_fc_same_str(s1, s2)); */
extern int te_fc_strcmp_null(const char *s1, const char *s2);
#define strcmp_null(s1_, s2_) te_fc_strcmp_null(s1_, s2_)

#endif /* !__TE_FC_TE_STR_H__ */

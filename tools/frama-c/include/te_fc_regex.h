/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: regular expressions
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_REGEX_H__
#define __TE_FC_REGEX_H__

#include <regex.h>

#include <te_framac.h>

/** What the last regexec() returned */
extern int te_fc_regexec_rc;

/*@ requires \valid(preg);
    requires te_fc_str(pattern);
    assigns *preg; */
extern int te_fc_regcomp(regex_t *preg, const char *pattern, int cflags);
#define regcomp(preg_, pattern_, flags_) \
    te_fc_regcomp(preg_, pattern_, flags_)

/*@ requires \valid_read(preg);
    requires valid_read_string(str);
    requires matches_not_supported: nmatch == 0;
    assigns te_fc_regexec_rc;
    ensures \result == te_fc_regexec_rc; */
extern int te_fc_regexec(const regex_t *preg, const char *str, size_t nmatch,
                         regmatch_t *pmatch, int eflags);
#define regexec(preg_, str_, nmatch_, pmatch_, flags_) \
    te_fc_regexec(preg_, str_, nmatch_, pmatch_, flags_)

/*@ requires \valid(preg);
    assigns *preg; */
extern void te_fc_regfree(regex_t *preg);
#define regfree(preg_) te_fc_regfree(preg_)

#endif /* !__TE_FC_REGEX_H__ */

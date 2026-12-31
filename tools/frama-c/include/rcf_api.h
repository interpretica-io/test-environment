/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: Test Agents
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_RCF_API_H__
#define __TE_FC_RCF_API_H__

#include_next "rcf_api.h"

#include "te_framac.h"

/*@ requires te_fc_str(ta_name);
    requires \valid(session);
    assigns *session; */
extern te_errno rcf_ta_create_session(const char *ta_name, int *session);

/*@ requires \valid(len);
    requires buffer_too_small: \valid(buf + (0 .. *len - 1));
    assigns buf[0 .. *len - 1], *len;
    ensures \result == 0 && *len > 0 ==> valid_read_string(buf); */
extern te_errno rcf_get_ta_list(char *buf, size_t *len);

/*@ requires te_fc_str(ta_name);
    requires te_fc_str(rfile) && te_fc_str(lfile);
    assigns \nothing; */
extern te_errno rcf_ta_get_file(const char *ta_name, int session,
                                const char *rfile, const char *lfile);

/*@ requires csaps == \null || n_csaps == 0 ||
      \valid(csaps + (0 .. n_csaps - 1));
    assigns csaps[0 .. n_csaps - 1].status; */
extern te_errno rcf_trpoll(rcf_trpoll_csap *csaps, unsigned int n_csaps,
                           unsigned int timeout);

/*@ requires te_fc_str(ta_name) && te_fc_str(rfile);
    assigns \nothing; */
extern te_errno rcf_ta_del_file(const char *ta_name, int session,
                                const char *rfile);

/*@ requires \valid(total);
    assigns *total;
    ensures *total >= 0; */
extern te_errno te_fc_ta_count(int *total);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_fc_ta_name(int i);

/** How many agents rcf_foreach_ta() has found */
extern int te_fc_ta_total;

/*
 * It calls the function itself, see tapi_cache_find(). The number of agents
 * for which it is done already is te_fc_calls_.
 */
#define rcf_foreach_ta(cb_, cookie_) \
    ({                                                              \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ = te_fc_ta_count(&te_fc_ta_total);       \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_ta_total;          \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_ta_total - te_fc_calls_; */          \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_ta_total)     \
        {                                                           \
            te_fc_rc_ = cb_(te_fc_ta_name(te_fc_calls_), cookie_);  \
            if (te_fc_rc_ != 0)                                     \
                break;                                              \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_;                                                  \
    })

/* CSAP_INVALID_HANDLE is allowed, nothing is done then */
/*@ requires te_fc_str(ta_name);
    assigns \nothing; */
extern te_errno rcf_ta_csap_destroy(const char *ta_name, int session,
                                    csap_handle_t csap_id);

/*@ requires te_fc_str(name) && te_fc_str(type);
    requires te_fc_str(rcflib) && te_fc_str(confstr);
    assigns \nothing; */
extern te_errno rcf_add_ta(const char *name, const char *type,
                           const char *rcflib, const char *confstr,
                           unsigned int flags);

/*@ requires te_fc_str(name);
    assigns \nothing; */
extern te_errno rcf_del_ta(const char *name);

#endif /* !__TE_FC_RCF_API_H__ */

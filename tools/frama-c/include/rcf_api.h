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

#endif /* !__TE_FC_RCF_API_H__ */

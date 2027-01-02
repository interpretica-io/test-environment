/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ETS
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_ETS_H__
#define __TE_FC_TAPI_CFG_ETS_H__

#include_next "tapi_cfg_ets.h"

#include <te_framac.h>
#include <conf_api.h>

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(present);
    assigns *present, te_fc_cfg_state;
    ensures \result == 0 ==> *present == 0 || *present == 1; */
extern te_errno tapi_cfg_ets_is_present(const char *ta, const char *if_name,
                                        bool *present);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(ets);
    assigns *ets, te_fc_cfg_state;
    ensures ets->config.willing == 0 || ets->config.willing == 1;
    ensures ets->cbs == 0 || ets->cbs == 1; */
extern te_errno tapi_cfg_ets_get(const char *ta, const char *if_name,
                                 tapi_dcb_ets_state *ets);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid_read(ets);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ets_set(const char *ta, const char *if_name,
                                 const tapi_dcb_ets_config *ets);

/** The same for Traffic Classes */
#define te_fc_same_ets_tcs(a_, b_) \
    (te_fc_same_bytes(&(b_)->tc_bw[0], TAPI_DCB_NUM_TCS_MAX, 1, \
                      &(a_)->tc_bw[0]) && \
     te_fc_same_bytes(&(b_)->tc_tsa[0], TAPI_DCB_NUM_TCS_MAX, 1, \
                      &(a_)->tc_tsa[0]) && \
     te_fc_same_bytes(&(b_)->prio_tc[0], TAPI_DCB_NUM_PRIORITIES, 1, \
                      &(a_)->prio_tc[0]))

/** What tapi_dcb_ets_config_equal() compares */
#define te_fc_same_ets(a_, b_) \
    ((a_)->willing == (b_)->willing && te_fc_same_ets_tcs(a_, b_))

/* It is an inline function */
/*@ requires \valid_read(a) && \valid_read(b);
    assigns \nothing;
    ensures \result <==> te_fc_same_ets(a, b); */
extern bool te_fc_ets_equal(const tapi_dcb_ets_config *a,
                            const tapi_dcb_ets_config *b);
#define tapi_dcb_ets_config_equal(a_, b_) te_fc_ets_equal(a_, b_)

#endif /* !__TE_FC_TAPI_CFG_ETS_H__ */

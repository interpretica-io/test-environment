/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: PFC
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_PFC_H__
#define __TE_FC_TAPI_CFG_PFC_H__

#include_next "tapi_cfg_pfc.h"

#include <te_framac.h>
#include <conf_api.h>

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(present);
    assigns *present, te_fc_cfg_state;
    ensures \result == 0 ==> *present == 0 || *present == 1; */
extern te_errno tapi_cfg_pfc_is_present(const char *ta, const char *if_name,
                                        bool *present);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(pfc);
    assigns *pfc, te_fc_cfg_state;
    ensures pfc->config.mbc == 0 || pfc->config.mbc == 1;
    ensures \forall integer i; 0 <= i < TAPI_DCB_NUM_PRIORITIES ==>
      pfc->config.pfc_en[i] == 0 || pfc->config.pfc_en[i] == 1; */
extern te_errno tapi_cfg_pfc_get(const char *ta, const char *if_name,
                                 tapi_dcb_pfc_state *pfc);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid_read(pfc);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_pfc_set(const char *ta, const char *if_name,
                                 const tapi_dcb_pfc_config *pfc);

#endif /* !__TE_FC_TAPI_CFG_PFC_H__ */

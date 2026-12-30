/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: DCBX mode of an interface
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_DCBX_H__
#define __TE_FC_TAPI_CFG_DCBX_H__

#include_next "tapi_cfg_dcbx.h"

#include "te_framac.h"
#include "conf_api.h"

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(present);
    assigns *present, te_fc_cfg_state;
    ensures \result == 0 ==> *present == 0 || *present == 1; */
extern te_errno tapi_cfg_dcbx_is_present(const char *ta, const char *if_name,
                                         bool *present);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(dcbx);
    assigns *dcbx, te_fc_cfg_state; */
extern te_errno tapi_cfg_dcbx_get(const char *ta, const char *if_name,
                                  tapi_dcb_dcbx_state *dcbx);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_dcbx_set(const char *ta, const char *if_name,
                                  tapi_dcb_dcbx_state dcbx);

#endif /* !__TE_FC_TAPI_CFG_DCBX_H__ */

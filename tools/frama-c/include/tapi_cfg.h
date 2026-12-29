/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: configuration of Test Agents
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_H__
#define __TE_FC_TAPI_CFG_H__

#include_next "tapi_cfg.h"

#include "te_framac.h"
#include "conf_api.h"

/*@ requires te_fc_str(agent);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_add_new_user(const char *agent, int uid);

/*@ requires te_fc_str(agent);
    requires added == \null || \valid(added);
    assigns *added, te_fc_cfg_state;
    ensures \result != 0 && added != \null ==> !*added; */
extern te_errno tapi_cfg_add_user_if_needed(const char *agent, int uid,
                                            bool *added);

/*@ requires te_fc_str(agent);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_del_user(const char *agent, int uid);

#endif /* !__TE_FC_TAPI_CFG_H__ */

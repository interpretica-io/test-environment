/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: PHY
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_PHY_H__
#define __TE_FC_TAPI_CFG_PHY_H__

#include_next "tapi_cfg_phy.h"

#include <te_framac.h>
#include <conf_api.h>

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(state);
    assigns *state, te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_state_get(const char *ta, const char *if_name,
                                int *state);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(state);
    assigns *state, te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_autoneg_oper_get(const char *ta,
                                              const char *if_name,
                                int *state);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(state);
    assigns *state, te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_duplex_oper_get(const char *ta,
                                             const char *if_name,
                                int *state);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(speed);
    assigns *speed, te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_speed_oper_get(const char *ta, const char *if_name,
                                int *speed);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_autoneg_admin_set(const char *ta,
                                               const char *if_name,
                                int state);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_duplex_admin_set(const char *ta,
                                              const char *if_name,
                                int state);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_speed_admin_set(const char *ta,
                                             const char *if_name,
                                int speed);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_advertise_mode(const char *ta, const char *if_name,
                                int speed, int duplex, bool state);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_phy_commit(const char *ta, const char *if_name);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(state);
    assigns *state, te_fc_cfg_state;
    ensures \result == 0 ==> *state == 0 || *state == 1; */
extern te_errno tapi_cfg_phy_is_mode_advertised(const char *ta,
                                                const char *if_name,
                                                int speed, int duplex,
                                                bool *state);

#endif /* !__TE_FC_TAPI_CFG_PHY_H__ */

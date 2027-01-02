/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: networks of the testbed
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_NET_H__
#define __TE_FC_TAPI_CFG_NET_H__

#include_next "tapi_cfg_net.h"

#include <te_framac.h>
#include <conf_api.h>

/*@ assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_net_all_up(bool force);

/*@ assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_net_all_assign_ip(unsigned int af);

/*@ assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_net_reserve_all(void);

/*@ assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_net_nodes_update_pci_fn_to_interface(
                    enum net_node_type type);

#endif /* !__TE_FC_TAPI_CFG_NET_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: neighbours
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_ROUTE_GW_H__
#define __TE_FC_TAPI_ROUTE_GW_H__

#include_next "tapi_route_gw.h"

#include "te_framac.h"

/*@ requires te_fc_str(ta_src) && te_fc_str(ifname_src);
    requires ta_dest == \null || te_fc_str(ta_dest);
    requires ifname_dest == \null || te_fc_str(ifname_dest);
    requires addr_dest == \null || \valid_read((char *)addr_dest);
    requires link_addr_dest == \null ||
      \valid_read((uint8_t *)link_addr_dest + (0 .. 5));
    assigns \nothing; */
extern te_errno tapi_update_arp(const char *ta_src, const char *ifname_src,
                                const char *ta_dest,
                                const char *ifname_dest,
                                const struct sockaddr *addr_dest,
                                const void *link_addr_dest, bool is_static);

#endif /* !__TE_FC_TAPI_ROUTE_GW_H__ */

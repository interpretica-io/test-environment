/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: socket addresses
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_SOCKADDR_H__
#define __TE_FC_TAPI_SOCKADDR_H__

#include_next "tapi_sockaddr.h"

#include <te_framac.h>
#include <rcf_rpc.h>

/*@ requires not_released: te_fc_rpcs_live(pco);
    requires \valid(p_port);
    assigns *p_port; */
extern te_errno tapi_allocate_port_htons(rcf_rpc_server *pco,
                                         uint16_t *p_port);

#endif /* !__TE_FC_TAPI_SOCKADDR_H__ */

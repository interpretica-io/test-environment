/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: names of socket constants
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_RPC_SYS_SOCKET_H__
#define __TE_FC_TE_RPC_SYS_SOCKET_H__

#include_next "te_rpc_sys_socket.h"

#include <te_framac.h>

/*@ assigns \nothing; */
extern rpc_socket_addr_family addr_family_h2rpc(int addr_family);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *addr_family_rpc2str(rpc_socket_addr_family addr_family);

/*@ assigns \nothing; */
extern int proto_rpc2h(rpc_socket_proto proto);

#endif /* !__TE_FC_TE_RPC_SYS_SOCKET_H__ */

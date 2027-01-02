/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: errors of remote calls
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_RPC_ERRNO_H__
#define __TE_FC_TE_RPC_ERRNO_H__

#include_next "te_rpc_errno.h"

#include <te_framac.h>

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *errno_rpc2str(rpc_errno e);

/*@ assigns \nothing; */
extern rpc_errno errno_h2rpc(int host_errno);

#endif /* !__TE_FC_TE_RPC_ERRNO_H__ */

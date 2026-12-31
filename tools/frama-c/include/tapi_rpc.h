/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: checks of sockets
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_H__
#define __TE_FC_TAPI_RPC_H__

#include_next "tapi_rpc.h"

#include "te_framac.h"
#include "rcf_rpc.h"

/*@ requires \valid(answer);
    requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns *answer, rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump,
            te_fc_jump;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_get_rw_ability(bool *answer, rcf_rpc_server *rpcs, int s,
                              int timeout, char *type);
#define rpc_get_rw_ability(args_...) TE_FC_CALL(rpc_get_rw_ability(args_))

#endif /* !__TE_FC_TAPI_RPC_H__ */

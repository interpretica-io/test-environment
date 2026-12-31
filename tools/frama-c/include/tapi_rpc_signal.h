/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: signals and waiting for processes over RPC
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_SIGNAL_H__
#define __TE_FC_TAPI_RPC_SIGNAL_H__

#include_next "tapi_rpc_signal.h"

#include "te_framac.h"
#include "rcf_rpc.h"

/* That the process is the right one is not promised */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires status == \null || \valid(status);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *status;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern tarpc_pid_t rpc_waitpid(rcf_rpc_server *rpcs, tarpc_pid_t pid,
                               rpc_wait_status *status,
                               rpc_waitpid_opts options);
#define rpc_waitpid(args_...) TE_FC_CALL(rpc_waitpid(args_))

#endif /* !__TE_FC_TAPI_RPC_SIGNAL_H__ */

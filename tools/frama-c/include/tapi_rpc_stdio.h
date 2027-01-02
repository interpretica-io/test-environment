/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: shell commands over RPC
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_STDIO_H__
#define __TE_FC_TAPI_RPC_STDIO_H__

#include_next "tapi_rpc_stdio.h"

#include <te_framac.h>
#include <rcf_rpc.h>

/* Whether somebody waits for the process is not tracked */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires fmt_not_null: te_fc_str(cmd);
    requires in_fd == \null || \valid(in_fd);
    requires out_fd == \null || \valid(out_fd);
    requires err_fd == \null || \valid(err_fd);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *in_fd, *out_fd, *err_fd;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result > 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern tarpc_pid_t rpc_te_shell_cmd(rcf_rpc_server *rpcs, const char *cmd,
                                    tarpc_uid_t uid, int *in_fd,
                                    int *out_fd, int *err_fd, ...);
#define rpc_te_shell_cmd(args_...) TE_FC_CALL(rpc_te_shell_cmd(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(cmd);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result.flag == RPC_WAIT_STATUS_EXITED && \result.value == 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern rpc_wait_status rpc_system(rcf_rpc_server *rpcs, const char *cmd);
#define rpc_system(args_...) TE_FC_CALL(rpc_system(args_))

#endif /* !__TE_FC_TAPI_RPC_STDIO_H__ */

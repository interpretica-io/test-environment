/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: directories over RPC
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_DIRENT_H__
#define __TE_FC_TAPI_RPC_DIRENT_H__

#include_next "tapi_rpc_dirent.h"

#include "te_framac.h"

#include "rcf_rpc.h"

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result != RPC_NULL;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern rpc_dir_p rpc_opendir(rcf_rpc_server *rpcs, const char *path);
#define rpc_opendir(args_...) TE_FC_CALL(rpc_opendir(args_))

/* NULL is the end of the directory and not an error */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_dir: dirp != RPC_NULL;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result == \null ||
      (\valid(\result) && te_fc_str(\result->d_name));
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern rpc_dirent *rpc_readdir(rcf_rpc_server *rpcs, rpc_dir_p dirp);
#define rpc_readdir(args_...) TE_FC_CALL(rpc_readdir(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_dir: dirp != RPC_NULL;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_closedir(rcf_rpc_server *rpcs, rpc_dir_p dirp);
#define rpc_closedir(args_...) TE_FC_CALL(rpc_closedir(args_))

#endif /* !__TE_FC_TAPI_RPC_DIRENT_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: miscellaneous calls over RPC
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_MISC_H__
#define __TE_FC_TAPI_RPC_MISC_H__

#include_next "tapi_rpc_misc.h"

#include <te_framac.h>
#include <rcf_rpc.h>

/* The error is returned, it does not jump if the file is not found */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures te_fc_rpcs_strict(rpcs); */
extern te_errno rpc_te_file_check_executable(rcf_rpc_server *rpcs,
                                             const char *path);
#define rpc_te_file_check_executable(args_...) \
    TE_FC_CALL(rpc_te_file_check_executable(args_))

#endif /* !__TE_FC_TAPI_RPC_MISC_H__ */

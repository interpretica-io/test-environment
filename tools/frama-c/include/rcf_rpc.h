/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: RPC servers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_RCF_RPC_H__
#define __TE_FC_RCF_RPC_H__

#define rcf_rpc_server_create te_fc_real_rcf_rpc_server_create
#define rcf_rpc_server_fork te_fc_real_rcf_rpc_server_fork
#define rcf_rpc_server_thread_create te_fc_real_rcf_rpc_server_thread_create
#include_next "rcf_rpc.h"
#undef rcf_rpc_server_create
#undef rcf_rpc_server_fork
#undef rcf_rpc_server_thread_create

#include <te_framac.h>

/* The state of a server is kept in its field sid, tests do not use it */
extern rcf_rpc_server te_fc_rpcs[TE_FC_MAX];
extern int te_fc_rpcs_num;
extern int te_fc_rpcs_owed;

#define te_fc_rpcs_live(p_) \
    ((p_) != \null && \valid(p_) && (p_)->sid != TE_FC_NONE)

/** The next call jumps on any failure */
#define te_fc_rpcs_strict(p_) \
    ((p_)->err_jump && (p_)->iut_err_jump)

/*@ requires te_fc_str(ta);
    requires te_fc_str(name);
    requires \valid(p_handle);
    requires te_fc_room(te_fc_rpcs_num);
    assigns *p_handle,
            te_fc_rpcs_owed,
            te_fc_rpcs_num,
            te_fc_rpcs[te_fc_rpcs_num].sid,
            te_fc_rpcs[te_fc_rpcs_num].err_jump,
            te_fc_rpcs[te_fc_rpcs_num].iut_err_jump;
    ensures failed: \result != 0 ==>
      *p_handle == \old(*p_handle) &&
      te_fc_rpcs_num == \old(te_fc_rpcs_num) &&
      te_fc_rpcs_owed == \old(te_fc_rpcs_owed);
    ensures created: \result == 0 ==>
      *p_handle == &te_fc_rpcs[\old(te_fc_rpcs_num)] &&
      te_fc_rpcs_num == \old(te_fc_rpcs_num) + 1 &&
      te_fc_rpcs_owed == \old(te_fc_rpcs_owed) + 1 &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].sid == TE_FC_LIVE &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].err_jump &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].iut_err_jump; */
extern te_errno rcf_rpc_server_create(const char *ta, const char *name,
                                      rcf_rpc_server **p_handle);

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(name);
    requires \valid(p_new);
    requires te_fc_room(te_fc_rpcs_num);
    assigns *p_new,
            te_fc_rpcs_owed,
            te_fc_rpcs_num,
            te_fc_rpcs[te_fc_rpcs_num].sid,
            te_fc_rpcs[te_fc_rpcs_num].err_jump,
            te_fc_rpcs[te_fc_rpcs_num].iut_err_jump;
    ensures failed: \result != 0 ==>
      *p_new == \old(*p_new) &&
      te_fc_rpcs_num == \old(te_fc_rpcs_num) &&
      te_fc_rpcs_owed == \old(te_fc_rpcs_owed);
    ensures created: \result == 0 ==>
      *p_new == &te_fc_rpcs[\old(te_fc_rpcs_num)] &&
      te_fc_rpcs_num == \old(te_fc_rpcs_num) + 1 &&
      te_fc_rpcs_owed == \old(te_fc_rpcs_owed) + 1 &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].sid == TE_FC_LIVE &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].err_jump &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].iut_err_jump; */
extern te_errno rcf_rpc_server_fork(rcf_rpc_server *rpcs,
                                    const char *name,
                                    rcf_rpc_server **p_new);

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(name);
    requires \valid(p_new);
    requires te_fc_room(te_fc_rpcs_num);
    assigns *p_new,
            te_fc_rpcs_owed,
            te_fc_rpcs_num,
            te_fc_rpcs[te_fc_rpcs_num].sid,
            te_fc_rpcs[te_fc_rpcs_num].err_jump,
            te_fc_rpcs[te_fc_rpcs_num].iut_err_jump;
    ensures failed: \result != 0 ==>
      *p_new == \old(*p_new) &&
      te_fc_rpcs_num == \old(te_fc_rpcs_num) &&
      te_fc_rpcs_owed == \old(te_fc_rpcs_owed);
    ensures created: \result == 0 ==>
      *p_new == &te_fc_rpcs[\old(te_fc_rpcs_num)] &&
      te_fc_rpcs_num == \old(te_fc_rpcs_num) + 1 &&
      te_fc_rpcs_owed == \old(te_fc_rpcs_owed) + 1 &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].sid == TE_FC_LIVE &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].err_jump &&
      te_fc_rpcs[\old(te_fc_rpcs_num)].iut_err_jump; */
extern te_errno rcf_rpc_server_thread_create(rcf_rpc_server *rpcs,
                                             const char *name,
                                             rcf_rpc_server **p_new);

/*@ requires not_released: rpcs == \null || te_fc_rpcs_live(rpcs);
    assigns rpcs->sid, te_fc_rpcs_owed;
    ensures rpcs == \null ==>
      \result == 0 && te_fc_rpcs_owed == \old(te_fc_rpcs_owed);
    ensures released: rpcs != \null ==>
      rpcs->sid == (\result == 0 ? TE_FC_NONE : TE_FC_LINGERS) &&
      te_fc_rpcs_owed ==
        te_fc_released(\old(te_fc_rpcs_owed), \old(rpcs->sid)); */
extern te_errno rcf_rpc_server_destroy(rcf_rpc_server *rpcs);

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns \nothing; */
extern bool rcf_rpc_server_is_alive(rcf_rpc_server *rpcs);

#endif /* !__TE_FC_RCF_RPC_H__ */

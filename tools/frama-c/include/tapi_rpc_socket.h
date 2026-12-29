/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: socket calls over RPC
 *
 * A remote call jumps to the cleanup when it fails, unless the test awaits
 * the error (RPC_AWAIT_ERROR()); every call sets the expectation back.
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_SOCKET_H__
#define __TE_FC_TAPI_RPC_SOCKET_H__

#define rpc_accept  te_fc_real_rpc_accept
#define rpc_recv    te_fc_real_rpc_recv
#include_next "tapi_rpc_socket.h"
#undef rpc_accept
#undef rpc_recv

#include "te_framac.h"
#include "rcf_rpc.h"

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_socket(rcf_rpc_server *rpcs, rpc_socket_domain domain,
                      rpc_socket_type type, rpc_socket_proto protocol);
#define rpc_socket(args_...) TE_FC_CALL(rpc_socket(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_bind(rcf_rpc_server *rpcs, int s,
                    const struct sockaddr *my_addr);
#define rpc_bind(args_...) TE_FC_CALL(rpc_bind(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_connect(rcf_rpc_server *rpcs, int s,
                       const struct sockaddr *addr);
#define rpc_connect(args_...) TE_FC_CALL(rpc_connect(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_listen(rcf_rpc_server *rpcs, int s, int backlog);
#define rpc_listen(args_...) TE_FC_CALL(rpc_listen(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires addr == \null || \valid(addr);
    requires addrlen == \null || \valid(addrlen);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *addr, *addrlen;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_accept(rcf_rpc_server *rpcs, int s,
                      struct sockaddr *addr, socklen_t *addrlen);
#define rpc_accept(args_...) TE_FC_CALL(rpc_accept(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_shutdown(rcf_rpc_server *rpcs, int s, rpc_shut_how how);
#define rpc_shutdown(args_...) TE_FC_CALL(rpc_shutdown(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires buf == \null || len == 0 ||
      \valid_read((char *)buf);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= len;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_send(rcf_rpc_server *rpcs, int s, const void *buf,
                        size_t len, rpc_send_recv_flags flags);
#define rpc_send(rpcs_, s_, buf_, size_, flags_) \
    TE_FC_CALL(rpc_send(rpcs_, s_, TE_FC_IN(buf_, size_), size_, flags_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires buf == \null || len == 0 ||
      \valid((char *)buf);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            ((char *)buf)[0 .. len - 1];
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= len;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_recv(rcf_rpc_server *rpcs, int s, void *buf,
                        size_t len, rpc_send_recv_flags flags);
#define rpc_recv(rpcs_, s_, buf_, size_, flags_) \
    TE_FC_CALL(rpc_recv(rpcs_, s_, TE_FC_OUT(buf_, size_), size_, flags_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires buf == \null || len == 0 ||
      \valid_read((char *)buf);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures awaited: \old(!rpcs->err_jump && !rpcs->iut_err_jump) ==>
      te_fc_jump == 0;
    ensures \result <= len;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_sendto(rcf_rpc_server *rpcs, int s, const void *buf,
                          size_t len, rpc_send_recv_flags flags,
                          const struct sockaddr *to);
#define rpc_sendto(rpcs_, s_, buf_, size_, flags_, to_) \
    TE_FC_CALL(rpc_sendto(rpcs_, s_, TE_FC_IN(buf_, size_), size_, flags_, to_))

#endif /* !__TE_FC_TAPI_RPC_SOCKET_H__ */

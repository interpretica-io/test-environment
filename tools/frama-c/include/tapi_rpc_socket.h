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
#define rpc_setsockopt te_fc_real_rpc_setsockopt
#define rpc_getsockopt te_fc_real_rpc_getsockopt
#define rpc_recvfrom te_fc_real_rpc_recvfrom
#define rpc_getsockname te_fc_real_rpc_getsockname
#define rpc_getpeername te_fc_real_rpc_getpeername
#include_next "tapi_rpc_socket.h"
#undef rpc_accept
#undef rpc_recv
#undef rpc_getpeername
#undef rpc_getsockname
#undef rpc_recvfrom
#undef rpc_setsockopt
#undef rpc_getsockopt

#include <te_framac.h>
#include <rcf_rpc.h>

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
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
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_accept(rcf_rpc_server *rpcs, int s,
                      struct sockaddr *addr, socklen_t *addrlen);
/* The same if the address is not necessary */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int te_fc_rpc_accept_only(rcf_rpc_server *rpcs, int s);

/* The address is of any family */
#define rpc_accept(rpcs_, s_, addr_, len_) \
    ({                                                              \
        if ((addr_) != NULL)                                        \
            te_fc_forget(addr_, sizeof(struct sockaddr_storage));   \
        (addr_) == NULL && (len_) == NULL ?                         \
            TE_FC_CALL(te_fc_rpc_accept_only(rpcs_, s_)) :          \
            TE_FC_CALL(rpc_accept(rpcs_, s_, addr_, len_));         \
    })

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_shutdown(rcf_rpc_server *rpcs, int s, rpc_shut_how how);
#define rpc_shutdown(args_...) TE_FC_CALL(rpc_shutdown(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_send(rcf_rpc_server *rpcs, int s, const void *buf,
                        size_t len, rpc_send_recv_flags flags);
#define rpc_send(rpcs_, s_, buf_, size_, flags_) \
    TE_FC_CALL(rpc_send(rpcs_, s_, TE_FC_IN(buf_, size_), size_, flags_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            ((char *)buf)[0 .. len - 1];
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_recv(rcf_rpc_server *rpcs, int s, void *buf,
                        size_t len, rpc_send_recv_flags flags);
#define rpc_recv(rpcs_, s_, buf_, size_, flags_) \
    TE_FC_CALL(rpc_recv(rpcs_, s_, TE_FC_OUT(buf_, size_), size_, flags_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_sendto(rcf_rpc_server *rpcs, int s, const void *buf,
                          size_t len, rpc_send_recv_flags flags,
                          const struct sockaddr *to);
#define rpc_sendto(rpcs_, s_, buf_, size_, flags_, to_) \
    TE_FC_CALL(rpc_sendto(rpcs_, s_, TE_FC_IN(buf_, size_), size_, flags_, to_))

/* What the option points to depends on the option, it is not checked */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_setsockopt(rcf_rpc_server *rpcs, int s, rpc_sockopt optname,
                          const void *optval);
#define rpc_setsockopt(args_...) TE_FC_CALL(rpc_setsockopt(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires name == \null || \valid(name);
    requires namelen == \null || \valid(namelen);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *name, *namelen;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_getsockname(rcf_rpc_server *rpcs, int s,
                           struct sockaddr *name, socklen_t *namelen);
#define rpc_getsockname(rpcs_, s_, addr_, len_) \
    ({                                                              \
        if ((addr_) != NULL)                                        \
            te_fc_forget(addr_, sizeof(struct sockaddr_storage));   \
        TE_FC_CALL(rpc_getsockname(rpcs_, s_, addr_, len_)); \
    })

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires name == \null || \valid(name);
    requires namelen == \null || \valid(namelen);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *name, *namelen;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_getpeername(rcf_rpc_server *rpcs, int s,
                           struct sockaddr *name, socklen_t *namelen);
#define rpc_getpeername(rpcs_, s_, addr_, len_) \
    ({                                                              \
        if ((addr_) != NULL)                                        \
            te_fc_forget(addr_, sizeof(struct sockaddr_storage));   \
        TE_FC_CALL(rpc_getpeername(rpcs_, s_, addr_, len_)); \
    })

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires from == \null || \valid(from);
    requires fromlen == \null || \valid(fromlen);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            ((char *)buf)[0 .. len - 1], *from, *fromlen;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_recvfrom(rcf_rpc_server *rpcs, int s, void *buf,
                            size_t len, rpc_send_recv_flags flags,
                            struct sockaddr *from, socklen_t *fromlen);
#define rpc_recvfrom(rpcs_, s_, buf_, size_, flags_, addr_, len_) \
    ({                                                              \
        if ((addr_) != NULL)                                        \
            te_fc_forget(addr_, sizeof(struct sockaddr_storage));   \
        TE_FC_CALL(rpc_recvfrom(rpcs_, s_, TE_FC_OUT(buf_, size_),  \
                                size_, flags_, addr_, len_));       \
    })

/* Only options of type int are supported */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires \valid(optval);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *optval;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_getsockopt(rcf_rpc_server *rpcs, int s, rpc_sockopt optname,
                          int *optval);
#define rpc_getsockopt(args_...) TE_FC_CALL(rpc_getsockopt(args_))

/*
 * What is received is not promised. WP does not know that buffers the message
 * points to are changed, so a test should not rely on their old contents.
 */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> s >= 0;
    requires \valid(msg);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            msg->msg_namelen, msg->msg_controllen, msg->msg_flags,
            msg->got_msg_controllen, msg->msg_cmsghdr_num;
    ensures msg->msg_namelen <= sizeof(struct sockaddr_storage);
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern ssize_t rpc_recvmsg(rcf_rpc_server *rpcs, int s,
                           struct rpc_msghdr *msg,
                           rpc_send_recv_flags flags);
#define rpc_recvmsg(args_...) TE_FC_CALL(rpc_recvmsg(args_))

/* Ancillary data. Nothing is known about it. */
/*@ requires \valid_read(msg);
    assigns \nothing;
    ensures \result == \null || \valid(\result); */
extern struct cmsghdr *te_fc_cmsg_first(const struct rpc_msghdr *msg);
#undef CMSG_FIRSTHDR
#define CMSG_FIRSTHDR(msg_) te_fc_cmsg_first(msg_)

#endif /* !__TE_FC_TAPI_RPC_SOCKET_H__ */

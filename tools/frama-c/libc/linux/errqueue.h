/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C: definitions of linux/errqueue.h tests need
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_LINUX_ERRQUEUE_H__
#define __TE_FC_LINUX_ERRQUEUE_H__

#include <stdint.h>
#include <sys/socket.h>

#define SO_EE_ORIGIN_NONE   0
#define SO_EE_ORIGIN_LOCAL  1
#define SO_EE_ORIGIN_ICMP   2
#define SO_EE_ORIGIN_ICMP6  3

struct sock_extended_err {
    uint32_t ee_errno;
    uint8_t ee_origin;
    uint8_t ee_type;
    uint8_t ee_code;
    uint8_t ee_pad;
    uint32_t ee_info;
    uint32_t ee_data;
};

/* Who uses this header looks for errors in ancillary data */
/*@ requires \valid_read(cmsg);
    assigns \nothing;
    ensures \valid(\result); */
extern struct sock_extended_err *te_fc_cmsg_error(const struct cmsghdr *cmsg);
#undef CMSG_DATA
#define CMSG_DATA(cmsg_) te_fc_cmsg_error(cmsg_)

#endif /* !__TE_FC_LINUX_ERRQUEUE_H__ */

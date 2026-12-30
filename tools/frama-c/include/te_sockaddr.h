/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: socket addresses
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_SOCKADDR_H__
#define __TE_FC_SOCKADDR_H__

#include_next "te_sockaddr.h"

#include "te_framac.h"

/** Addresses which TAPI returned */
extern struct sockaddr_storage te_fc_addrs[TE_FC_MAX];

/** An address which TAPI returned */
#define te_fc_result_addr(addr_) \
    ((addr_) != \null && \valid_read(addr_) && \
     (\exists integer k_; 0 <= k_ < TE_FC_MAX && \
      (addr_) == (struct sockaddr *)&te_fc_addrs[k_]))

/*@ requires te_fc_str(addr_str);
    requires \valid(addr);
    assigns *addr; */
extern te_errno te_sockaddr_netaddr_from_string(const char *addr_str,
                                                struct sockaddr *addr);

/* It is 0 for an unknown address family */
/*@ requires \valid_read(addr);
    assigns \nothing;
    ensures \result <= sizeof(struct sockaddr_storage); */
extern size_t te_sockaddr_get_size(const struct sockaddr *addr);

/*@ requires \valid_read(a1) && \valid_read(a2);
    requires a1len <= sizeof(struct sockaddr_storage);
    requires a2len <= sizeof(struct sockaddr_storage);
    assigns \nothing; */
extern int te_sockaddrcmp_no_ports(const struct sockaddr *a1, socklen_t a1len,
                                   const struct sockaddr *a2, socklen_t a2len);

/*@ requires \valid_read(addr);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *te_sockaddr_get_ipstr(const struct sockaddr *addr);

#endif /* !__TE_FC_SOCKADDR_H__ */

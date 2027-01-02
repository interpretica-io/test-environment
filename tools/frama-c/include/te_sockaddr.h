/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: socket addresses
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_SOCKADDR_H__
#define __TE_FC_SOCKADDR_H__

#include_next "te_sockaddr.h"

#include <te_framac.h>
#include <te_string.h>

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

/*
 * NULL is refused and not forbidden. The string is said to stay as it was,
 * because an address has characters in it, too.
 */
/*@ requires str == \null || te_fc_str(str);
    requires addr == \null || \valid(addr);
    requires str == \null || addr == \null ||
      \separated(addr, str + (0 .. strlen(str)));
    assigns *addr;
    ensures str != \null ==> valid_read_string(str); */
extern te_errno te_netaddr_from_te_str(const char *str,
                                       struct sockaddr_storage *addr);

/* Nothing is appended for an unspecified address */
/*@ requires \valid_read(sa);
    requires initialised: te_fc_string_init(str);
    requires contents: te_fc_string(str);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string(str); */
extern te_errno te_netaddr2te_str(const struct sockaddr *sa, te_string *str);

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

/** What te_sockaddrcmp() returned last */
extern int te_fc_sockaddrcmp_rc;

/*@ requires \valid_read(a1) && \valid_read(a2);
    requires a1len <= sizeof(struct sockaddr_storage);
    requires a2len <= sizeof(struct sockaddr_storage);
    assigns te_fc_sockaddrcmp_rc;
    ensures \result == te_fc_sockaddrcmp_rc; */
extern int te_sockaddrcmp(const struct sockaddr *a1, socklen_t a1len,
                          const struct sockaddr *a2, socklen_t a2len);

/* Without it WP forgets all it knows after a call */
/*@ requires \valid_read(addr);
    assigns \nothing; */
static inline uint16_t te_sockaddr_get_port(const struct sockaddr *addr);

/* NULL is for an unknown address family */
/*@ requires \valid_read(addr);
    assigns \nothing; */
extern void *te_sockaddr_get_netaddr(const struct sockaddr *addr);

/*@ requires net_addr != \null;
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *te_sockaddr_netaddr_to_string(int af,
                                                 const void *net_addr);

#include <arpa/inet.h>

/*@ requires te_fc_str(cp);
    requires \valid(inp);
    assigns *inp; */
extern int inet_aton(const char *cp, struct in_addr *inp);

/*@ requires \valid_read(addr);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_ip2str(const struct sockaddr *addr);

#endif /* !__TE_FC_SOCKADDR_H__ */

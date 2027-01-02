/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C: definitions of netinet/ip_icmp.h tests need
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_NETINET_IP_ICMP_H__
#define __TE_FC_NETINET_IP_ICMP_H__

#include <stdint.h>

struct icmphdr {
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    union {
        struct {
            uint16_t id;
            uint16_t sequence;
        } echo;
        uint32_t gateway;
    } un;
};

#endif /* !__TE_FC_NETINET_IP_ICMP_H__ */

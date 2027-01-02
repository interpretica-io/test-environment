/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ICMPv4 CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_ICMP4_H__
#define __TE_FC_TAPI_ICMP4_H__

#include_next "tapi_icmp4.h"

#include <te_framac.h>
#include <asn_usr.h>

/*@ requires \valid(tmpl_or_ptrn);
    requires pdu == \null || \valid(pdu);
    assigns *tmpl_or_ptrn, *pdu;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null;
    ensures \result == 0 && pdu != \null ==> *pdu != \null; */
extern te_errno tapi_icmp4_add_pdu(asn_value **tmpl_or_ptrn,
                                   asn_value **pdu, bool is_pattern,
                                   int type, int code);

/*@ requires te_fc_str(ta_name) && te_fc_str(eth_dev);
    requires eth_src == \null || \valid_read(eth_src + (0 .. 5));
    requires eth_dst == \null || \valid_read(eth_dst + (0 .. 5));
    requires \valid(udp_csap);
    assigns *udp_csap;
    ensures \result != 0 ==> *udp_csap == \old(*udp_csap);
    ensures \result == 0 ==> *udp_csap != CSAP_INVALID_HANDLE; */
extern te_errno tapi_udp_ip4_icmp_ip4_eth_csap_create(
                    const char *ta_name, int sid, const char *eth_dev,
                    unsigned int receive_mode,
                    const uint8_t *eth_src, const uint8_t *eth_dst,
                    in_addr_t src_addr, in_addr_t dst_addr,
                    in_addr_t msg_src_addr, in_addr_t msg_dst_addr,
                    int msg_src_port, int msg_dst_port,
                    csap_handle_t *udp_csap);

#endif /* !__TE_FC_TAPI_ICMP4_H__ */

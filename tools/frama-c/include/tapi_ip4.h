/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: IPv4 CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_IP4_H__
#define __TE_FC_TAPI_IP4_H__

#include_next "tapi_ip4.h"

#include "te_framac.h"
#include "asn_usr.h"

/*@ requires te_fc_str(ta_name) && te_fc_str(eth_dev);
    requires loc_mac_addr == \null || \valid_read(loc_mac_addr + (0 .. 5));
    requires rem_mac_addr == \null || \valid_read(rem_mac_addr + (0 .. 5));
    requires \valid(ip4_csap);
    assigns *ip4_csap;
    ensures \result != 0 ==> *ip4_csap == \old(*ip4_csap);
    ensures \result == 0 ==> *ip4_csap != CSAP_INVALID_HANDLE; */
extern te_errno tapi_ip4_eth_csap_create(const char *ta_name, int sid,
                                         const char *eth_dev,
                                         unsigned int receive_mode,
                                         const uint8_t *loc_mac_addr,
                                         const uint8_t *rem_mac_addr,
                                         in_addr_t loc_ip4_addr,
                                         in_addr_t rem_ip4_addr,
                                         int ip_proto,
                                         csap_handle_t *ip4_csap);

/*@ requires \valid(csap_spec);
    assigns *csap_spec;
    ensures \result == 0 ==> *csap_spec != \null; */
extern te_errno tapi_ip4_add_csap_layer(asn_value **csap_spec,
                                        in_addr_t local_addr,
                                        in_addr_t remote_addr,
                                        int ip_proto, int ttl, int tos);

/*@ requires \valid(tmpl_or_ptrn);
    requires pdu == \null || \valid(pdu);
    assigns *tmpl_or_ptrn, *pdu;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null;
    ensures \result == 0 && pdu != \null ==> *pdu != \null; */
extern te_errno tapi_ip4_add_pdu(asn_value **tmpl_or_ptrn, asn_value **pdu,
                                 bool is_pattern, in_addr_t src_addr,
                                 in_addr_t dst_addr, int ip_proto, int ttl,
                                 int tos);

#endif /* !__TE_FC_TAPI_IP4_H__ */

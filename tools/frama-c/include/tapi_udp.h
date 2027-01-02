/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: UDP CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_UDP_H__
#define __TE_FC_TAPI_UDP_H__

#include_next "tapi_udp.h"

#include <te_framac.h>

/*@ requires te_fc_str(ta_name) && te_fc_str(eth_dev);
    requires loc_mac == \null || \valid_read(loc_mac + (0 .. 5));
    requires rem_mac == \null || \valid_read(rem_mac + (0 .. 5));
    requires \valid(udp_csap);
    assigns *udp_csap;
    ensures \result != 0 ==> *udp_csap == \old(*udp_csap);
    ensures \result == 0 ==> *udp_csap != CSAP_INVALID_HANDLE; */
extern te_errno tapi_udp_ip4_eth_csap_create(const char *ta_name, int sid,
                                             const char *eth_dev,
                                             unsigned int receive_mode,
                                             const uint8_t *loc_mac,
                                             const uint8_t *rem_mac,
                                             in_addr_t loc_addr,
                                             in_addr_t rem_addr,
                                             int loc_port, int rem_port,
                                             csap_handle_t *udp_csap);

/*@ requires \valid(tmpl_or_ptrn);
    requires pdu == \null || \valid(pdu);
    assigns *tmpl_or_ptrn, *pdu;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null;
    ensures \result == 0 && pdu != \null ==> *pdu != \null; */
extern te_errno tapi_udp_add_pdu(asn_value **tmpl_or_ptrn, asn_value **pdu,
                                 bool is_pattern, int src_port, int dst_port);

#endif /* !__TE_FC_TAPI_UDP_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: Ethernet CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_ETH_H__
#define __TE_FC_TAPI_ETH_H__

#include_next "tapi_eth.h"

#include <te_framac.h>
#include <asn_usr.h>

/*@ requires \valid(csap_spec);
    requires device == \null || te_fc_str(device);
    requires remote_addr == \null || \valid_read(remote_addr + (0 .. 5));
    requires local_addr == \null || \valid_read(local_addr + (0 .. 5));
    requires ether_type == \null || \valid_read(ether_type);
    assigns *csap_spec;
    ensures \result == 0 ==> *csap_spec != \null; */
extern te_errno tapi_eth_add_csap_layer(asn_value **csap_spec,
                                        const char *device,
                                        unsigned int recv_mode,
                                        const uint8_t *remote_addr,
                                        const uint8_t *local_addr,
                                        const uint16_t *ether_type,
                                        te_bool3 tagged, te_bool3 llc);

/*@ requires \valid(tmpl_or_ptrn);
    requires pdu == \null || \valid(pdu);
    requires dst_addr == \null || \valid_read(dst_addr + (0 .. 5));
    requires src_addr == \null || \valid_read(src_addr + (0 .. 5));
    requires ether_type == \null || \valid_read(ether_type);
    assigns *tmpl_or_ptrn, *pdu;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null;
    ensures \result == 0 && pdu != \null ==> *pdu != \null; */
extern te_errno tapi_eth_add_pdu(asn_value **tmpl_or_ptrn, asn_value **pdu,
                                 bool is_pattern, const uint8_t *dst_addr,
                                 const uint8_t *src_addr,
                                 const uint16_t *ether_type,
                                 te_bool3 tagged, te_bool3 llc);

/*@ requires pdu != \null;
    requires priority == \null || \valid_read(priority);
    requires vlan_id == \null || \valid_read(vlan_id);
    assigns \nothing; */
extern te_errno tapi_eth_pdu_tag_header(asn_value *pdu,
                                        const uint8_t *priority,
                                        const uint16_t *vlan_id);

/*@ requires pdu != \null;
    assigns \nothing; */
extern te_errno tapi_eth_pdu_llc_snap(asn_value *pdu);

#endif /* !__TE_FC_TAPI_ETH_H__ */

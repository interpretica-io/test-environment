/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ATM and AAL5 CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_ATM_H__
#define __TE_FC_TAPI_ATM_H__

#include_next "tapi_atm.h"

#include "te_framac.h"
#include "asn_usr.h"

/*@ requires \valid(csap_spec);
    requires device == \null || te_fc_str(device);
    requires vpi == \null || \valid_read(vpi);
    requires vci == \null || \valid_read(vci);
    requires congestion == \null || \valid_read(congestion);
    requires clp == \null || \valid_read(clp);
    assigns *csap_spec;
    ensures \result == 0 ==> *csap_spec != \null; */
extern te_errno tapi_atm_add_csap_layer(asn_value **csap_spec,
                                        const char *device,
                                        ndn_atm_type type,
                                        const uint16_t *vpi,
                                        const uint16_t *vci,
                                        bool *congestion, bool *clp);

/*@ requires \valid(tmpl_or_ptrn);
    requires gfc == \null || \valid_read(gfc);
    requires vpi == \null || \valid_read(vpi);
    requires vci == \null || \valid_read(vci);
    requires payload_type == \null || \valid_read(payload_type);
    requires clp == \null || \valid_read(clp);
    assigns *tmpl_or_ptrn;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null; */
extern te_errno tapi_atm_add_pdu(asn_value **tmpl_or_ptrn, bool is_pattern,
                                 const uint8_t *gfc, const uint16_t *vpi,
                                 const uint16_t *vci,
                                 const uint8_t *payload_type, bool *clp);

/*@ requires container != \null;
    requires pld_len <= ATM_PAYLOAD_LEN;
    requires pld_len == 0 || \valid_read(pld + (0 .. pld_len - 1));
    assigns \nothing; */
extern te_errno tapi_atm_add_payload(asn_value *container, size_t pld_len,
                                     const uint8_t *pld);

/*@ requires \valid(csap_spec);
    requires cpcs_uu == \null || \valid_read(cpcs_uu);
    requires cpi == \null || \valid_read(cpi);
    assigns *csap_spec;
    ensures \result == 0 ==> *csap_spec != \null; */
extern te_errno tapi_atm_aal5_add_csap_layer(asn_value **csap_spec,
                                             const uint8_t *cpcs_uu,
                                             const uint8_t *cpi);

/*@ requires \valid(tmpl_or_ptrn);
    requires cpcs_uu == \null || \valid_read(cpcs_uu);
    requires cpi == \null || \valid_read(cpi);
    assigns *tmpl_or_ptrn;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null; */
extern te_errno tapi_atm_aal5_add_pdu(asn_value **tmpl_or_ptrn,
                                      bool is_pattern,
                                      const uint8_t *cpcs_uu,
                                      const uint8_t *cpi);

#endif /* !__TE_FC_TAPI_ATM_H__ */

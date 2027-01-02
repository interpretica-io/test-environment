/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: templates and patterns
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_NDN_H__
#define __TE_FC_TAPI_NDN_H__

#include_next "tapi_ndn.h"

#include <te_framac.h>
#include <asn_usr.h>

/*@ requires \valid(obj_spec);
    requires te_fc_str(pdu_choice);
    requires pdu_spec == \null || \valid(pdu_spec);
    assigns *obj_spec, *pdu_spec;
    ensures \result == 0 ==> *obj_spec != \null;
    ensures \result == 0 && pdu_spec != \null ==> *pdu_spec != \null; */
extern te_errno tapi_tad_tmpl_ptrn_add_layer(asn_value **obj_spec,
                                             bool is_pattern,
                                             const asn_type *pdu_type,
                                             const char *pdu_choice,
                                             asn_value **pdu_spec);

/*@ requires \valid(obj_spec);
    requires length == 0 || payload == \null ||
      \valid_read((char *)payload + (0 .. length - 1));
    assigns *obj_spec;
    ensures \result == 0 ==> *obj_spec != \null; */
extern te_errno tapi_tad_tmpl_ptrn_set_payload_plain(asn_value **obj_spec,
                                                     bool is_pattern,
                                                     const void *payload,
                                                     size_t length);

/*@ requires \valid(csap_spec);
    requires te_fc_str(layer_choice);
    requires layer_spec == \null || \valid(layer_spec);
    assigns *csap_spec, *layer_spec;
    ensures \result == 0 ==> *csap_spec != \null;
    ensures \result == 0 && layer_spec != \null ==>
      *layer_spec != \null; */
extern te_errno tapi_tad_csap_add_layer(asn_value **csap_spec,
                                        const asn_type *layer_type,
                                        const char *layer_choice,
                                        asn_value **layer_spec);

#endif /* !__TE_FC_TAPI_NDN_H__ */

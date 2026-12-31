/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ICMPv4 CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_ICMP4_H__
#define __TE_FC_TAPI_ICMP4_H__

#include_next "tapi_icmp4.h"

#include "te_framac.h"
#include "asn_usr.h"

/*@ requires \valid(tmpl_or_ptrn);
    requires pdu == \null || \valid(pdu);
    assigns *tmpl_or_ptrn, *pdu;
    ensures \result == 0 ==> *tmpl_or_ptrn != \null;
    ensures \result == 0 && pdu != \null ==> *pdu != \null; */
extern te_errno tapi_icmp4_add_pdu(asn_value **tmpl_or_ptrn,
                                   asn_value **pdu, bool is_pattern,
                                   int type, int code);

#endif /* !__TE_FC_TAPI_ICMP4_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ASN.1 values
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_ASN_USR_H__
#define __TE_FC_ASN_USR_H__

#include_next "asn_usr.h"

#include "te_framac.h"

/* That values are released is not tracked */
/*@ assigns \nothing; */
extern void asn_free_value(asn_value *value);

/*@ requires container != \null;
    requires te_fc_str(labels);
    assigns \nothing; */
extern te_errno asn_write_int32(asn_value *container, int32_t value,
                                const char *labels);

/*@ requires container != \null;
    requires te_fc_str(value) && te_fc_str(labels);
    assigns \nothing; */
extern te_errno asn_write_string(asn_value *container, const char *value,
                                 const char *labels);

#endif /* !__TE_FC_ASN_USR_H__ */

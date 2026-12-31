/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: traffic application domain
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_TAD_H__
#define __TE_FC_TAPI_TAD_H__

#include_next "tapi_tad.h"

#include "te_framac.h"

/*@ requires te_fc_str(ta_name);
    requires created: handle != CSAP_INVALID_HANDLE;
    assigns \nothing; */
extern te_errno tapi_tad_trrecv_start(const char *ta_name, int session,
                                      csap_handle_t handle,
                                      const asn_value *pattern,
                                      unsigned int timeout,
                                      unsigned int num, unsigned int mode);

#endif /* !__TE_FC_TAPI_TAD_H__ */

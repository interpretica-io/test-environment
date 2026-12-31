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

/*@ requires te_fc_str(ta_name) && te_fc_str(stack_id);
    requires csap_spec != \null;
    requires \valid(handle);
    assigns *handle;
    ensures \result != 0 ==> *handle == \old(*handle);
    ensures \result == 0 ==> *handle != CSAP_INVALID_HANDLE; */
extern int tapi_tad_csap_create(const char *ta_name, int session,
                                const char *stack_id,
                                const asn_value *csap_spec,
                                csap_handle_t *handle);

/* CSAP_INVALID_HANDLE is allowed, nothing is done then */
/*@ requires te_fc_str(ta_name);
    assigns \nothing; */
extern te_errno tapi_tad_csap_destroy(const char *ta_name, int session,
                                      csap_handle_t handle);

/*@ requires te_fc_str(ta_name);
    requires created: csap != CSAP_INVALID_HANDLE;
    requires templ != \null;
    assigns \nothing; */
extern int tapi_tad_trsend_start(const char *ta_name, int session,
                                 csap_handle_t csap, const asn_value *templ,
                                 rcf_call_mode_t blk_mode);

/* How many packets there are is what tests check */
/*@ requires te_fc_str(ta_name);
    requires created: handle != CSAP_INVALID_HANDLE;
    requires num == \null || \valid(num);
    assigns *num; */
extern te_errno tapi_tad_trrecv_wait(const char *ta_name, int session,
                                     csap_handle_t handle,
                                     tapi_tad_trrecv_cb_data *cb_data,
                                     unsigned int *num);

#endif /* !__TE_FC_TAPI_TAD_H__ */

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

/*@ requires \valid(csap_spec);
    assigns *csap_spec;
    ensures \result == 0 ==> *csap_spec != \null; */
extern te_errno tapi_tad_socket_add_csap_layer(asn_value **csap_spec,
                                               int fd);

/** A packet for a callback */
/*@ assigns \nothing;
    ensures \result != \null; */
extern asn_value *te_fc_tad_packet(void);

/*
 * The callback is called here for every packet, see rcf_foreach_ta(). For
 * this tapi_tad_trrecv_make_cb_data() is to be right in the arguments of
 * tapi_tad_trrecv_wait(), and the number of packets is necessary.
 */
#define tapi_tad_trrecv_make_cb_data(cb_, user_data_) cb_, user_data_

#define TE_FC_TRRECV_WAIT_CB(ta_, sid_, csap_, cb_, user_data_, num_) \
    ({                                                              \
        unsigned int te_fc_calls_ = 0;                              \
        te_errno te_fc_rc_ =                                        \
            (tapi_tad_trrecv_wait)(ta_, sid_, csap_, NULL, num_);   \
        unsigned int te_fc_num_ = *(num_);                          \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_ <= te_fc_num_;         \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, TE_FC_CB_ASSIGNS;            \
            loop variant te_fc_num_ - te_fc_calls_; */              \
        while (te_fc_calls_ < te_fc_num_)                           \
        {                                                           \
            cb_(te_fc_tad_packet(), user_data_);                    \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_;                                                  \
    })
#define TE_FC_TRRECV_WAIT_PLAIN(ta_, sid_, csap_, cb_, num_) \
    (tapi_tad_trrecv_wait)(ta_, sid_, csap_, cb_, num_)
#define TE_FC_TRRECV_WAIT_SEL(a1_, a2_, a3_, a4_, a5_, a6_, name_, ...) name_
#define TE_FC_TRRECV_WAIT(args_...) \
    TE_FC_TRRECV_WAIT_SEL(args_, TE_FC_TRRECV_WAIT_CB,              \
                          TE_FC_TRRECV_WAIT_PLAIN, 0)(args_)
#define tapi_tad_trrecv_wait(args_...) TE_FC_TRRECV_WAIT(args_)

#endif /* !__TE_FC_TAPI_TAD_H__ */

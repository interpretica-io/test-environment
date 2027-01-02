/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: cache in the Configurator tree
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CACHE_H__
#define __TE_FC_TAPI_CACHE_H__

#include_next "tapi_cache.h"

#include <te_framac.h>
#include <conf_api.h>
#include <te_sockaddr.h>

/*@ requires te_fc_str(method);
    requires te_fc_str(area);
    requires cb_func != \null;
    assigns \nothing; */
extern te_errno tapi_cache_register(const char *method, const char *area,
                                    tapi_cache_cb cb_func);

/*
 * It calls the registered functions, and which ones is not known here. So
 * they must not change variables of the test. If their argument is not NULL,
 * the test has to define again
 * - TE_FC_CB_READ_ONLY as true: it promises that all these functions have a
 *   contract with only te_fc_cfg_state assigned;
 * - TE_FC_CB_ARGUMENT as what these contracts require of the argument.
 */
/*@ requires te_fc_str(method);
    requires fmt_not_null: te_fc_str(area_ptrn);
    requires callback_may_change_argument: no_argument || read_only;
    assigns te_fc_cfg_state; */
extern te_errno te_fc_cache_actualize(const char *method, bool no_argument,
                                      bool read_only,
                                      const char *area_ptrn, ...);

#define TE_FC_CB_READ_ONLY false
#define TE_FC_CB_ARGUMENT (0 == 0)

#define tapi_cache_actualize(method_, opaque_, area_ptrn_...) \
    ({                                                              \
        /*@ assert callback_argument: TE_FC_CB_ARGUMENT; */         \
        te_fc_cache_actualize(method_, (opaque_) == NULL,           \
                              TE_FC_CB_READ_ONLY, area_ptrn_);      \
    })

/*@ requires method == \null || te_fc_str(method);
    requires fmt_not_null: te_fc_str(area_ptrn);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cache_invalidate(const char *method,
                                      const char *area_ptrn, ...);

/*@ requires te_fc_str(value);
    requires fmt_not_null: te_fc_str(area_inst);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cache_add_string(const char *value,
                                      const char *area_inst, ...);

/*@ requires fmt_not_null: te_fc_str(area_inst);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cache_add_int(int value, const char *area_inst, ...);

/*@ requires \valid_read(addr);
    requires fmt_not_null: te_fc_str(area_inst);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cache_add_addr(const struct sockaddr *addr,
                                    const char *area_inst, ...);

/*@ requires fmt_not_null: te_fc_str(area_ptrn);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cache_del(const char *area_ptrn, ...);

/* What value points to depends on the type, only strings are supported */
/*@ requires only_strings_supported: \valid(type) && *type == CVT_STRING;
    requires \valid((char **)value);
    requires fmt_not_null: te_fc_str(area_inst);
    assigns *((char **)value);
    ensures \result == 0 ==> te_fc_result_str(*((char **)value)); */
extern te_errno tapi_cache_get(cfg_val_type *type, void *value,
                               const char *area_inst, ...);

/*@ requires \valid(value);
    requires fmt_not_null: te_fc_str(area_inst);
    assigns *value;
    ensures \result == 0 ==> te_fc_result_str(*value); */
extern te_errno tapi_cache_get_string(char **value,
                                      const char *area_inst, ...);

/*@ requires \valid(value);
    requires fmt_not_null: te_fc_str(area_inst);
    assigns *value; */
extern te_errno tapi_cache_get_int(int *value, const char *area_inst, ...);

/*@ requires \valid(addr);
    requires fmt_not_null: te_fc_str(area_inst);
    assigns *addr;
    ensures \result == 0 ==> te_fc_result_addr(*addr); */
extern te_errno tapi_cache_get_addr(struct sockaddr **addr,
                                    const char *area_inst, ...);

/* How many instances are found, or a failure of the search itself */
/*@ requires fmt_not_null: te_fc_str(area_ptrn);
    requires \valid(found);
    assigns *found;
    ensures 0 <= *found < INT_MAX; */
extern te_errno te_fc_cache_search(int *found, const char *area_ptrn, ...);

/*@ assigns \nothing; */
extern cfg_handle te_fc_cache_found(int num);

/*
 * The function is called here for every instance found until it fails, so it
 * needs a contract, and its argument may be of any type. What it changes and
 * what is true after te_fc_calls_ calls is to be defined by the test before
 * the call as TE_FC_CB_ASSIGNS and TE_FC_CB_INVARIANT.
 */
#define tapi_cache_find(cb_func_, opaque_, area_ptrn_...) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ =                                        \
            te_fc_cache_search(&te_fc_total_, area_ptrn_);          \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = cb_func_(te_fc_cache_found(te_fc_calls_),   \
                                 opaque_);                          \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_;                                                  \
    })

#endif /* !__TE_FC_TAPI_CACHE_H__ */

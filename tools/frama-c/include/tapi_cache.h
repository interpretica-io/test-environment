/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: cache in the Configurator tree
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CACHE_H__
#define __TE_FC_TAPI_CACHE_H__

#include_next "tapi_cache.h"

#include "te_framac.h"
#include "conf_api.h"
#include "te_sockaddr.h"

/*@ requires te_fc_str(method);
    requires te_fc_str(area);
    requires cb_func != \null;
    assigns \nothing; */
extern te_errno tapi_cache_register(const char *method, const char *area,
                                    tapi_cache_cb cb_func);

/*
 * It calls the registered functions, and what they do with the memory of
 * the test is not known here. So the argument of these functions has to be
 * NULL, and they must not change variables of the test.
 */
/*@ requires te_fc_str(method);
    requires fmt_not_null: te_fc_str(area_ptrn);
    requires callback_argument_not_supported: opaque == \null;
    assigns te_fc_cfg_state; */
extern te_errno tapi_cache_actualize(const char *method, void *opaque,
                                     const char *area_ptrn, ...);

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

#endif /* !__TE_FC_TAPI_CACHE_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: keys
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_KEY_H__
#define __TE_FC_TAPI_CFG_KEY_H__

#include_next "tapi_cfg_key.h"

#include "te_framac.h"
#include "conf_api.h"

/* What becomes of keys is not promised, there is a test of it */
/** What tapi_cfg_key_exists() returned last */
extern bool te_fc_key_found;

/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    assigns te_fc_key_found;
    ensures \result == te_fc_key_found; */
extern bool tapi_cfg_key_exists(const char *ta, const char *key_name);

/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_key_add(const char *ta, const char *key_name,
                                 tapi_cfg_key_manager manager,
                                 tapi_cfg_key_type type,
                                 tapi_cfg_key_size size,
                                 tapi_cfg_key_mode mode);

/* It is 0 after a failure */
/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    assigns te_fc_cfg_state; */
extern unsigned tapi_cfg_key_get_bitsize(const char *ta, const char *key_name);

/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    assigns te_fc_cfg_state;
    ensures \result == \null || te_fc_result_str(\result);
    ensures \result == \null || te_fc_result_text(\result); */
extern char *tapi_cfg_key_get_private_key_path(const char *ta,
                                               const char *key_name);

/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    assigns te_fc_cfg_state;
    ensures \result == \null || te_fc_result_str(\result);
    ensures \result == \null || te_fc_result_text(\result); */
extern char *tapi_cfg_key_get_public_key(const char *ta, const char *key_name);

/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_key_del(const char *ta, const char *key_name);

/*@ requires te_fc_str(ta) && te_fc_str(key_name);
    requires te_fc_str(dst_ta) && te_fc_str(list_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_key_append_public(const char *ta,
                                           const char *key_name,
                                           const char *dst_ta,
                                           const char *list_name);

#endif /* !__TE_FC_TAPI_CFG_KEY_H__ */

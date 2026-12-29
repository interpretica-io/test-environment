/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: base configuration
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_BASE_H__
#define __TE_FC_TAPI_CFG_BASE_H__

#include_next "tapi_cfg_base.h"

#include "te_framac.h"

/*@ requires te_fc_str(ta);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *tapi_cfg_base_get_ta_dir(const char *ta,
                                      tapi_cfg_base_ta_dir kind);

#endif /* !__TE_FC_TAPI_CFG_BASE_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: base configuration
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_BASE_H__
#define __TE_FC_TAPI_CFG_BASE_H__

#include <sys/utsname.h>

#include_next "tapi_cfg_base.h"

#include "te_framac.h"

/*@ requires te_fc_str(ta);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *tapi_cfg_base_get_ta_dir(const char *ta,
                                      tapi_cfg_base_ta_dir kind);

/* The name of the host is not set */
/*@ requires te_fc_str(ta);
    requires \valid(uts);
    assigns *uts;
    ensures \result == 0 ==>
      valid_read_string(&uts->sysname[0]) &&
      valid_read_string(&uts->release[0]) &&
      valid_read_string(&uts->version[0]) &&
      valid_read_string(&uts->machine[0]); */
extern te_errno tapi_cfg_base_get_ta_uname(const char *ta,
                                           struct utsname *uts);

#endif /* !__TE_FC_TAPI_CFG_BASE_H__ */

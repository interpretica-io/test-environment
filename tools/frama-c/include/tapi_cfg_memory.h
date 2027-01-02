/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: memory of a Test Agent
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_MEMORY_H__
#define __TE_FC_TAPI_CFG_MEMORY_H__

#include_next "tapi_cfg_memory.h"

#include <te_framac.h>

/*@ requires te_fc_str(ta);
    requires \valid(memory);
    assigns *memory; */
extern te_errno tapi_cfg_get_memory(const char *ta, int node_id,
                                    uint64_t *memory);

#endif /* !__TE_FC_TAPI_CFG_MEMORY_H__ */

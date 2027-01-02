/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: shell environment of Test Agents
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_SH_ENV_H__
#define __TE_FC_TAPI_SH_ENV_H__

#include_next "tapi_sh_env.h"

#include <te_framac.h>

/*@ assigns \nothing; */
extern int tapi_expand_path_all_ta(const char **dirs);

#endif /* !__TE_FC_TAPI_SH_ENV_H__ */

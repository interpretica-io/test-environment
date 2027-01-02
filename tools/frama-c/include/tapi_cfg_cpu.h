/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: CPUs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_CPU_H__
#define __TE_FC_TAPI_CFG_CPU_H__

#include_next "tapi_cfg_cpu.h"

#include <te_framac.h>
#include <conf_api.h>

/* No agent has a million of CPUs, so numbers of jobs do not overflow */
#define TE_FC_MAX_CPUS 1000000

/*@ requires te_fc_str(ta);
    requires \valid(size);
    requires indices_not_supported: indices == \null;
    assigns *size, te_fc_cfg_state;
    ensures \result == 0 ==> *size <= TE_FC_MAX_CPUS; */
extern te_errno tapi_cfg_get_cpu_cores(const char *ta, size_t *size,
                                       tapi_cpu_index_t **indices);

/*@ requires te_fc_str(ta);
    requires \valid(size);
    requires indices_not_supported: indices == \null;
    assigns *size, te_fc_cfg_state;
    ensures \result == 0 ==> *size <= TE_FC_MAX_CPUS; */
extern te_errno tapi_cfg_get_all_threads(const char *ta, size_t *size,
                                         tapi_cpu_index_t **indices);

/*@ requires te_fc_str(ta) && te_fc_str(expr);
    requires \valid(n_jobs);
    assigns *n_jobs, te_fc_cfg_state; */
extern te_errno tapi_cfg_cpu_calculate_numjobs(const char *ta,
                                               const char *expr,
                                               unsigned int *n_jobs);

#endif /* !__TE_FC_TAPI_CFG_CPU_H__ */

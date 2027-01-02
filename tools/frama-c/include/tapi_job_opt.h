/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: command line options of tools
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_JOB_OPT_H__
#define __TE_FC_TAPI_JOB_OPT_H__

#include_next "tapi_job_opt.h"

#include <te_framac.h>
#include <te_vector.h>

/* How many arguments there are is not promised, there is a test of it */
/*@ requires te_fc_str(path);
    requires \valid_read(binds);
    requires \valid(tool_args) && tool_args->element_size == sizeof(char *);
    assigns tool_args->data.ptr, tool_args->data.size, tool_args->data.len; */
extern te_errno tapi_job_opt_build_args(const char *path,
                                        const tapi_job_opt_bind *binds,
                                        const void *opt, te_vec *tool_args);

/*@ requires \valid_read(binds);
    requires \valid(tool_args) && tool_args->element_size == sizeof(char *);
    assigns tool_args->data.ptr, tool_args->data.size, tool_args->data.len; */
extern te_errno tapi_job_opt_append_args(const tapi_job_opt_bind *binds,
                                         const void *opt, te_vec *tool_args);

/*@ requires \valid_read(items);
    requires \valid(tool_args) && tool_args->element_size == sizeof(char *);
    assigns tool_args->data.ptr, tool_args->data.size, tool_args->data.len; */
extern te_errno tapi_job_opt_append_strings(const char **items,
                                            te_vec *tool_args);

#endif /* !__TE_FC_TAPI_JOB_OPT_H__ */

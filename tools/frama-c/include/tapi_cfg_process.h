/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: processes
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_PROCESS_H__
#define __TE_FC_TAPI_CFG_PROCESS_H__

#include_next "tapi_cfg_process.h"

#include "te_framac.h"
#include "conf_api.h"

/* What a process does is not known, it is what tests check */
/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires te_fc_str(exe);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_add(const char *ta, const char *ps_name,
                                const char *exe, bool start);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_del(const char *ta, const char *ps_name);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_start(const char *ta, const char *ps_name);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_stop(const char *ta, const char *ps_name);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires \valid(status);
    assigns *status, te_fc_cfg_state;
    ensures \result == 0 ==> *status == 0 || *status == 1; */
extern te_errno tapi_cfg_ps_get_status(const char *ta, const char *ps_name,
                                       bool *status);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires te_fc_str(arg);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_add_arg(const char *ta, const char *ps_name,
                                    unsigned int order, const char *arg);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires te_fc_str(env_name) && te_fc_str(value);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_add_env(const char *ta, const char *ps_name,
                                    const char *env_name,
                                    const char *value);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires te_fc_str(opt_name);
    requires value == \null || te_fc_str(value);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_add_opt(const char *ta, const char *ps_name,
                                    const char *opt_name,
                                    const char *value);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires te_fc_str(value);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_set_long_opt_sep(const char *ta,
                                             const char *ps_name,
                                             const char *value);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_kill(const char *ta, const char *ps_name,
                                 int signo);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires exit_status == \null || \valid(exit_status);
    assigns *exit_status, te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_wait(const char *ta, const char *ps_name,
                                 int timeout_ms,
                                 tapi_cfg_ps_exit_status_t *exit_status);


/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_set_autorestart(const char *ta,
                                            const char *ps_name,
                                            unsigned int value);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_ps_set_stop_group(const char *ta,
                                           const char *ps_name, bool value);

/*@ requires te_fc_str(ta) && te_fc_str(ps_name);
    requires \valid(value);
    assigns *value, te_fc_cfg_state;
    ensures \result == 0 ==> *value == 0 || *value == 1; */
extern te_errno tapi_cfg_ps_get_stop_group(const char *ta,
                                           const char *ps_name, bool *value);

#endif /* !__TE_FC_TAPI_CFG_PROCESS_H__ */

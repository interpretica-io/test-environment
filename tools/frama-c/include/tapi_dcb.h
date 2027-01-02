/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: dcb tool
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_DCB_H__
#define __TE_FC_TAPI_DCB_H__

#include <te_framac.h>
#include <te_string.h>
#include <tapi_job.h>

/* It has tapi_dcb_ets_config_equal() */
#include <tapi_cfg_ets.h>

/*
 * WP does not support unions. A command tells which field of a union is used,
 * and a test is not to read another one: then a structure is the same.
 */
#define union struct
#include_next "tapi_dcb.h"
#undef union

/* It never fails: the test is stopped by the parameter itself */
/*@ requires te_fc_str(cmd);
    assigns \nothing;
    ensures TAPI_DCB_CMD_SHOW_PFC <= \result <= TAPI_DCB_CMD_SET_DCBX; */
extern tapi_dcb_cmd tapi_dcb_str2cmd(const char *cmd);

/*@ requires not_released: te_fc_factory_usable(factory);
    requires \valid_read(opt) && te_fc_str(opt->if_name);
    requires report == \null || \valid(report);
    assigns report[0 .. (report == \null ? -1 : 0)]; */
extern te_errno tapi_dcb(tapi_job_factory_t *factory,
                         const tapi_dcb_opt *opt,
                         tapi_dcb_report *report);

/*@ requires report == \null || \valid(report);
    assigns report[0 .. (report == \null ? -1 : 0)]; */
extern void tapi_dcb_destroy_report(tapi_dcb_report *report);

#endif /* !__TE_FC_TAPI_DCB_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: job factory over Configurator
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_JOB_FACTORY_CFG_H__
#define __TE_FC_TAPI_JOB_FACTORY_CFG_H__

#include_next "tapi_job_factory_cfg.h"

#include "te_framac.h"
#include "tapi_job.h"

/*@ requires te_fc_str(ta);
    requires \valid(factory);
    requires te_fc_room(te_fc_factories_num);
    assigns *factory,
            te_fc_factories_owed,
            te_fc_factories_num,
            te_fc_factories[te_fc_factories_num].te_fc_state,
            te_fc_factories[te_fc_factories_num].te_fc_rpcs;
    ensures failed: \result != 0 ==>
      *factory == \old(*factory) &&
      te_fc_factories_num == \old(te_fc_factories_num) &&
      te_fc_factories_owed == \old(te_fc_factories_owed);
    ensures created: \result == 0 ==>
      *factory == &te_fc_factories[\old(te_fc_factories_num)] &&
      te_fc_factories_num == \old(te_fc_factories_num) + 1 &&
      te_fc_factories_owed == \old(te_fc_factories_owed) + 1 &&
      te_fc_factories[\old(te_fc_factories_num)].te_fc_state == TE_FC_LIVE &&
      te_fc_factories[\old(te_fc_factories_num)].te_fc_rpcs == \null; */
extern te_errno tapi_job_factory_cfg_create(const char *ta,
                                            tapi_job_factory_t **factory);

#endif /* !__TE_FC_TAPI_JOB_FACTORY_CFG_H__ */

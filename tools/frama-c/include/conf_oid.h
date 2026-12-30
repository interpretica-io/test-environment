/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: OIDs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_CONF_OID_H__
#define __TE_FC_CONF_OID_H__

#include_next "conf_oid.h"

#include "te_framac.h"

/** What cfg_oid_match() returned last */
extern bool te_fc_oid_matched;

/*@ requires te_fc_str(oid);
    assigns \nothing;
    ensures \result == \null || \valid(\result); */
extern cfg_oid *cfg_convert_oid_str(const char *oid);

/*@ requires oid == \null || \valid(oid);
    assigns \nothing; */
extern void cfg_free_oid(cfg_oid *oid);

/*@ requires \valid_read(inst_oid) && \valid_read(obj_oid);
    assigns te_fc_oid_matched;
    ensures \result == te_fc_oid_matched; */
extern bool cfg_oid_match(const cfg_oid *inst_oid, const cfg_oid *obj_oid,
                          bool match_prefix);

/*
 * Which action is called is what tests check. Actions may only change the
 * integer which is given to them, it is to be checked by reading their
 * contracts.
 */
/*@ requires \valid_read(rules);
    requires te_fc_str(inst_oid);
    requires \valid(ctx);
    assigns *ctx; */
extern te_errno te_fc_oid_dispatch(const cfg_oid_rule *rules,
                                   const char *inst_oid, int *ctx);
#define cfg_oid_dispatch(rules_, oid_, ctx_) \
    te_fc_oid_dispatch(rules_, oid_, ctx_)

#endif /* !__TE_FC_CONF_OID_H__ */

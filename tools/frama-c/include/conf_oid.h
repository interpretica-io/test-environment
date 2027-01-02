/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: OIDs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_CONF_OID_H__
#define __TE_FC_CONF_OID_H__

#include_next "conf_oid.h"

#include <te_framac.h>

/** What cfg_oid_match() returned last */
extern bool te_fc_oid_matched;

/*@ requires te_fc_str(oid);
    assigns \nothing;
    ensures \result == \null || \valid(\result); */
extern cfg_oid *cfg_convert_oid_str(const char *oid);

/* Names of instances belong to the identifier, they are strings */
/*@ requires \valid_read(oid);
    requires in_range: oid->inst && i < oid->len;
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *te_fc_oid_inst_name(const cfg_oid *oid, unsigned int i);
#undef CFG_OID_GET_INST_NAME
#define CFG_OID_GET_INST_NAME(oid_, i_) te_fc_oid_inst_name(oid_, i_)

/* Without it WP forgets all it knows after a call */
/*@ requires \valid_read(oid);
    assigns \nothing;
    ensures oid->inst && i < oid->len ==> te_fc_result_str(\result); */
static inline char *cfg_oid_inst_subid(cfg_oid *oid, unsigned int i);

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

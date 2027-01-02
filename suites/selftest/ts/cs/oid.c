/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for OID manipulation routines
 *
 * Testing OID parsing and comparison correctness
 */

/** @page cs-oid Test for OID manipulation routines
 *
 * @objective Testing OID parsing and comparison correctness
 *
 * Do some sanity checks for OID manipulation routines
 *
 * @par Test sequence:
 *
 * @author Artem Andreev <Artem.Andreev@oktetlabs.ru>
 */

#define TE_TEST_NAME    "cs/oid"

#include "te_config.h"

#include <string.h>

#include "tapi_test.h"
#include "conf_oid.h"
#include "te_rpc_signal.h"

static const cfg_oid object_oid = CFG_OBJ_OID_LITERAL({"agent"},
                                                      {"interface"});

/*
 * Dummy actions that just store a chosen alternative into
 * a provided location
 */
/*@ requires \valid((int *)ctx);
    assigns *(int *)ctx;
    ensures *(int *)ctx == 0; */
static te_errno
oid_action1(const char *oid, const cfg_oid *parsed_oid, void *ctx)
{
    *(int *)ctx = 0;
    UNUSED(oid);
    UNUSED(parsed_oid);
    return 0;
}

/*@ requires \valid((int *)ctx);
    assigns *(int *)ctx;
    ensures *(int *)ctx == 1; */
static te_errno
oid_action2(const char *oid, const cfg_oid *parsed_oid, void *ctx)
{
    *(int *)ctx = 1;
    UNUSED(oid);
    UNUSED(parsed_oid);
    return 0;
}

/*@ requires \valid((int *)ctx);
    assigns *(int *)ctx;
    ensures *(int *)ctx == 2; */
static te_errno
oid_action3(const char *oid, const cfg_oid *parsed_oid, void *ctx)
{
    *(int *)ctx = 2;
    UNUSED(oid);
    UNUSED(parsed_oid);
    return 0;
}

static const cfg_oid_rule oid_rules[] = {
    {
        .object_oid = &object_oid,
        .match_prefix = true,
        .action = oid_action1
    },
    CFG_OID_RULE(false, oid_action2, {"agent"}, {"route"}),
    CFG_OID_RULE(false, oid_action3, {"agent"}, {"route"}, {"type"}),
    CFG_OID_RULE_END
};

int
main(int argc, char **argv)
{
    cfg_oid *inst_oid;
    int value = -1;
    /* How many OIDs were matched as expected, for proofs only */
    //@ ghost int te_fc_checked = 0;

    TEST_START;

    TEST_STEP("Checking a whole-OID match");
    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A/interface:eth0"));
    if (!cfg_oid_match(inst_oid, &object_oid, false))
    {
        /*@ assert defect: !te_fc_oid_matched; */
        TEST_VERDICT("OID expected to match but it did not");
    }
    /*@ assert objective_match: te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A"));
    if (cfg_oid_match(inst_oid, &object_oid, false))
    {
        /*@ assert defect: te_fc_oid_matched; */
        TEST_VERDICT("A shorter OID expected not to match but it did");
    }
    /*@ assert objective_match: !te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A/route:1.2.3.4|24"));
    if (cfg_oid_match(inst_oid, &object_oid, false))
    {
        /*@ assert defect: te_fc_oid_matched; */
        TEST_VERDICT("OID expected not to match but it did");
    }
    /*@ assert objective_match: !te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A/interface:eth0/status:"));
    if (cfg_oid_match(inst_oid, &object_oid, false))
    {
        /*@ assert defect: te_fc_oid_matched; */
        TEST_VERDICT("OID prefix matched though a whole OID match "
                     "was requested");
    }
    /*@ assert objective_match: !te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    TEST_STEP("Checking a prefix OID match");
    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A/interface:eth0"));
    if (!cfg_oid_match(inst_oid, &object_oid, true))
    {
        /*@ assert defect: !te_fc_oid_matched; */
        TEST_VERDICT("OID expected to match but it did not");
    }
    /*@ assert objective_match: te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A"));
    if (cfg_oid_match(inst_oid, &object_oid, true))
    {
        /*@ assert defect: te_fc_oid_matched; */
        TEST_VERDICT("A shorter OID expected not to match but it did");
    }
    /*@ assert objective_match: !te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A/route:1.2.3.4|24"));
    if (cfg_oid_match(inst_oid, &object_oid, true))
    {
        /*@ assert defect: te_fc_oid_matched; */
        TEST_VERDICT("OID expected not to match but it did");
    }
    /*@ assert objective_match: !te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    CHECK_NOT_NULL(inst_oid =
                   cfg_convert_oid_str("/agent:Agt_A/interface:eth0/status:"));
    if (!cfg_oid_match(inst_oid, &object_oid, true))
    {
        /*@ assert defect: !te_fc_oid_matched; */
        TEST_VERDICT("OID prefix did not match though a prefix OID match "
                     "was requested");
    }
    /*@ assert objective_match: te_fc_oid_matched; */
    //@ ghost te_fc_checked++;
    cfg_free_oid(inst_oid);

    TEST_STEP("Checking OID dispatching");
    CHECK_RC(cfg_oid_dispatch(oid_rules, "/agent:Agt_A/interface:eth0/status:",
                              &value));
    if (value != 0)
    {
        /*@ assert defect: value != 0; */
        TEST_VERDICT("Unexpected value, expected 0, got %d", value);
    }
    //@ ghost int value0 = value;

    CHECK_RC(cfg_oid_dispatch(oid_rules, "/agent:Agt_A/route:1.2.3.4|24",
                              &value));
    if (value != 1)
    {
        /*@ assert defect: value != 1; */
        TEST_VERDICT("Unexpected value, expected 1, got %d", value);
    }
    //@ ghost int value1 = value;

    CHECK_RC(cfg_oid_dispatch(oid_rules, "/agent:Agt_A/route:1.2.3.4|24/type:",
                              &value));
    if (value != 2)
    {
        /*@ assert defect: value != 2; */
        TEST_VERDICT("Unexpected value, expected 2, got %d", value);
    }
    //@ ghost int value2 = value;

    rc = cfg_oid_dispatch(oid_rules, "/agent:Agt_A/route:1.2.3.4|24/mtu:",
                          &value);
    if (TE_RC_GET_ERROR(rc) != TE_ESRCH)
    {
        /*@ assert defect: te_fc_error(rc) != TE_ESRCH; */
        TEST_VERDICT("Unexpected status for OID dispatcher: %r", rc);
    }

    /*@ assert objective: te_fc_checked == 8 && value0 == 0 && value1 == 1 &&
          value2 == 2 && te_fc_error(rc) == TE_ESRCH; */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

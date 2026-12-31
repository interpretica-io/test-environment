/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2026 OKTET Ltd. All rights reserved. */
/** @file
 * @brief Testing the ta_conf demo subtree
 */

/** @page cs-ta_conf_demo Demo of the ta_conf declarative tree
 *
 * @objective Check that a subtree registered via ta_conf_register()
 *            works end-to-end: every leaf type, the collection
 *            paths, instance lookup at depth, and commit grouping.
 *
 * @par Scenario:
 */

#define TE_TEST_NAME "cs/ta_conf_demo"

#ifndef TEST_START_VARS
#define TEST_START_VARS TEST_START_ENV_VARS
#endif

#ifndef TEST_START_SPECIFIC
#define TEST_START_SPECIFIC TEST_START_ENV
#endif

#ifndef TEST_END_SPECIFIC
#define TEST_END_SPECIFIC TEST_END_ENV
#endif

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_env.h"
#include "conf_api.h"
#include "te_sockaddr.h"

/* How many checks were passed, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ requires te_fc_str(ta) && te_fc_str(leaf) && te_fc_str(expected);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_string(const char *ta, const char *leaf, const char *expected)
{
    cfg_val_type vt = CVT_STRING;
    char *actual = NULL;

    CHECK_RC(cfg_get_instance_fmt(&vt, &actual,
                                  "/agent:%s/ta_conf_demo:/%s", ta, leaf));
    if (strcmp(actual, expected) != 0)
    {
        /*@ assert defect: !te_fc_same_str(actual, expected); */
        TEST_VERDICT("%s reads back '%s' instead of '%s'", leaf, actual,
                     expected);
    }
    /*@ assert objective_string: te_fc_same_str(actual, expected); */
    //@ ghost te_fc_checked++;
    free(actual);
}

/*@ requires te_fc_str(ta) && te_fc_str(leaf);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_int32(const char *ta, const char *leaf, int32_t expected)
{
    cfg_val_type vt = CVT_INT32;
    int32_t actual;

    CHECK_RC(cfg_get_instance_fmt(&vt, &actual,
                                  "/agent:%s/ta_conf_demo:/%s", ta, leaf));
    if (actual != expected)
    {
        /*@ assert defect: actual != expected; */
        TEST_VERDICT("%s reads back '%" PRId32 "' instead of '%" PRId32 "'",
                     leaf, actual, expected);
    }
    /*@ assert objective_int32: actual == expected; */
    //@ ghost te_fc_checked++;
}

/*@ requires te_fc_str(ta) && te_fc_str(leaf);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_uint32(const char *ta, const char *leaf, uint32_t expected)
{
    cfg_val_type vt = CVT_UINT32;
    uint32_t actual;

    CHECK_RC(cfg_get_instance_fmt(&vt, &actual,
                                  "/agent:%s/ta_conf_demo:/%s", ta, leaf));
    if (actual != expected)
    {
        /*@ assert defect: actual != expected; */
        TEST_VERDICT("%s reads back '%" PRIu32 "' instead of '%" PRIu32 "'",
                     leaf, actual, expected);
    }
    /*@ assert objective_uint32: actual == expected; */
    //@ ghost te_fc_checked++;
}

/*@ requires te_fc_str(ta) && te_fc_str(ptrn);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_count(const char *ta, const char *ptrn, unsigned int expected)
{
    unsigned int n_inst = 0;
    cfg_handle *insts = NULL;

    CHECK_RC(cfg_find_pattern_fmt(&n_inst, &insts,
                                  "/agent:%s/ta_conf_demo:/%s", ta, ptrn));
    free(insts);
    if (n_inst != expected)
    {
        /*@ assert defect: n_inst != expected; */
        TEST_VERDICT("%s matches %u instances instead of %u", ptrn, n_inst,
                     expected);
    }
    /*@ assert objective_count: n_inst == expected; */
    //@ ghost te_fc_checked++;
}

/*@ requires te_fc_str(ta) && te_fc_str(addr);
    assigns te_fc_checked, te_fc_jump,
      te_fc_cfg_state, te_fc_sockaddrcmp_rc;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_addr(const char *ta, const char *addr)
{
    struct sockaddr_storage sent;
    struct sockaddr *got = NULL;

    CHECK_RC(te_netaddr_from_te_str(addr, &sent));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(ADDRESS, SA(&sent)),
                                  "/agent:%s/ta_conf_demo:/addr_val:", ta));
    CHECK_RC(cfg_get_addr(&got, "/agent:%s/ta_conf_demo:/addr_val:", ta));

    if (te_sockaddrcmp(SA(&sent), te_sockaddr_get_size(SA(&sent)),
                       got, te_sockaddr_get_size(got)) != 0)
    {
        /*@ assert defect: te_fc_sockaddrcmp_rc != 0; */
        TEST_VERDICT("addr_val set to '%s' reads back differently", addr);
    }
    /*@ assert objective_addr: te_fc_sockaddrcmp_rc == 0; */
    //@ ghost te_fc_checked++;
    free(got);
}

/*@ requires te_fc_str(ta);
    assigns te_fc_checked, te_fc_jump, te_fc_cfg_state;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 2); */
static void
check_batch(const char *ta)
{
    cfg_val_type vt;
    uint32_t commits_before, commits_after;

    vt = CVT_UINT32;
    CHECK_RC(cfg_get_instance_fmt(&vt, &commits_before,
             "/agent:%s/ta_conf_demo:/batch_commits:", ta));

    /*
     * A plain (non-local) add would reach the agent as a lone
     * RPC and auto-commit right there (same rule as every other
     * commit-bearing node, see conf_key.c's key_add/key_commit
     * comment): the counter would already move before the
     * explicit commit below runs. Stage the add locally instead,
     * so the only RPC the agent sees is the one this commit
     * triggers, and the delta below is entirely attributable to
     * it.
     */
    CHECK_RC(cfg_add_instance_local_fmt(NULL, CVT_NONE, NULL,
             "/agent:%s/ta_conf_demo:/batch:b1", ta));
    CHECK_RC(cfg_commit_fmt("/agent:%s/ta_conf_demo:/batch:b1",
                            ta));

    check_count(ta, "batch:*", 1);

    vt = CVT_UINT32;
    CHECK_RC(cfg_get_instance_fmt(&vt, &commits_after,
             "/agent:%s/ta_conf_demo:/batch_commits:", ta));
    if (commits_after != commits_before + 1)
    {
        /*@ assert defect:
              commits_after != (uint32_t)(commits_before + 1); */
        TEST_VERDICT("batch_commits went from %" PRIu32
                     " to %" PRIu32, commits_before, commits_after);
    }
    /*@ assert objective_batch_commits:
          commits_after == (uint32_t)(commits_before + 1); */

    CHECK_RC(cfg_del_instance_fmt(false,
             "/agent:%s/ta_conf_demo:/batch:b1", ta));

    check_count(ta, "batch:*", 0);
}

int
main(int argc, char *argv[])
{
    rcf_rpc_server *pco_iut = NULL;
    cfg_val_type vt;

    TEST_START;
    TEST_GET_PCO(pco_iut);

    //@ ghost te_fc_checked = 0;
    TEST_STEP("Read the constant node");
    check_string(pco_iut->ta, "ro_val:", "ro");

    TEST_STEP("Round-trip every typed leaf");
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(STRING, "hello world"),
             "/agent:%s/ta_conf_demo:/str_val:", pco_iut->ta));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(INT32, -7),
             "/agent:%s/ta_conf_demo:/int_val:", pco_iut->ta));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(UINT32, 42),
             "/agent:%s/ta_conf_demo:/uint_val:", pco_iut->ta));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(STRING, "1"),
             "/agent:%s/ta_conf_demo:/bool_val:", pco_iut->ta));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(STRING, "green"),
             "/agent:%s/ta_conf_demo:/color:", pco_iut->ta));

    check_string(pco_iut->ta, "str_val:", "hello world");
    check_int32(pco_iut->ta, "int_val:", -7);
    check_uint32(pco_iut->ta, "uint_val:", 42);
    check_string(pco_iut->ta, "bool_val:", "1");
    check_string(pco_iut->ta, "color:", "green");

    TEST_STEP("Typed leaves whose object is not declared as a string: "
              "the agent and the engine must agree on the textual form");
    {
        double double_val;

        CHECK_RC(cfg_get_double(&double_val,
                 "/agent:%s/ta_conf_demo:/double_val:", pco_iut->ta));
        if (double_val != 2.5)
        {
            /*@ assert defect: !\eq_double(double_val, (double)2.5); */
            TEST_VERDICT("double_val reads back '%g'", double_val);
        }
        /*@ assert objective_double_val_reads:
              \eq_double(double_val, (double)2.5); */

        check_addr(pco_iut->ta, "192.0.2.1");
        check_addr(pco_iut->ta, "2001:db8::1");
        check_addr(pco_iut->ta, "aa:bb:cc:dd:ee:ff");
    }

    TEST_STEP("Every integer width round-trips through its own accessor");
    {
        int32_t  i32;
        uint16_t u16;
        uint8_t  u8;

        CHECK_RC(cfg_set_instance_fmt(CFG_VAL(INT32, -2000000000),
                 "/agent:%s/ta_conf_demo:/i32_val:", pco_iut->ta));
        CHECK_RC(cfg_set_instance_fmt(CFG_VAL(UINT16, 65535),
                 "/agent:%s/ta_conf_demo:/u16_val:", pco_iut->ta));
        CHECK_RC(cfg_set_instance_fmt(CFG_VAL(UINT8, 255),
                 "/agent:%s/ta_conf_demo:/u8_val:", pco_iut->ta));

        /*
         * A plain set leaves the value just written in the
         * Configurator cache, and a get would be answered from there
         * without the agent's own get accessor ever running. Refresh
         * from the agent first, so what is checked below is what the
         * accessor of that width returns.
         */
        CHECK_RC(cfg_synchronize_fmt(true,
                 "/agent:%s/ta_conf_demo:/i32_val:", pco_iut->ta));
        CHECK_RC(cfg_synchronize_fmt(true,
                 "/agent:%s/ta_conf_demo:/u16_val:", pco_iut->ta));
        CHECK_RC(cfg_synchronize_fmt(true,
                 "/agent:%s/ta_conf_demo:/u8_val:", pco_iut->ta));

        CHECK_RC(cfg_get_int32(&i32,
                 "/agent:%s/ta_conf_demo:/i32_val:", pco_iut->ta));
        if (i32 != -2000000000)
        {
            /*@ assert defect: i32 != -2000000000; */
            TEST_VERDICT("i32_val reads back '%" PRId32 "'", i32);
        }
        /*@ assert objective_i32_val_reads:
              i32 == -2000000000; */

        CHECK_RC(cfg_get_uint16(&u16,
                 "/agent:%s/ta_conf_demo:/u16_val:", pco_iut->ta));
        if (u16 != 65535)
        {
            /*@ assert defect: u16 != 65535; */
            TEST_VERDICT("u16_val reads back '%" PRIu16 "'", u16);
        }
        /*@ assert objective_u16_val_reads:
              u16 == 65535; */

        CHECK_RC(cfg_get_uint8(&u8,
                 "/agent:%s/ta_conf_demo:/u8_val:", pco_iut->ta));
        if (u8 != 255)
        {
            /*@ assert defect: u8 != 255; */
            TEST_VERDICT("u8_val reads back '%" PRIu8 "'", u8);
        }
        /*@ assert objective_u8_val_reads:
              u8 == 255; */
    }

    TEST_STEP("A value the node's width cannot hold is refused, not "
              "truncated: narrowing_u8/narrowing_i8 are declared one "
              "width narrower than their objects, so the value reaches "
              "the agent's codec instead of being stopped by the engine");
    {
        uint16_t u16_back;
        int16_t  i16_back;
        te_errno rc;

        CHECK_RC(cfg_set_instance_fmt(CFG_VAL(UINT16, 200),
                 "/agent:%s/ta_conf_demo:/narrowing_u8:", pco_iut->ta));

        rc = cfg_set_instance_fmt(CFG_VAL(UINT16, 256),
                 "/agent:%s/ta_conf_demo:/narrowing_u8:", pco_iut->ta);
        if (TE_RC_GET_ERROR(rc) != TE_ERANGE)
        {
            /*@ assert defect: te_fc_error(rc) != TE_ERANGE; */
            TEST_VERDICT("narrowing_u8 set to 256 returned %r, "
                         "expected ERANGE", rc);
        }
        /*@ assert objective_narrowing_u8_set:
              te_fc_error(rc) == TE_ERANGE; */

        CHECK_RC(cfg_synchronize_fmt(true,
                 "/agent:%s/ta_conf_demo:/narrowing_u8:", pco_iut->ta));
        CHECK_RC(cfg_get_uint16(&u16_back,
                 "/agent:%s/ta_conf_demo:/narrowing_u8:", pco_iut->ta));
        if (u16_back != 200)
        {
            /*@ assert defect: u16_back != 200; */
            TEST_VERDICT("narrowing_u8 reads back '%" PRIu16 "' after a "
                         "refused set, expected the previous 200",
                         u16_back);
        }
        /*@ assert objective_narrowing_u8_reads:
              u16_back == 200; */

        CHECK_RC(cfg_set_instance_fmt(CFG_VAL(INT16, -100),
                 "/agent:%s/ta_conf_demo:/narrowing_i8:", pco_iut->ta));

        rc = cfg_set_instance_fmt(CFG_VAL(INT16, -129),
                 "/agent:%s/ta_conf_demo:/narrowing_i8:", pco_iut->ta);
        if (TE_RC_GET_ERROR(rc) != TE_ERANGE)
        {
            /*@ assert defect: te_fc_error(rc) != TE_ERANGE; */
            TEST_VERDICT("narrowing_i8 set to -129 returned %r, "
                         "expected ERANGE", rc);
        }
        /*@ assert objective_narrowing_i8_set:
              te_fc_error(rc) == TE_ERANGE; */

        CHECK_RC(cfg_synchronize_fmt(true,
                 "/agent:%s/ta_conf_demo:/narrowing_i8:", pco_iut->ta));
        CHECK_RC(cfg_get_int16(&i16_back,
                 "/agent:%s/ta_conf_demo:/narrowing_i8:", pco_iut->ta));
        if (i16_back != -100)
        {
            /*@ assert defect: i16_back != -100; */
            TEST_VERDICT("narrowing_i8 reads back '%" PRId16 "' after a "
                         "refused set, expected the previous -100",
                         i16_back);
        }
        /*@ assert objective_narrowing_i8_reads:
              i16_back == -100; */
    }

    TEST_STEP("Collection add, get, list, child lookup, del");
    CHECK_RC(cfg_add_instance_fmt(NULL, CFG_VAL(STRING, "bar"),
             "/agent:%s/ta_conf_demo:/item:foo", pco_iut->ta));

    check_string(pco_iut->ta, "item:foo", "bar");
    check_string(pco_iut->ta, "item:foo/depth:", "foo");
    check_count(pco_iut->ta, "item:*", 1);

    CHECK_RC(cfg_del_instance_fmt(false,
             "/agent:%s/ta_conf_demo:/item:foo", pco_iut->ta));

    TEST_STEP("Item value set (TA_CONF_COLL_STR_RW) replaces the "
              "added value");
    CHECK_RC(cfg_add_instance_fmt(NULL, CFG_VAL(STRING, "bar"),
             "/agent:%s/ta_conf_demo:/item:foo", pco_iut->ta));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(STRING, "baz"),
             "/agent:%s/ta_conf_demo:/item:foo", pco_iut->ta));

    check_string(pco_iut->ta, "item:foo", "baz");

    CHECK_RC(cfg_del_instance_fmt(false,
             "/agent:%s/ta_conf_demo:/item:foo", pco_iut->ta));

    TEST_STEP("List-only fixed instances (TA_CONF_LIST) and instance "
              "lookup at depth via a RO_UINT32 child");
    check_count(pco_iut->ta, "fixed:*", 3);
    check_uint32(pco_iut->ta, "fixed:two/index:", 1);

    TEST_STEP("Read-only signed collection (TA_CONF_RO_COLL_INT32)");
    check_int32(pco_iut->ta, "cell:neg", -5);
    check_int32(pco_iut->ta, "cell:zero", 0);
    check_int32(pco_iut->ta, "cell:pos", 7);

    TEST_STEP("Read-write fixed collection with no add/del "
              "(TA_CONF_RW_COLL_UINT32)");
    check_count(pco_iut->ta, "dial:*", 2);

    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(UINT32, 11),
             "/agent:%s/ta_conf_demo:/dial:x", pco_iut->ta));
    CHECK_RC(cfg_set_instance_fmt(CFG_VAL(UINT32, 22),
             "/agent:%s/ta_conf_demo:/dial:y", pco_iut->ta));

    check_uint32(pco_iut->ta, "dial:x", 11);
    check_uint32(pco_iut->ta, "dial:y", 22);

    TEST_STEP("Staged-commit collection (TA_CONF_COLL_STR_RW_COMMIT): "
              "set() stages, commit() applies and bumps the counter");
    {
        uint32_t commits_before, commits_after;

        vt = CVT_UINT32;
        CHECK_RC(cfg_get_instance_fmt(&vt, &commits_before,
                 "/agent:%s/ta_conf_demo:/citem_commits:", pco_iut->ta));

        CHECK_RC(cfg_add_instance_fmt(NULL, CFG_VAL(STRING, "v0"),
                 "/agent:%s/ta_conf_demo:/citem:c1", pco_iut->ta));

        check_string(pco_iut->ta, "citem:c1", "v0");

        CHECK_RC(cfg_set_instance_local_fmt(CFG_VAL(STRING, "v1"),
                 "/agent:%s/ta_conf_demo:/citem:c1", pco_iut->ta));
        CHECK_RC(cfg_commit_fmt("/agent:%s/ta_conf_demo:/citem:c1",
                                pco_iut->ta));
        CHECK_RC(cfg_synchronize_fmt(true,
                 "/agent:%s/ta_conf_demo:/citem:c1", pco_iut->ta));

        check_string(pco_iut->ta, "citem:c1", "v1");

        vt = CVT_UINT32;
        CHECK_RC(cfg_get_instance_fmt(&vt, &commits_after,
                 "/agent:%s/ta_conf_demo:/citem_commits:", pco_iut->ta));
        if (commits_after != commits_before + 1)
        {
            /*@ assert defect:
                  commits_after != (uint32_t)(commits_before + 1); */
            TEST_VERDICT("citem_commits went from %" PRIu32
                         " to %" PRIu32, commits_before, commits_after);
        }
        /*@ assert objective_citem_commits:
              commits_after == (uint32_t)(commits_before + 1); */

        CHECK_RC(cfg_del_instance_fmt(false,
                 "/agent:%s/ta_conf_demo:/citem:c1", pco_iut->ta));
    }

    TEST_STEP("Generic unvalued collection (TA_CONF_NODE(), rx_rules "
              "shape): add/list/del plus a commit counter");
    check_batch(pco_iut->ta);

    TEST_STEP("Commit grouping applies staged values once");
    CHECK_RC(cfg_set_instance_local_fmt(CFG_VAL(UINT32, 5),
             "/agent:%s/ta_conf_demo:/grp:/a:", pco_iut->ta));
    CHECK_RC(cfg_set_instance_local_fmt(CFG_VAL(UINT32, 6),
             "/agent:%s/ta_conf_demo:/grp:/b:", pco_iut->ta));
    CHECK_RC(cfg_commit_fmt("/agent:%s/ta_conf_demo:/grp:",
                            pco_iut->ta));
    CHECK_RC(cfg_synchronize_fmt(true, "/agent:%s/ta_conf_demo:/grp:",
                                 pco_iut->ta));

    check_uint32(pco_iut->ta, "grp:/a:", 5);
    check_uint32(pco_iut->ta, "grp:/b:", 6);
    check_uint32(pco_iut->ta, "grp:/commits:", 1);

    /* See objective_* for what every check is about */
    /*@ assert objective: te_fc_checked == 28; */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

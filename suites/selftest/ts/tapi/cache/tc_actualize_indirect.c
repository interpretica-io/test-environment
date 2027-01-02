/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TDD: Test Suite to test TAPI cache implementation
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/* frama-c: -t register_methods */

#define TE_TEST_NAME  "tc_actualize_indirect"

#include "te_defs.h"
#include "logger_api.h"
#include "tapi_test.h"
#include "tapi_cache.h"

#define ACT_ERROR_TYPE_MAPPING_LIST \
    { "0",      0 },                \
    { "ENOENT", TE_ENOENT },        \
    { "ECHILD", TE_ECHILD }

#define TEST_GET_ACT_ERROR_TYPE(_var_name) \
    TEST_GET_ENUM_PARAM(_var_name, ACT_ERROR_TYPE_MAPPING_LIST)

/*@ requires te_fc_str(method) && te_fc_str(oid);
    assigns te_fc_cfg_state; */
static te_errno
cb_common(const char *method, const char *oid, void *opaque)
{
    te_errno   rc;
    cfg_handle handle;

    UNUSED(opaque);

    rc = cfg_find_str(oid, &handle);
    if (rc != 0)
        return rc;

    rc = cfg_add_instance_child_fmt(NULL, CFG_VAL(STRING, method), handle,
                                    "/baz:%s", method);
    return rc;
}

/*@ requires te_fc_str(oid);
    assigns te_fc_cfg_state; */
static te_errno
cb_m1(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m1", oid, opaque);
}

/*@ requires te_fc_str(oid);
    assigns te_fc_cfg_state; */
static te_errno
cb_m2(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m2", oid, opaque);
}

/*@ requires te_fc_str(oid);
    assigns te_fc_cfg_state; */
static te_errno
cb_m3(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m3", oid, opaque);
}

static const struct {
    const char *method;
    tapi_cache_cb cb_func;
} cbs[] = {
    { .method = "m1", .cb_func = cb_m1 },
    { .method = "m2", .cb_func = cb_m2 },
    { .method = "m3", .cb_func = cb_m3 },
};

/** Strings of a list, for proofs only */
#define te_fc_strs(list_, num_) \
    (\valid_read((list_) + (0 .. (num_) - 1)) && \
     (\forall integer n_; 0 <= n_ < (num_) ==> te_fc_str((list_)[n_])))

/*@ requires te_fc_strs(init_inst, num_init_inst);
    requires te_fc_strs(init_subinst, num_init_subinst);
    assigns te_fc_jump, te_fc_cfg_state; */
static void
init_test(char **init_inst, size_t num_init_inst,
          char **init_subinst, size_t num_init_subinst)
{
    size_t i, j;
    cfg_handle handle;

    CHECK_RC(tapi_cache_del("%s", TAPI_CACHE_ALL));
    /*@ loop invariant 0 <= i <= num_init_inst;
        loop assigns i, j, handle, te_fc_jump, te_fc_cfg_state;
        loop variant num_init_inst - i; */
    for (i = 0; i < num_init_inst; i++)
    {
        CHECK_RC(cfg_add_instance_fmt(&handle, CFG_VAL(NONE, NULL),
                    "%s/foo:%s", TAPI_CACHE_ROOT_INST, init_inst[i]));

        /*@ loop invariant 0 <= j <= num_init_subinst;
            loop assigns j, te_fc_jump, te_fc_cfg_state;
            loop variant num_init_subinst - j; */
        for (j = 0; j < num_init_subinst; j++)
        {
            CHECK_RC(cfg_add_instance_child_fmt(NULL, CFG_VAL(NONE, NULL),
                                        handle, "/bar:%s", init_subinst[j]));
        }

        CHECK_RC(cfg_add_instance_fmt(NULL, CFG_VAL(NONE, NULL),
                    "%s/foo1:%s", TAPI_CACHE_ROOT_INST, init_inst[i]));
    }
}

/*@ requires te_fc_strs(list, num) && te_fc_str(str);
    assigns \nothing;
    ensures \result <==>
      (\exists integer m; 0 <= m < num && te_fc_same_str(list[m], str)); */
static bool
is_in_list(char **list, size_t num, const char *str)
{
    size_t i;

    /*@ loop invariant 0 <= i <= num;
        loop invariant \forall integer m; 0 <= m < i ==>
          !te_fc_same_str(list[m], str);
        loop assigns i;
        loop variant num - i; */
    for (i = 0; i < num; i++)
    {
        if (strcmp(list[i], str) == 0)
            return true;
    }

    return false;
}

/* Whether there are instances in a wrong state, for proofs only */
//@ ghost unsigned int te_fc_wrong;

/* Check whether the method of the area is there. */
/*@ requires te_fc_str(area) && te_fc_str(method);
    requires te_fc_wrong == 0 || te_fc_wrong == 1;
    assigns te_fc_wrong;
    ensures \result ==> te_fc_wrong == \old(te_fc_wrong);
    ensures !\result ==> te_fc_wrong == 1; */
static bool
check_area(const char *area, const char *method, bool expected)
{
    te_errno rc = cfg_find_fmt(NULL, "%s/%s/baz:%s", TAPI_CACHE_ROOT_INST,
                               area, method);

    if (TE_RC_GET_ERROR(rc) != (expected ? 0 : TE_ENOENT))
    {
        /*@ assert defect: te_fc_error(rc) != (expected ? 0 : TE_ENOENT); */
        ERROR_VERDICT("Unexpected status of instance '%s/baz:%s': %r",
                      area, method, rc);
        //@ ghost te_fc_wrong = 1;
        return false;
    }

    /*@ assert objective_area:
          te_fc_error(rc) == (expected ? 0 : TE_ENOENT); */
    return true;
}

/* The same for all methods */
/*@ requires te_fc_str(area) && te_fc_strs(methods, num_methods);
    requires te_fc_wrong == 0 || te_fc_wrong == 1;
    assigns te_fc_wrong;
    ensures \result ==> te_fc_wrong == \old(te_fc_wrong);
    ensures !\result ==> te_fc_wrong == 1; */
static bool
check_methods(const char *area, char **methods, size_t num_methods,
              bool expected)
{
    bool   success = true;
    size_t i;

    /*@ loop invariant 0 <= i <= num_methods;
        loop invariant te_fc_wrong ==
          (success ? \at(te_fc_wrong, Pre) : 1);
        loop assigns i, success, te_fc_wrong;
        loop variant num_methods - i; */
    for (i = 0; i < num_methods; i++)
    {
        if (!check_area(area, methods[i], expected))
            success = false;
    }

    return success;
}

/* Check names of areas in the parameter */
/*@ requires te_fc_strs(expected_act, num_expected_act);
    assigns te_fc_jump; */
static void
check_expected_act(char **expected_act, size_t num_expected_act)
{
    size_t i;

    /*@ loop invariant 0 <= i <= num_expected_act;
        loop assigns i, te_fc_jump;
        loop variant num_expected_act - i; */
    for (i = 0; i < num_expected_act; i++)
    {
        bool known = strcmp(expected_act[i], "foo") == 0 ||
                     strcmp(expected_act[i], "foo/bar") == 0 ||
                     strcmp(expected_act[i], "foo1") == 0 ||
                     strcmp(expected_act[i], "nil") == 0;

        if (!known)
        {
            /*@ assert defect: !known; */
            TEST_FAIL("Unexpected area_reg: '%s'", expected_act[i]);
        }
    }
}

/*@ requires te_fc_strs(init_inst, num_init_inst);
    requires te_fc_strs(init_subinst, num_init_subinst);
    requires te_fc_strs(methods, num_methods);
    requires te_fc_strs(expected_act, num_expected_act);
    requires te_fc_wrong == 0;
    assigns te_fc_wrong;
    ensures te_fc_wrong == (\result ? 0 : 1); */
static bool
test_act(char **init_inst, size_t num_init_inst,
         char **init_subinst, size_t num_init_subinst,
         char **methods, size_t num_methods,
         char **expected_act, size_t num_expected_act)
{
    bool success = true;
    bool foo = is_in_list(expected_act, num_expected_act, "foo");
    bool foo_bar = is_in_list(expected_act, num_expected_act, "foo/bar");
    bool foo1 = is_in_list(expected_act, num_expected_act, "foo1");
    char *area;
    size_t i, j;

    /*@ loop invariant 0 <= i <= num_init_inst;
        loop invariant te_fc_wrong == (success ? 0 : 1);
        loop assigns i, j, area, success, te_fc_wrong;
        loop variant num_init_inst - i; */
    for (i = 0; i < num_init_inst; i++)
    {
        area = te_string_fmt("foo:%s", init_inst[i]);
        if (!check_methods(area, methods, num_methods, foo))
            success = false;
        free(area);

        area = te_string_fmt("foo1:%s", init_inst[i]);
        if (!check_methods(area, methods, num_methods, foo1))
            success = false;
        free(area);

        /*@ loop invariant 0 <= j <= num_init_subinst;
            loop invariant te_fc_wrong == (success ? 0 : 1);
            loop assigns j, area, success, te_fc_wrong;
            loop variant num_init_subinst - j; */
        for (j = 0; j < num_init_subinst; j++)
        {
            area = te_string_fmt("foo:%s/bar:%s", init_inst[i],
                                 init_subinst[j]);
            if (!check_methods(area, methods, num_methods, foo_bar))
                success = false;
            free(area);
        }
    }

    /*@ assert objective_act: i == num_init_inst &&
          te_fc_wrong == (success ? 0 : 1); */
    return success;
}

/*@ requires te_fc_strs(area_regs, num_area_regs);
    assigns te_fc_jump; */
static void
register_methods(char **area_regs, size_t num_area_regs)
{
    size_t i;
    size_t j;

    /*@ loop invariant 0 <= i <= sizeof(cbs) / sizeof(cbs[0]);
        loop assigns i, j, te_fc_jump;
        loop variant sizeof(cbs) / sizeof(cbs[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(cbs); i++)
    {
        /*@ assert rows: i == 0 || i == 1 || i == 2; */
        /*@ loop invariant 0 <= j <= num_area_regs;
            loop assigns j, te_fc_jump;
            loop variant num_area_regs - j; */
        for (j = 0; j < num_area_regs; j++)
        {
            if (strcmp(area_regs[j], "nil") == 0)
                continue;
            RING("Register method '%s' on area '%s'",
                 cbs[i].method, area_regs[j]);
            CHECK_RC(tapi_cache_register(cbs[i].method, area_regs[j],
                                         cbs[i].cb_func));
        }
    }
}

int
main(int argc, char **argv)
{
    char **init_inst;
    size_t num_init_inst;
    char **init_subinst;
    size_t num_init_subinst;
    char **methods;
    size_t num_methods;
    char **area_regs;
    size_t num_area_regs;
    char **expected_act;
    size_t num_expected_act;
    const char  *area_act;
    size_t   i;
    unsigned expected_error;
    bool test_ok = true;
    /* Whether all results of actualization were right, for proofs only */
    //@ ghost bool te_fc_acts_ok = true;

    TEST_START;
    //@ ghost te_fc_wrong = 0;
    TEST_GET_STRING_LIST_PARAM(init_inst, num_init_inst);
    TEST_GET_STRING_LIST_PARAM(init_subinst, num_init_subinst);
    TEST_GET_STRING_LIST_PARAM(methods, num_methods);
    TEST_GET_STRING_LIST_PARAM(area_regs, num_area_regs);
    TEST_GET_STRING_LIST_PARAM(expected_act, num_expected_act);
    TEST_GET_STRING_PARAM(area_act);
    TEST_GET_ACT_ERROR_TYPE(expected_error);

    check_expected_act(expected_act, num_expected_act);

    TEST_STEP("Create root instances");
    init_test(init_inst, num_init_inst,
              init_subinst, num_init_subinst);

    TEST_STEP("Register all supported methods on area");
    register_methods(area_regs, num_area_regs);

    TEST_STEP("Actualize an area");
    if (strcmp(area_act, "nil") == 0)
        area_act = TAPI_CACHE_ALL;
    /*@ loop invariant 0 <= i <= num_methods;
        loop invariant test_ok <==> te_fc_acts_ok;
        loop assigns i, rc, test_ok, te_fc_acts_ok, te_fc_jump,
                     te_fc_cfg_state;
        loop variant num_methods - i; */
    for (i = 0; i < num_methods; i++)
    {
        RING("Actualize area '%s' with method '%s'", area_act, methods[i]);
        rc = tapi_cache_actualize(methods[i], NULL, "%s", area_act);
        if (TE_RC_GET_ERROR(rc) != expected_error)
        {
            /*@ assert defect: te_fc_error(rc) != expected_error; */
            ERROR_VERDICT("Unexpected actualization error: method '%s'",
                          methods[i]);
            test_ok = false;
            //@ ghost te_fc_acts_ok = false;
        }
        if (TE_RC_GET_ERROR(rc) != TE_ENOENT &&
            TE_RC_GET_ERROR(rc) != TE_ECHILD)
        {
            CHECK_RC(rc);
        }
    }

    TEST_STEP("Check the actualization");
    if (!test_act(init_inst, num_init_inst,
                  init_subinst, num_init_subinst,
                  methods, num_methods,
                  expected_act, num_expected_act))
    {
        /*@ assert defect: te_fc_wrong != 0; */
        TEST_FAIL("Indirect actualization works improperly");
    }

    if (!test_ok)
    {
        /*@ assert defect: !te_fc_acts_ok; */
        TEST_FAIL("Unexpected actualization status");
    }

    /*@ assert objective: te_fc_wrong == 0 && te_fc_acts_ok; */

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(cfg_tree_print(NULL, TE_LL_RING, TAPI_CACHE_ROOT_INST));
    TEST_END;
}

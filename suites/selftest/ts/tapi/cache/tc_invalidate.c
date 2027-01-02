/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TDD: Test Suite to test TAPI cache implementation
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/* frama-c: -t */

#define TE_TEST_NAME  "tc_invalidate"

#include "te_defs.h"
#include "logger_api.h"
#include "te_string.h"
#include "tapi_test.h"
#include "tapi_cache.h"

#define WORKAREA "foo"

/* Callbacks opaque */
typedef struct opaque_t {
    const char **subinstances;
    int          num_subinstances;
} opaque_t;

/* What functions called back need, for proofs only */
#define te_fc_subinstances(ptr_) \
    (\valid_read((opaque_t *)(ptr_)) && \
     ((opaque_t *)(ptr_))->num_subinstances >= 1 && \
     \valid_read(((opaque_t *)(ptr_))->subinstances + \
                 (0 .. ((opaque_t *)(ptr_))->num_subinstances - 1)) && \
     (\forall integer n_; \
      0 <= n_ < ((opaque_t *)(ptr_))->num_subinstances ==> \
      te_fc_str(((opaque_t *)(ptr_))->subinstances[n_])))
#undef TE_FC_CB_READ_ONLY
#define TE_FC_CB_READ_ONLY true
#undef TE_FC_CB_ARGUMENT
#define TE_FC_CB_ARGUMENT te_fc_subinstances(op)

/*@ requires te_fc_str(method) && te_fc_str(oid);
    requires te_fc_subinstances(opaque);
    assigns te_fc_cfg_state; */
static te_errno
cb_common(const char *method, const char *oid, void *opaque)
{
    te_errno   rc;
    opaque_t  *op = opaque;
    int        i;
    cfg_handle handle_root;
    cfg_handle handle;

    rc = cfg_find_str(oid, &handle_root);
    if (rc != 0)
    {
        rc = cfg_add_instance_str(oid, &handle_root, CFG_VAL(NONE, NULL));
        if (rc != 0)
            return rc;
    }
    /*@ loop invariant 0 <= i <= op->num_subinstances;
        loop invariant te_fc_subinstances(op);
        loop assigns i, rc, handle, te_fc_cfg_state;
        loop variant op->num_subinstances - i; */
    for (i = 0; i < op->num_subinstances; i++)
    {
        /*@ assert name: te_fc_str(op->subinstances[i]); */
        if (strcmp(op->subinstances[i], "nil") == 0)
        {
            handle = handle_root;
        }
        else
        {
            rc = cfg_find_fmt(&handle, "%s/bar:%s", oid, op->subinstances[i]);
            if (rc != 0)
            {
                rc = cfg_add_instance_fmt(&handle, CFG_VAL(NONE, NULL),
                                        "%s/bar:%s", oid, op->subinstances[i]);
                if (rc != 0)
                    break;
            }
        }
        rc = cfg_add_instance_child_fmt(NULL, CFG_VAL(STRING, method), handle,
                                        "/baz:%s", method);
        if (rc != 0)
            break;
    }
    return rc;
}

/*@ requires te_fc_str(oid);
    requires te_fc_subinstances(opaque);
    assigns te_fc_cfg_state; */
static te_errno
cb_m1(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m1", oid, opaque);
}

/*@ requires te_fc_str(oid);
    requires te_fc_subinstances(opaque);
    assigns te_fc_cfg_state; */
static te_errno
cb_m2(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m2", oid, opaque);
}

/*@ requires te_fc_str(oid);
    requires te_fc_subinstances(opaque);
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

/*@ assigns te_fc_jump; */
static void
register_methods(void)
{
    size_t i;

    /*@ loop invariant 0 <= i <= sizeof(cbs) / sizeof(cbs[0]);
        loop assigns i, te_fc_jump;
        loop variant sizeof(cbs) / sizeof(cbs[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(cbs); i++)
    {
        /*@ assert rows: i == 0 || i == 1 || i == 2; */
        RING("Register method '%s' on area '%s'", cbs[i].method, WORKAREA);
        CHECK_RC(tapi_cache_register(cbs[i].method, WORKAREA, cbs[i].cb_func));
    }
}

/*@ requires te_fc_strs(areas, num_areas);
    requires te_fc_strs(methods, num_methods);
    requires te_fc_subinstances(op);
    assigns te_fc_jump, te_fc_cfg_state; */
static void
actualize_areas(char **areas, size_t num_areas, char **methods,
                size_t num_methods, opaque_t *op)
{
    size_t i;
    size_t j;

    /*@ loop invariant 0 <= i <= num_areas;
        loop assigns i, j, te_fc_jump, te_fc_cfg_state;
        loop variant num_areas - i; */
    for (i = 0; i < num_areas; i++)
    {
        /*@ loop invariant 0 <= j <= num_methods;
            loop assigns j, te_fc_jump, te_fc_cfg_state;
            loop variant num_methods - j; */
        for (j = 0; j < num_methods; j++)
        {
            RING("Actualize area '%s' with method '%s'", areas[i], methods[j]);
            CHECK_RC(tapi_cache_actualize(methods[j], op, "%s", areas[i]));
        }
    }
}

/* How many areas are in a wrong state, for proofs only */
//@ ghost unsigned int te_fc_wrong;

/*@ requires te_fc_str(area) && te_fc_str(method);
    requires te_fc_wrong == 0 || te_fc_wrong == 1;
    assigns te_fc_wrong, te_fc_jump;
    ensures \result ==> te_fc_wrong == \old(te_fc_wrong);
    ensures !\result ==> te_fc_wrong == 1; */
static bool
check_area(const char *area, const char *method, bool missing)
{
    te_errno rc = cfg_find_fmt(NULL, "%s/%s/baz:%s",
                               TAPI_CACHE_ROOT_INST, area, method);

    if (rc != 0 && TE_RC_GET_ERROR(rc) != TE_ENOENT)
    {
        /*@ assert defect: rc != 0 && te_fc_error(rc) != TE_ENOENT; */
        TEST_FAIL("Failed to find area '%s' of method '%s': %r",
                  area, method, rc);
    }

    if (rc == 0 && missing)
    {
        /*@ assert defect: rc == 0 && missing; */
        ERROR_VERDICT("Area '%s' of method '%s' has not been invalidated",
                      area, method);
        //@ ghost te_fc_wrong = 1;
        return false;
    }
    if (rc != 0 && !missing)
    {
        /*@ assert defect: rc != 0 && !missing; */
        ERROR_VERDICT("Area '%s' of method '%s' has been unexpectedly "
                      "invalidated", area, method);
        //@ ghost te_fc_wrong = 1;
        return false;
    }

    /*@ assert objective_area:
          te_fc_error(rc) == (missing ? TE_ENOENT : 0); */
    return true;
}

int
main(int argc, char **argv)
{
    char   **areas;
    size_t   num_areas;
    char   **subinstances;
    size_t   num_subinstances;
    char   **methods;
    size_t   num_methods;
    char   **inv_methods;
    size_t   num_inv_methods;
    const char *inv_area;
    char   **expected_missing;
    size_t   num_expected_missing;
    size_t   i;
    size_t   j;
    size_t   k;
    char    *area;
    opaque_t op;
    bool test_ok = true;

    TEST_START;
    //@ ghost te_fc_wrong = 0;
    TEST_GET_STRING_LIST_PARAM(areas, num_areas);
    TEST_GET_STRING_LIST_PARAM(subinstances, num_subinstances);
    TEST_GET_STRING_LIST_PARAM(methods, num_methods);
    TEST_GET_STRING_LIST_PARAM(inv_methods, num_inv_methods);
    TEST_GET_STRING_PARAM(inv_area);
    TEST_GET_STRING_LIST_PARAM(expected_missing, num_expected_missing);
    op.subinstances = (const char **)subinstances;
    op.num_subinstances = num_subinstances;

    TEST_STEP("Register all supported methods on area");
    register_methods();

    TEST_STEP("Actualize an area");
    actualize_areas(areas, num_areas, methods, num_methods, &op);

    TEST_STEP("Invalidate an area");
    CHECK_RC(cfg_tree_print(NULL, TE_LL_RING, TAPI_CACHE_ROOT_INST));
    /*@ loop invariant 0 <= j <= num_inv_methods;
        loop assigns j, te_fc_jump, te_fc_cfg_state;
        loop variant num_inv_methods - j; */
    for (j = 0; j < num_inv_methods; j++)
        CHECK_RC(tapi_cache_invalidate(inv_methods[j], "%s", inv_area));

    TEST_STEP("Verify invalidation");
    /*@ loop invariant 0 <= i <= num_areas;
        loop invariant te_fc_wrong == (test_ok ? 0 : 1);
        loop assigns i, j, k, area, test_ok, te_fc_wrong, te_fc_jump;
        loop variant num_areas - i; */
    for (i = 0; i < num_areas; i++)
    {
        /*@ loop invariant 0 <= j <= num_subinstances;
            loop invariant te_fc_wrong == (test_ok ? 0 : 1);
            loop assigns j, k, area, test_ok, te_fc_wrong, te_fc_jump;
            loop variant num_subinstances - j; */
        for (j = 0; j < num_subinstances; j++)
        {
            if (strcmp(subinstances[j], "nil") == 0)
                area = te_string_fmt("%s", areas[i]);
            else
                area = te_string_fmt("%s/bar:%s", areas[i], subinstances[j]);

            /*@ loop invariant 0 <= k <= num_methods;
                loop invariant te_fc_wrong == (test_ok ? 0 : 1);
                loop assigns k, test_ok, te_fc_wrong, te_fc_jump;
                loop variant num_methods - k; */
            for (k = 0; k < num_methods; k++)
            {
                if (!check_area(area, methods[k],
                                is_in_list(inv_methods, num_inv_methods,
                                           methods[k]) &&
                                is_in_list(expected_missing,
                                           num_expected_missing, area)))
                    test_ok = false;
            }
            free(area);
        }
    }

    if (!test_ok)
    {
        /*@ assert defect: te_fc_wrong != 0; */
        TEST_FAIL("Invalidation works improperly");
    }

    /*@ assert objective: i == num_areas && te_fc_wrong == 0; */

    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(cfg_tree_print(NULL, TE_LL_RING, TAPI_CACHE_ROOT_INST));
    TEST_END;
}

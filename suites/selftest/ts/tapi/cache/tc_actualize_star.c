/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TDD: Test Suite to test TAPI cache implementation
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/* frama-c: -t */

#define TE_TEST_NAME  "tc_actualize_star"

#include "te_defs.h"
#include "logger_api.h"
#include "tapi_test.h"
#include "tapi_cache.h"


/* Callbacks opaque */
typedef struct opaque_t {
    const char **instances;
    size_t       num_instances;
} opaque_t;

/* What functions called back need, for proofs only */
#define te_fc_opaque(ptr_) \
    (\valid_read((opaque_t *)(ptr_)) && \
     \valid_read(((opaque_t *)(ptr_))->instances + \
                 (0 .. ((opaque_t *)(ptr_))->num_instances - 1)) && \
     (\forall integer n_; \
      0 <= n_ < ((opaque_t *)(ptr_))->num_instances ==> \
      te_fc_str(((opaque_t *)(ptr_))->instances[n_])))
#undef TE_FC_CB_READ_ONLY
#define TE_FC_CB_READ_ONLY true
#undef TE_FC_CB_ARGUMENT
#define TE_FC_CB_ARGUMENT te_fc_opaque(&op)

/*@ requires te_fc_str(method) && te_fc_str(oid);
    requires valid_read_string(oid);
    requires te_fc_opaque(opaque);
    assigns te_fc_cfg_state; */
static te_errno
cb_common(const char *method, const char *oid, void *opaque)
{
    te_errno    rc = 0;
    opaque_t   *op = opaque;
    size_t      i;
    cfg_handle  handle;
    const char *name;
    int         prefix_len;

    assert(oid != NULL);

    name = strrchr(oid, ':');
    if (name == NULL || strcmp(name, ":*") != 0)
    {
        rc = cfg_find_str(oid, &handle);
        if (rc != 0)
            return rc;
        rc = cfg_add_instance_child_fmt(NULL, CFG_VAL(STRING, method), handle,
                                        "/baz:%s", method);
    }
    else
    {
        /* It is expected "*" symbol at the oid string end */
        prefix_len = (int)(strlen(oid) - 1);

        /*@ loop invariant 0 <= i <= op->num_instances;
            loop invariant te_fc_opaque(op);
            loop assigns i, rc, handle, te_fc_cfg_state;
            loop variant op->num_instances - i; */
        for (i = 0; i < op->num_instances; i++)
        {
            /*@ assert name: te_fc_str(op->instances[i]); */
            rc = cfg_find_fmt(&handle, "%.*s%s", prefix_len, oid,
                              op->instances[i]);
            if (rc != 0)
            {
                rc = cfg_add_instance_fmt(&handle, CFG_VAL(NONE, NULL),
                                          "%.*s%s", prefix_len, oid,
                                          op->instances[i]);
                if (rc != 0)
                    break;
            }
            rc = cfg_add_instance_child_fmt(NULL, CFG_VAL(STRING, method),
                                            handle, "/baz:%s", method);
            if (rc != 0)
                break;
        }
    }
    return rc;
}

/*@ requires te_fc_str(oid) && valid_read_string(oid);
    requires te_fc_opaque(opaque);
    assigns te_fc_cfg_state; */
static te_errno
cb_m1(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m1", oid, opaque);
}

/*@ requires te_fc_str(oid) && valid_read_string(oid);
    requires te_fc_opaque(opaque);
    assigns te_fc_cfg_state; */
static te_errno
cb_m2(const char *oid, void *opaque)
{
    RING("It is a callback %s() working on '%s'", __FUNCTION__, oid);

    return cb_common("m2", oid, opaque);
}

/*@ requires te_fc_str(oid) && valid_read_string(oid);
    requires te_fc_opaque(opaque);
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

int
main(int argc, char **argv)
{
    char **areas;
    size_t num_areas;
    char **instances;
    size_t num_instances;
    char **methods;
    size_t num_methods;
    size_t    i;
    size_t    j;
    opaque_t op;

    TEST_START;
    TEST_GET_STRING_LIST_PARAM(areas, num_areas);
    TEST_GET_STRING_LIST_PARAM(instances, num_instances);
    TEST_GET_STRING_LIST_PARAM(methods, num_methods);
    op.instances = (const char **)instances;
    op.num_instances = num_instances;

    TEST_STEP("Register all supported methods on area");
    /*@ loop invariant 0 <= i <= sizeof(cbs) / sizeof(cbs[0]);
        loop assigns i, te_fc_jump;
        loop variant sizeof(cbs) / sizeof(cbs[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(cbs); i++)
    {
        /*@ assert rows: i == 0 || i == 1 || i == 2; */
        RING("Register method '%s' on area '%s'", cbs[i].method, "foo");
        CHECK_RC(tapi_cache_register(cbs[i].method, "foo", cbs[i].cb_func));
        RING("Register method '%s' on area '%s'", cbs[i].method, "foo/bar");
        CHECK_RC(tapi_cache_register(cbs[i].method, "foo/bar", cbs[i].cb_func));
    }

    TEST_STEP("Actualize areas by pattern \"*\"");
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
            CHECK_RC(tapi_cache_actualize(methods[j], &op, "%s", areas[i]));
        }
    }

    /*@ assert objective: i == num_areas; */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(cfg_tree_print(NULL, TE_LL_RING, TAPI_CACHE_ROOT_INST));
    TEST_END;
}

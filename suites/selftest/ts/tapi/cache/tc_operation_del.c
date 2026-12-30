/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TDD: Test Suite to test TAPI cache implementation
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

#define TE_TEST_NAME  "tc_operation_del"

#include "te_defs.h"
#include "logger_api.h"
#include "te_string.h"
#include "tapi_test.h"
#include "tapi_cache.h"

/* Callbacks opaque */
typedef struct opaque_t {
    bool expected_found;
    int     num_found;
} opaque_t;

/* What cb_func() does, for proofs only */
#define TE_FC_CB_ASSIGNS op.num_found
#define TE_FC_CB_INVARIANT op.num_found == te_fc_calls_

/*@ requires \valid((opaque_t *)opaque);
    requires 0 <= ((opaque_t *)opaque)->num_found < INT_MAX;
    assigns ((opaque_t *)opaque)->num_found;
    ensures ((opaque_t *)opaque)->num_found ==
      \old(((opaque_t *)opaque)->num_found) + 1; */
static te_errno
cb_func(cfg_handle handle, void *opaque)
{
    opaque_t *op = opaque;
    char     *oid;
    te_errno  rc;

    op->num_found++;

    rc = cfg_get_oid_str(handle, &oid);
    if (rc != 0)
        return rc;

    if (op->expected_found)
        RING("Found '%s'", oid);
    else
        ERROR("Unexpectedly found '%s'", oid);

    free(oid);

    return 0;
}

int
main(int argc, char **argv)
{
    const char  *instance;
    char       **expected_existing;
    int          num_expected_existing;
    char       **expected_missing;
    int          num_expected_missing;
    int          i;
    opaque_t     op;
    bool test_ok = true;

    TEST_START;

    TEST_GET_STRING_PARAM(instance);
    TEST_GET_STRING_LIST_PARAM(expected_existing, num_expected_existing);
    TEST_GET_STRING_LIST_PARAM(expected_missing, num_expected_missing);

    CLEANUP_CHECK_RC(cfg_tree_print(NULL, TE_LL_RING, TAPI_CACHE_ROOT_INST));
    TEST_STEP("Remove instance from the cache");
    CHECK_RC(tapi_cache_del("%s", instance));
    TEST_STEP("Check whether it has not removed unexpected instances");
    op.expected_found = true;
    //@ ghost int kept = 0;
    /*@ loop invariant 0 <= kept <= i <= num_expected_existing;
        loop invariant test_ok <==> kept == i;
        loop assigns i, kept, test_ok, op.num_found;
        loop variant num_expected_existing - i; */
    for (i = 0; i < num_expected_existing; i++)
    {
        op.num_found = 0;
        CHECK_RC(tapi_cache_find(cb_func, &op, "%s", expected_existing[i]));
        if (op.num_found == 0)
        {
            test_ok = false;
            ERROR("Unexpected removed '%s'", expected_existing[i]);
            ERROR_VERDICT("Unexpected instances have been removed");
        }
        //@ ghost if (op.num_found > 0) kept++;
    }
    TEST_STEP("Check whether it has removed requested instances properly");
    op.expected_found = false;
    //@ ghost int gone = 0;
    /*@ loop invariant 0 <= gone <= i <= num_expected_missing;
        loop invariant test_ok <==>
          kept == num_expected_existing && gone == i;
        loop assigns i, gone, test_ok, op.num_found;
        loop variant num_expected_missing - i; */
    for (i = 0; i < num_expected_missing; i++)
    {
        op.num_found = 0;
        CHECK_RC(tapi_cache_find(cb_func, &op, "%s", expected_missing[i]));
        if (op.num_found != 0)
        {
            test_ok = false;
            ERROR_VERDICT("Requested instances have not been removed");
        }
        //@ ghost if (op.num_found == 0) gone++;
    }

    if (!test_ok)
    {
        /*@ assert defect: kept < num_expected_existing ||
              gone < num_expected_missing; */
        TEST_FAIL("Delete operation works improperly");
    }

    /*@ assert objective: kept == num_expected_existing &&
          gone == num_expected_missing; */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(cfg_tree_print(NULL, TE_LL_RING, TAPI_CACHE_ROOT_INST));
    TEST_END;
}

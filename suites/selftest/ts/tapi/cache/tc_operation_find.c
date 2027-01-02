/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TDD: Test Suite to test TAPI cache implementation
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

#define TE_TEST_NAME  "tc_operation_find"

#include "te_defs.h"
#include "logger_api.h"
#include "te_string.h"
#include "tapi_test.h"
#include "tapi_cache.h"
#include "tapi_mem.h"

/* Callbacks opaque */
typedef struct opaque_t {
    const char **expected_found;
    int          num_expected_found;
    bool        *found;
} opaque_t;

/* What the function called back needs and changes, for proofs only */
#define te_fc_expected(op_) \
    (\valid(op_) && (op_)->num_expected_found >= 1 && \
     \valid((op_)->found + (0 .. (op_)->num_expected_found - 1)) && \
     \valid_read((op_)->expected_found + \
                 (0 .. (op_)->num_expected_found - 1)) && \
     (\forall integer n_; 0 <= n_ < (op_)->num_expected_found ==> \
      te_fc_str((op_)->expected_found[n_])))
#define TE_FC_CB_ASSIGNS op.found[0 .. num_expected_found - 1]
#define TE_FC_CB_INVARIANT te_fc_expected(&op)

/*@ requires te_fc_expected((opaque_t *)opaque);
    assigns ((opaque_t *)opaque)->found[
      0 .. ((opaque_t *)opaque)->num_expected_found - 1]; */
static te_errno
cb_func(cfg_handle handle, void *opaque)
{
    opaque_t *op = opaque;
    char     *oid;
    te_string oid_expected = TE_STRING_INIT;
    te_errno  rc;
    int       i;

    rc = cfg_get_oid_str(handle, &oid);
    if (rc != 0)
        return rc;

    /*@ loop invariant 0 <= i <= op->num_expected_found;
        loop invariant te_fc_string_init(&oid_expected);
        loop assigns i, oid_expected.ptr, oid_expected.size, oid_expected.len;
        loop variant op->num_expected_found - i; */
    for (i = 0; i < op->num_expected_found; i++)
    {
        te_string_reset(&oid_expected);
        te_string_append(&oid_expected, "%s/%s",
                         TAPI_CACHE_ROOT_INST, op->expected_found[i]);

        if (strcmp(oid, oid_expected.ptr) == 0)
            break;
    }
    if (i == op->num_expected_found)
    {
        ERROR_VERDICT("Found unexpected value: '%s'", oid);
        rc = TE_EEXIST;
    }
    else if (op->found[i])
    {
        ERROR_VERDICT("Found the same value twice: '%s'", oid);
        rc = TE_EEXIST;
    }
    else
    {
        op->found[i] = true;
    }

    te_string_free(&oid_expected);
    free(oid);

    return rc;
}

int
main(int argc, char **argv)
{
    const char  *instance;
    char       **expected_found;
    int          num_expected_found;
    int          i;
    opaque_t     op;

    TEST_START;

    TEST_GET_STRING_PARAM(instance);
    TEST_GET_STRING_LIST_PARAM(expected_found, num_expected_found);
    op.expected_found = (const char **)expected_found;
    op.num_expected_found = num_expected_found;
    op.found = tapi_calloc(num_expected_found, sizeof(bool));

    TEST_STEP("Find particular instances in the cache");
    rc = tapi_cache_find(cb_func, &op, "%s", instance);
    TEST_STEP("Verify found instances");
    //@ ghost te_errno te_fc_search = rc;
    /*@ loop invariant 0 <= i <= num_expected_found;
        loop invariant rc == 0 <==> te_fc_search == 0 &&
          \forall integer n; 0 <= n < i ==> op.found[n];
        loop assigns i, rc;
        loop variant num_expected_found - i; */
    for (i = 0; i < num_expected_found; i++)
    {
        if (!op.found[i])
        {
            rc = TE_ENOENT;
            ERROR_VERDICT("Value '%s' has not been found", expected_found[i]);
        }
    }

    if (rc != 0)
    {
        /*@ assert defect: te_fc_search != 0 ||
              \exists integer n; 0 <= n < num_expected_found && !op.found[n]; */
        TEST_VERDICT("Search function works improperly");
    }

    /*@ assert objective: te_fc_search == 0 &&
          \forall integer n; 0 <= n < num_expected_found ==> op.found[n]; */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

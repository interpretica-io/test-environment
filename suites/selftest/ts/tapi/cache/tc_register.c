/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TDD: Test Suite to test TAPI cache implementation
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page cache-tc_register Testing tapi_cache_register()
 *
 * @objective Check that tapi_cache_register() works properly
 *
 * @par Scenario:
 */

#define TE_TEST_NAME  "tc_register"

#include "te_defs.h"
#include "logger_api.h"
#include "tapi_test.h"
#include "tapi_cache.h"

te_errno
cb_func(const char *oid, void *opaque)
{
    UNUSED(oid);
    UNUSED(opaque);

    ERROR("Not implemented yet");
    return TE_ENOSYS;
}

int
main(int argc, char **argv)
{
    char       **areas;
    char       **methods;
    int          num_areas;
    int          num_methods;
    int          i;
    int          j;

    TEST_START;
    TEST_GET_STRING_LIST_PARAM(areas, num_areas);
    TEST_GET_STRING_LIST_PARAM(methods, num_methods);

    TEST_STEP("Register methods on area");

    /*@ loop invariant 0 <= i <= num_areas;
        loop invariant i > 0 ==> j == num_methods;
        loop assigns i, j, te_fc_jump;
        loop variant num_areas - i; */
    for (i = 0; i < num_areas; i++)
    {
        /*@ loop invariant 0 <= j <= num_methods;
            loop assigns j, te_fc_jump;
            loop variant num_methods - j; */
        for (j = 0; j < num_methods; j++)
        {
            RING("Register method '%s' on area '%s'", methods[j], areas[i]);
            CHECK_RC(tapi_cache_register(methods[j], areas[i], cb_func));
        }
    }

    /*@ assert objective: i == num_areas && j == num_methods; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

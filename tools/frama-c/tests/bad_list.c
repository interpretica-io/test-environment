/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: an item after the end of a list
 *
 * Expected failure: main_assert_rte_mem_access
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_list"

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_cache.h"

int
main(int argc, char **argv)
{
    char **areas;
    char **methods;
    int num_areas;
    int num_methods;
    int i;

    TEST_START;

    TEST_GET_STRING_LIST_PARAM(areas, num_areas);
    TEST_GET_STRING_LIST_PARAM(methods, num_methods);

    /*@ loop invariant 0 <= i <= num_areas;
        loop assigns i, te_fc_jump, te_fc_cfg_state;
        loop variant num_areas - i; */
    for (i = 0; i < num_areas; i++)
        CHECK_RC(tapi_cache_invalidate(methods[i], "%s", areas[i]));

    TEST_SUCCESS;

cleanup:
    TEST_END;
}

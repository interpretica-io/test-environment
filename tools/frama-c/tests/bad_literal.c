/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: a literal is not empty
 *
 * Contents of constants have to be known (-t).
 * Expected failure: main_assert_empty
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_literal"

#include "te_config.h"

#include "tapi_test.h"

static const char *const names[] = { "first", "second" };

int
main(int argc, char **argv)
{
    const char *str = "a long literal with many characters";
    char copy[] = "local";

    TEST_START;

    RING("%s %s %s", str, names[0], &copy[0]);
    /*@ assert empty: str[0] == 0 || names[1][0] == 0 || copy[0] == 0; */

    TEST_SUCCESS;

cleanup:
    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: contents of literals
 *
 * Contents of constants have to be known (-t).
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_literal"

#include "te_config.h"

#include "tapi_test.h"

static const char *const names[] = { "first", "second" };

int
main(int argc, char **argv)
{
    const char *str = "a long literal with many characters";
    char copy[] = "local";

    TEST_START;

    /*@ assert literal: str[0] == 'a' && str[2] == 'l'; */
    //@ ghost te_fc_literal(str, 35);
    /*@ assert string: valid_read_string(str); */
    /*@ assert table: names[1][0] == 's'; */
    /*@ assert array: copy[0] == 'l' && copy[5] == 0; */
    RING("%s %s %s", str, names[0], &copy[0]);

    TEST_SUCCESS;

cleanup:
    TEST_END;
}

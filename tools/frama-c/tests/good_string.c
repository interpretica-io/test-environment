/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: strings, a file and a parameter
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_string"

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_file.h"
#include "te_string.h"

int
main(int argc, char **argv)
{
    const char *text = NULL;
    te_string path = TE_STRING_INIT;
    char *data = NULL;

    TEST_START;
    TEST_GET_STRING_PARAM(text);

    te_string_append(&path, "/tmp/%s", tapi_file_make_name(NULL));
    CHECK_RC(tapi_file_create_ta("Agt_A", path.ptr, "%s", text));
    CHECK_RC(tapi_file_read_ta("Agt_A", path.ptr, &data));
    if (strcmp(data, text) != 0)
        TEST_VERDICT("The file has other data");

    TEST_SUCCESS;

cleanup:
    free(data);
    te_string_free(&path);

    TEST_END;
}

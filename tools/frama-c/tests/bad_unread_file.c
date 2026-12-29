/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: data of a failed call is used
 *
 * Expected failure: te_fc_strcmp_requires
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_unread_file"

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_file.h"

int
main(int argc, char **argv)
{
    char *data = NULL;

    TEST_START;

    if (tapi_file_read_ta("Agt_A", "/tmp/file", &data) != 0)
        WARN("Failed to read the file");
    if (strcmp(data, "text") != 0)
        TEST_VERDICT("The file has other data");

    TEST_SUCCESS;

cleanup:
    free(data);

    TEST_END;
}

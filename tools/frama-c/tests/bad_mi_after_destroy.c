/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: an MI logger is used after it is destroyed
 *
 * Expected failure: te_mi_logger_add_meas_key_requires_not_released
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "bad_mi_after_destroy"

#include "te_config.h"

#include "tapi_test.h"
#include "te_mi_log.h"

int
main(int argc, char **argv)
{
    te_mi_logger *logger = NULL;

    TEST_START;

    CHECK_RC(te_mi_logger_meas_create("tool", &logger));
    te_mi_logger_destroy(logger);
    te_mi_logger_add_meas_key(logger, NULL, "Mode", "%s", "fast");

    TEST_SUCCESS;

cleanup:
    TEST_END;
}

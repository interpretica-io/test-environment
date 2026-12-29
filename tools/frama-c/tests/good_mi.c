/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: Configurator and measurements
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_mi"

#include "te_config.h"

#include "tapi_test.h"
#include "conf_api.h"
#include "te_mi_log.h"

int
main(int argc, char **argv)
{
    te_mi_logger *logger = NULL;
    int mtu = 0;

    TEST_START;

    CHECK_RC(cfg_get_instance_fmt(NULL, &mtu,
                                  "/agent:Agt_A/interface:%s/mtu:", "lo"));
    CHECK_RC(te_mi_logger_meas_create("tool", &logger));
    te_mi_logger_add_meas(logger, NULL, TE_MI_MEAS_THROUGHPUT, "MTU",
                          TE_MI_MEAS_AGGR_SINGLE, mtu,
                          TE_MI_MEAS_MULTIPLIER_PLAIN);

    TEST_SUCCESS;

cleanup:
    te_mi_logger_destroy(logger);

    TEST_END;
}

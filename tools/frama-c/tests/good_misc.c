/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Self-test of Frama-C mocks: strings, pairs, structures
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#define TE_TEST_NAME "good_misc"

#include "te_config.h"

#include "tapi_test.h"
#include "rcf_rpc.h"
#include "rcf_api.h"
#include "te_kvpair.h"
#include "te_str.h"
#include "tapi_file.h"
#include "tapi_rpc_unistd.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco = NULL;
    te_kvpair_h params;
    rpc_stat st;
    const char *expected = "text";
    char *contents = NULL;
    int session = 0;

    te_kvpair_init(&params);

    TEST_START;

    CHECK_RC(rcf_ta_create_session("Agt_A", &session));
    CHECK_RC(rcf_rpc_server_create("Agt_A", "pco", &pco));
    CHECK_RC(te_kvpair_add(&params, "name", "%d", session));

    memset(&st, 0, sizeof(st));
    rpc_stat_func(pco, "/tmp/file", &st);

    CHECK_RC(tapi_file_read_ta("Agt_A", "/tmp/file", &contents));
    if (strcmp(contents, te_str_empty_if_null(expected)) != 0)
    {
        /*@ assert defect: !te_fc_same_str(contents, (char *)expected); */
        TEST_VERDICT("The file has something else");
    }
    /*@ assert objective: te_fc_same_str(contents, (char *)expected); */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco));
    te_kvpair_fini(&params);
    free(contents);

    TEST_END;
}

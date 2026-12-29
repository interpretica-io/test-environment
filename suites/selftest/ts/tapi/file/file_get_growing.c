/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test API to get a file that grows while it is read
 */

/** @page file_get_growing Get a file from TA while it is being written
 *
 * @objective The agent announces the size of a file and then sends it:
 *            bytes written meanwhile must not go into the RCF stream
 *            (they desynchronised it, and the next RCF exchange failed).
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME    "file_get_growing"

#include "file_suite.h"
#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    te_string growing = TE_STRING_INIT;
    te_string small = TE_STRING_INIT;
    char of[RCF_MAX_PATH + 4];
    tapi_job_factory_t *factory = NULL;
    tapi_job_t *dd = NULL;
    char local[] = "/tmp/te_file_get_growing_XXXXXX";
    int lfd;
    int i;

    TEST_START;
    TEST_GET_PCO(pco_iut);

    TEST_STEP("Write a file slowly on TA (dd, a synced write per block)");
    tapi_file_make_name(&growing);
    TE_SPRINTF(of, "of=%s", growing.ptr);
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory));
    CHECK_RC(tapi_job_create(factory, NULL, "dd",
                             (const char *[]){ "dd", "if=/dev/zero", of,
                                               "bs=4096", "count=100000",
                                               "oflag=dsync", "status=none",
                                               NULL },
                             NULL, &dd));
    CHECK_RC(tapi_job_start(dd));
    te_motivated_msleep(300, "the file has some data");

    lfd = mkstemp(local);
    if (lfd < 0)
    {
        /*@ assert defect: lfd < 0; */
        TEST_FAIL("mkstemp() failed");
    }
    close(lfd);

    tapi_file_make_name(&small);
    //@ ghost int rounds = 0;
    /*@ loop invariant 0 <= i <= 10 && rounds == i;
        loop assigns i, rounds;
        loop variant 10 - i; */
    for (i = 0; i < 10; i++)
    {
        char *contents = NULL;
        char expected[32];

        TEST_SUBSTEP("Get the growing file, then talk to RCF again (%d)", i);
        CHECK_RC(rcf_ta_get_file(pco_iut->ta, 0, growing.ptr, local));
        TE_SPRINTF(expected, "round %d", i);
        CHECK_RC(tapi_file_create_ta(pco_iut->ta, small.ptr, "%s", expected));
        CHECK_RC(tapi_file_read_ta(pco_iut->ta, small.ptr, &contents));
        if (strcmp(contents, expected) != 0)
        {
            /*@ assert defect: !te_fc_same_str(contents, &expected[0]); */
            TEST_VERDICT("RCF exchange after the transfer is broken: '%s'",
                         contents);
        }
        //@ ghost rounds++;
        free(contents);
    }

    /*@ assert objective: rounds == 10; */
    TEST_SUCCESS;

cleanup:
    if (dd != NULL)
    {
        (void)tapi_job_kill(dd, SIGKILL);
        tapi_job_destroy(dd, 1000);
    }
    if (factory != NULL)
        tapi_job_factory_destroy(factory);
    if (growing.ptr != NULL)
        (void)tapi_file_ta_unlink_fmt(pco_iut->ta, "%s", growing.ptr);
    if (small.ptr != NULL)
        (void)tapi_file_ta_unlink_fmt(pco_iut->ta, "%s", small.ptr);
    unlink(local);
    te_string_free(&growing);
    te_string_free(&small);
    TEST_END;
}

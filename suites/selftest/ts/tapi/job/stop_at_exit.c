/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI Job test suite: jobs do not outlive their RPC server
 */

/** @page job-stop_at_exit A job is stopped when its RPC server goes away
 *
 * @objective A test that ends without stopping a job (it failed and
 *            jumped to its cleanup) must not leave the job's process
 *            running: it used to be reparented to init with its ports
 *            and files, and answered the next tests.
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "job/stop_at_exit"

#include "te_config.h"

#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_rpc_unistd.h"
#include "tapi_rpc_dirent.h"
#include "tapi_test.h"
#include "te_string.h"

/* A sleep no other process has: its argv identifies the job. */
#define MARK "6127"

/* Number of processes whose argv is "sleep MARK", read from /proc. */
/*@ requires te_fc_rpcs_live(rpcs) && te_fc_rpcs_strict(rpcs);
    requires te_fc_jump == 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            te_fc_dir_left;
    ensures te_fc_jump == 0;
    ensures te_fc_rpcs_strict(rpcs); */
static unsigned int
count_marked(rcf_rpc_server *rpcs)
{
    rpc_dir_p dir = rpc_opendir(rpcs, "/proc");
    rpc_dirent *ent;
    unsigned int n = 0;

    /*@ loop invariant te_fc_rpcs_live(rpcs) && te_fc_rpcs_strict(rpcs);
        loop invariant te_fc_jump == 0 && dir != RPC_NULL;
        loop assigns ent, n, rpcs->_errno, rpcs->err_jump,
          rpcs->iut_err_jump, te_fc_jump, te_fc_dir_left;
        loop variant te_fc_dir_left; */
    while ((ent = rpc_readdir(rpcs, dir)) != NULL)
    {
        char path[64];
        char buf[64];
        int fd;
        int len;

        if (ent->d_name[0] >= '0' && ent->d_name[0] <= '9')
        {
            TE_SPRINTF(path, "/proc/%s/cmdline", ent->d_name);
            RPC_AWAIT_ERROR(rpcs);
            fd = rpc_open(rpcs, path, RPC_O_RDONLY, 0);
            if (fd >= 0)
            {
                RPC_AWAIT_ERROR(rpcs);
                len = rpc_read(rpcs, fd, buf, sizeof(buf) - 1);
                rpc_close(rpcs, fd);
                if (len > 0 && (size_t)len < sizeof(buf))
                {
                    buf[len] = '\0';
                    /*@ assert ended: valid_read_string(&buf[0]); */
                    /* cmdline is "sleep\0MARK\0" */
                    if (strcmp(buf, "sleep") == 0 &&
                        (size_t)len > sizeof("sleep") &&
                        strcmp(buf + sizeof("sleep"), MARK) == 0)
                        n++;
                }
            }
        }
        free(ent);
    }
    rpc_closedir(rpcs, dir);
    return n;
}

int
main(int argc, char **argv)
{
    const char *ta = "Agt_A";
    rcf_rpc_server *pco_job = NULL;
    rcf_rpc_server *pco_check = NULL;
    tapi_job_factory_t *factory = NULL;
    tapi_job_t *job = NULL;
    unsigned int n;
    int i;

    TEST_START;

    TEST_STEP("A job on an RPC server of its own");
    CHECK_RC(rcf_rpc_server_create(ta, "pco_job", &pco_job));
    CHECK_RC(rcf_rpc_server_create(ta, "pco_check", &pco_check));
    CHECK_RC(tapi_job_factory_rpc_create(pco_job, &factory));
    /* It has a name because it is left to the server and not destroyed */
    CHECK_RC(tapi_job_create_named(factory, "left", NULL, "sleep",
                                   (const char *[]){ "sleep", MARK, NULL },
                                   NULL, &job));
    CHECK_RC(tapi_job_start(job));
    te_motivated_msleep(500, "the job starts");
    n = count_marked(pco_check);
    if (n != 1)
    {
        /*@ assert defect: n != 1; */
        TEST_FAIL("%u processes of the job before its RPC server is gone", n);
    }
    //@ ghost unsigned int running = n;

    TEST_STEP("Destroy the RPC server without stopping the job");
    CHECK_RC(rcf_rpc_server_destroy(pco_job));
    pco_job = NULL;

    TEST_STEP("The job's process is gone");
    /*@ loop invariant 0 <= i <= 30;
        loop invariant te_fc_rpcs_live(pco_check) &&
          te_fc_rpcs_strict(pco_check);
        loop invariant te_fc_jump == 0;
        loop assigns i, n, pco_check->_errno, pco_check->err_jump,
          pco_check->iut_err_jump, te_fc_jump, te_fc_dir_left;
        loop variant 30 - i; */
    for (i = 0; i < 30 && (n = count_marked(pco_check)) != 0; i++)
        te_motivated_msleep(100, "the job is stopped");
    if (n != 0)
    {
        /*@ assert defect: n != 0; */
        TEST_VERDICT("The job outlived its RPC server");
    }

    /*@ assert objective: running == 1 && n == 0 && pco_job == \null; */
    TEST_SUCCESS;

cleanup:
    tapi_job_factory_destroy(factory);
    if (pco_job != NULL)
        CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco_job));
    if (pco_check != NULL)
        CLEANUP_CHECK_RC(rcf_rpc_server_destroy(pco_check));
    TEST_END;
}

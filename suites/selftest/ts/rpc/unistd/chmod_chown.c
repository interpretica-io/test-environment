/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief RPC Test Suite
 *
 * chmod() and chown() through RPC.
 */

/** @page chmod_chown Change file mode and owner on Agent
 *
 * @objective Check that rpc_chmod() sets exactly the requested mode,
 *            set-user-ID included (no umask on the way, unlike open()),
 *            and that rpc_chown() with -1 keeps the owner and group.
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME    "chmod_chown"

#include "unistd_suite.h"

/*@ requires te_fc_rpcs_live(rpcs) && te_fc_rpcs_strict(rpcs);
    requires te_fc_str(path);
    requires \valid(st);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump, *st;
    ensures te_fc_rpcs_strict(rpcs); */
static unsigned int
file_mode(rcf_rpc_server *rpcs, const char *path, rpc_stat *st)
{
    rpc_stat buf;

    memset(&buf, 0, sizeof(buf));
    rpc_stat_func(rpcs, path, &buf);
    *st = buf;
    return (unsigned int)(buf.st_mode & 07777);
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    char *path = NULL;
    unsigned int mode;
    rpc_stat before;
    rpc_stat after;
    int ret;

    TEST_START;
    TEST_GET_PCO(pco_iut);

    TEST_STEP("Create a file on TA");
    path = tapi_file_make_name(NULL);
    CHECK_RC(tapi_file_create_ta(pco_iut->ta, path, "%s", "chmod"));

    TEST_STEP("chmod 4755: the set-user-ID bit is kept");
    CHECK_RC(rpc_chmod(pco_iut, path,
                       RPC_S_ISUID | RPC_S_IRWXU | RPC_S_IRGRP | RPC_S_IXGRP |
                       RPC_S_IROTH | RPC_S_IXOTH));
    mode = file_mode(pco_iut, path, &before);
    //@ ghost unsigned int mode_4755 = mode;
    if (mode != 04755)
    {
        /*@ assert defect: mode_4755 != 04755; */
        TEST_VERDICT("chmod 4755 gave mode %04o", mode);
    }

    TEST_STEP("chmod 0666: wider than the default umask allows");
    CHECK_RC(rpc_chmod(pco_iut, path,
                       RPC_S_IRUSR | RPC_S_IWUSR | RPC_S_IRGRP | RPC_S_IWGRP |
                       RPC_S_IROTH | RPC_S_IWOTH));
    mode = file_mode(pco_iut, path, &before);
    //@ ghost unsigned int mode_0666 = mode;
    if (mode != 0666)
    {
        /*@ assert defect: mode_0666 != 0666; */
        TEST_VERDICT("chmod 0666 gave mode %04o", mode);
    }

    TEST_STEP("chown -1 -1 keeps the owner and the group");
    CHECK_RC(rpc_chown(pco_iut, path, -1, -1));
    (void)file_mode(pco_iut, path, &after);
    if (before.st_uid != after.st_uid)
    {
        /*@ assert defect: before.st_uid != after.st_uid; */
        TEST_VERDICT("chown -1 -1 changed the owner");
    }
    if (before.st_gid != after.st_gid)
    {
        /*@ assert defect: before.st_gid != after.st_gid; */
        TEST_VERDICT("chown -1 -1 changed the group");
    }

    TEST_STEP("chown to the current owner succeeds");
    CHECK_RC(rpc_chown(pco_iut, path, (int)before.st_uid, -1));

    TEST_STEP("chmod of a missing file fails with ENOENT");
    RPC_AWAIT_ERROR(pco_iut);
    ret = rpc_chmod(pco_iut, "/nonexistent/te-chmod", RPC_S_IRUSR);
    if (ret != -1 || RPC_ERRNO(pco_iut) != RPC_ENOENT)
    {
        /*@ assert defect: ret != -1 || pco_iut->_errno != RPC_ENOENT; */
        TEST_VERDICT("chmod of a missing file: rc %d, errno %r", ret,
                     RPC_ERRNO(pco_iut));
    }

    /*@ assert objective: mode_4755 == 04755 && mode_0666 == 0666 &&
          before.st_uid == after.st_uid && before.st_gid == after.st_gid &&
          ret == -1 && pco_iut->_errno == RPC_ENOENT; */
    TEST_SUCCESS;

cleanup:
    if (path != NULL)
        (void)tapi_file_ta_unlink_fmt(pco_iut->ta, "%s", path);
    free(path);
    TEST_END;
}

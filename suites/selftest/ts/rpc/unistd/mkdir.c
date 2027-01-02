/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief RPC Test Suite
 *
 * Create and delete directory with files on Agent.
 *
 * Copyright (C) 2020-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page mkdir Test for directory creation and deletion
 *
 * @objective Demo of TAPI/RPC directory creation and deletion test
 *
 * @param number    number of files in created directory
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME    "mkdir"

#include "unistd_suite.h"

/*@ requires te_fc_rpcs_live(rpcs) && te_fc_str(path);
    assigns \nothing;
    ensures \result <= nfiles; */
static inline size_t
create_files(size_t nfiles, rcf_rpc_server *rpcs, const char *path)
{
    te_string filename = TE_STRING_INIT_RESERVE(RCF_MAX_PATH);
    size_t    i = 0;
    size_t    ncreated = 0;

    /*@ loop invariant 0 <= i <= nfiles && ncreated == i;
        loop invariant te_fc_string_init(&filename);
        loop assigns i, ncreated, filename.ptr, filename.size, filename.len;
        loop variant nfiles - i; */
    for (i = 0; i < nfiles; i++)
    {
        te_string_reset(&filename);
        te_string_append(&filename, "%s/%zu", path, i);
        if (tapi_file_create_ta(rpcs->ta, filename.ptr, "%s", "") != 0)
            break;
        ncreated++;
        filename.len = 0;
    }
    te_string_free(&filename);

    return ncreated;
}

/* If there is no end of the directory, it does not return */
/*@ requires te_fc_rpcs_live(rpcs) && te_fc_rpcs_strict(rpcs);
    requires te_fc_str(path);
    terminates \false;
    assigns te_fc_jump, te_fc_dir_left, rpcs->_errno, rpcs->err_jump,
            rpcs->iut_err_jump;
    ensures te_fc_rpcs_strict(rpcs); */
static inline int
remove_files(rcf_rpc_server *rpcs, const char *path)
{
    rpc_dir_p   dirp = rpc_opendir(rpcs, path);
    rpc_dirent *dent = NULL;

    /* It is called from the cleanup, where a failed call returns */
    if (dirp == RPC_NULL)
        return -1;

    /*@ loop invariant te_fc_rpcs_strict(rpcs);
        loop assigns dent, te_fc_jump, rpcs->_errno, rpcs->err_jump,
                     rpcs->iut_err_jump, te_fc_dir_left;
        loop variant te_fc_dir_left; */
    while (true)
    {
        dent = rpc_readdir(rpcs, dirp);
        if (dent == NULL)
            break;

        if (strcmp(dent->d_name, ".") != 0 && strcmp(dent->d_name, "..") != 0)
        {
            tapi_file_ta_unlink_fmt(rpcs->ta, "%s/%s", path, dent->d_name);
        }
        free(dent);
    }

    return rpc_closedir(rpcs, dirp);
}

/*@ terminates \false; */
int
main(int argc, char **argv)
{
    char *rdir = NULL;
    rcf_rpc_server *pco_iut = NULL;
    size_t          nfiles = 0;
    size_t          ncreated = 0;

    TEST_START;
    TEST_GET_PCO(pco_iut);
    TEST_GET_UINT_PARAM(nfiles);

    TEST_STEP("Create a directory on TA");
    rdir = tapi_file_make_name(NULL);
    rpc_mkdir(pco_iut, rdir, 0);

    TEST_STEP("Create files in the directory");
    ncreated = create_files(nfiles, pco_iut, rdir);
    if (ncreated != nfiles)
    {
        /*@ assert defect: ncreated < nfiles; */
        TEST_VERDICT("Files aren't created");
    }

    /*@ assert objective: ncreated == nfiles; */
    TEST_SUCCESS;

cleanup:

    if (rdir != NULL)
    {
        TEST_STEP("Remove the directory");
        rc = remove_files(pco_iut, rdir);
        if (rc != 0)
        {
            /*@ assert defect: rc != 0; */
            TEST_VERDICT("Directory isn't removed");
        }

        rpc_rmdir(pco_iut, rdir);

        TEST_STEP("Check if the directory is deleted");
        RPC_AWAIT_ERROR(pco_iut);
        rc = rpc_access(pco_iut, rdir, RPC_F_OK);
        if (rc == 0)
        {
            /*@ assert defect: rc == 0; */
            TEST_VERDICT("The removed directory still exists");
        }
        else if (RPC_ERRNO(pco_iut) != RPC_ENOENT)
        {
            /*@ assert defect: pco_iut->_errno != RPC_ENOENT; */
            TEST_VERDICT("access() failed with an unexpected error: %r",
                         RPC_ERRNO(pco_iut));
        }
    }
    free(rdir);

    TEST_END;
}

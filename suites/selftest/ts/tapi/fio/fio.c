/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI fio test
 *
 * Check TAPI fio
 */

/** @page tapi-tool-fio-fio Run fio and get report
 *
 * @objective Check tapi_fio
 *
 * @param numjobs   number of FIO jobs
 * @param ioengine  FIO I/O engine to use
 * @param rwtype    I/O pattern to use
 * @param runtime   run time in seconds
 * @param size      I/O size
 * @param filesize  size of a file to create
 *
 * @note Either @p size or @p filesize may be absent,
 *       but not both.
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "fio"

#include "fio_suite.h"

/**
 * Create a temporary file for FIO.
 *
 * @param rpcs      RPC server.
 * @param size      Size of the file, may be undefined.
 *
 * @return Name of the file, should be freed.
 */
/*@ requires not_released: te_fc_rpcs_live(rpcs) && te_fc_rpcs_strict(rpcs);
    requires \valid_read(size);
    requires te_fc_jump == 0;
    assigns te_fc_jump, rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump;
    ensures te_fc_rpcs_strict(rpcs);
    ensures te_fc_jump == 0;
    ensures te_fc_result_str(\result); */
static char *
create_file(rcf_rpc_server *rpcs, const te_optional_uintmax_t *size)
{
    char *filename = NULL;
    int fd;

    fd = rpc_mkstemp(rpcs, "te_tmp_fio_XXXXXX", &filename);
    if (size->defined)
        rpc_ftruncate(rpcs, fd, size->value);
    rpc_close(rpcs, fd);

    return filename;
}

/** Options of FIO */
static tapi_fio_opts opts = TAPI_FIO_OPTS_DEFAULTS;

/**
 * Run FIO.
 *
 * @param fio       FIO.
 * @param rwtype    Type of I/O.
 *
 * @return The mean bandwidth in the requested direction.
 */
/*@ requires not_released: te_fc_fio_usable(fio);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0; */
static double
run_fio(tapi_fio *fio, tapi_fio_rwtype rwtype)
{
    tapi_fio_report report;

    TEST_STEP("Start fio");
    CHECK_RC(tapi_fio_start(fio));

    TEST_STEP("Wait for fio completion");
    CHECK_RC(tapi_fio_wait(fio, TAPI_FIO_TIMEOUT_DEFAULT));

    TEST_STEP("Get report");
    CHECK_RC(tapi_fio_get_report(fio, &report));
    tapi_fio_log_report(&report);

    return rwtype == TAPI_FIO_RWTYPE_RANDREAD ?
           report.read.bandwidth.mean : report.write.bandwidth.mean;
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;

    tapi_job_factory_t *factory = NULL;

    tapi_fio *fio = NULL;
    tapi_fio_numjobs_t numjobs;
    tapi_fio_ioengine ioengine;
    tapi_fio_rwtype rwtype;
    int runtime;
    te_optional_uintmax_t size = TE_OPTIONAL_UINTMAX_UNDEF;
    te_optional_uintmax_t filesize = TE_OPTIONAL_UINTMAX_UNDEF;
    double bandwidth;
    char *filename = NULL;

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_FIO_IOENGINE_PARAM(ioengine);
    TEST_GET_FIO_RWTYPE_PARAM(rwtype);
    TEST_GET_FIO_NUMJOBS_PARAM(numjobs);
    TEST_GET_INT_PARAM(runtime);
    TEST_GET_OPT_VALUE_BIN_UNIT_PARAM(size);
    TEST_GET_OPT_VALUE_BIN_UNIT_PARAM(filesize);

    opts.ioengine = ioengine;
    opts.rwtype = rwtype;
    opts.numjobs = numjobs;
    opts.runtime_sec = runtime;
    opts.size = size;

    TEST_STEP("Create a temporary file");
    filename = create_file(pco_iut, &filesize);
    opts.filename = filename;

    TEST_STEP("Initialize tapi_job_factory on pco_iut");
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory));

    TEST_STEP("Initialize FIO");
    fio = tapi_fio_create(&opts, factory, "fio");

    bandwidth = run_fio(fio, rwtype);

    TEST_STEP("Check that there was I/O in the requested direction");
    if (!(bandwidth > 0.0))
    {
        /*@ assert defect: !\gt_double(bandwidth, (double)0.0); */
        TEST_VERDICT("There is no I/O in the report");
    }

    /*@ assert objective: \gt_double(bandwidth, (double)0.0); */
    TEST_SUCCESS;

cleanup:
    if (filename != NULL)
    {
        rpc_unlink(pco_iut, filename);
        free(filename);
    }

    /*@ assert app: (fio == \null || te_fc_fio_usable(fio)) &&
          te_fc_jobs_owed == (fio == \null ? 0 : 1); */
    /*@ assert nth: te_fc_factory_nth(factory, 0); */
    /*@ assert owned: (factory == \null || te_fc_factories_live(factory)) &&
          te_fc_factories_owed == (factory == \null ? 0 : 1); */
    tapi_fio_destroy(fio);
    /*@ assert owned_left:
          (factory == \null || te_fc_factories_live(factory)) &&
          te_fc_factories_owed == (factory == \null ? 0 : 1); */
    tapi_job_factory_destroy(factory);

    TEST_END;
}

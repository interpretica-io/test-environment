/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI ctorrent test
 *
 * Demonstrate the usage of TAPI ctorrent and TAPI bttrack
 *
 * Copyright (C) 2020-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page tapi-tool-torrent-ctorrent Transfer file via tapi_ctorrent
 *
 * @objective Check tapi_ctorrent and tapi_bttrack implementation
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "ctorrent"

#include "ctorrent.h"
#include "tapi_ctorrent.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_sockaddr.h"
#include "tapi_file.h"

#define TMP_DIR "/tmp"

/* How many times the content of the destination file is as expected */
//@ ghost int te_fc_checked;

/** Torrent file on IUT */
static te_string metainfo_iut = TE_STRING_INIT;
/** Torrent file on TST */
static te_string metainfo_tst = TE_STRING_INIT;
/** File which is uploaded by IUT */
static te_string source_file = TE_STRING_INIT;
/** File which is downloaded by TST */
static te_string dest_file = TE_STRING_INIT;
/** File with recent downloaders of the tracker */
static te_string dfile = TE_STRING_INIT;

/** What is changed when a name is set or freed */
#define te_fc_name_assigns(name_) name_.ptr, name_.size, name_.len

/** All names are either set or not yet */
#define te_fc_names \
    (te_fc_string(&metainfo_iut) && te_fc_string(&metainfo_tst) && \
     te_fc_string(&source_file) && te_fc_string(&dest_file) && \
     te_fc_string(&dfile))

/*@ requires te_fc_names;
    assigns te_fc_name_assigns(metainfo_iut),
            te_fc_name_assigns(metainfo_tst),
            te_fc_name_assigns(source_file),
            te_fc_name_assigns(dest_file),
            te_fc_name_assigns(dfile);
    ensures te_fc_string_set(&metainfo_iut);
    ensures te_fc_string_set(&metainfo_tst);
    ensures te_fc_string_set(&source_file);
    ensures te_fc_string_set(&dest_file);
    ensures te_fc_string_set(&dfile); */
static void
generate_file_names(void)
{
    tapi_file_make_custom_pathname(&metainfo_iut, TMP_DIR, "_iut.torrent");
    tapi_file_make_custom_pathname(&metainfo_tst, TMP_DIR, "_tst.torrent");
    tapi_file_make_custom_pathname(&source_file, TMP_DIR, "_source");
    tapi_file_make_custom_pathname(&dest_file, TMP_DIR, "_dest");
    tapi_file_make_custom_pathname(&dfile, TMP_DIR, "_dfile");
}

/*@ requires te_fc_str(dest_ta) && te_fc_str(dest_file) &&
      te_fc_str(content);
    requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
    assigns te_fc_jump, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures checked: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_dest_content(const char *dest_ta, const char *dest_file,
                   const char *content)
{
    char *dest_content = NULL;

    CHECK_RC(tapi_file_read_ta(dest_ta, dest_file, &dest_content));
    if (strcmp(content, dest_content) != 0)
    {
        /*@ assert defect: !te_fc_same_str(content, dest_content); */
        TEST_VERDICT("Contents of source and destination files do not match");
    }
    /*@ assert same: te_fc_same_str(content, dest_content); */
    //@ ghost te_fc_checked++;

    RING("The contents are equal");
    free(dest_content);
}

/**
 * Remove a file and free its name.
 *
 * @param ta        Test Agent.
 * @param file      Name of the file.
 */
/*@ requires te_fc_str(ta) && te_fc_string(file);
    assigns file->ptr, file->size, file->len; */
static void
cleanup_file(const char *ta, te_string *file)
{
    if (file->ptr != NULL && tapi_file_ta_unlink_fmt(ta, "%s", file->ptr) != 0)
        ERROR("Failed to remove file '%s' from TA '%s'", file->ptr, ta);

    te_string_free(file);
}

/**
 * Remove all files which are made by the test.
 *
 * @param iut_ta    Test Agent on IUT.
 * @param tst_ta    Test Agent on TST.
 */
/*@ requires agents: te_fc_str(iut_ta) && te_fc_str(tst_ta);
    requires names: te_fc_names;
    assigns te_fc_name_assigns(metainfo_iut),
            te_fc_name_assigns(metainfo_tst),
            te_fc_name_assigns(source_file),
            te_fc_name_assigns(dest_file); */
static void
cleanup_files(const char *iut_ta, const char *tst_ta)
{
    cleanup_file(iut_ta, &metainfo_iut);
    cleanup_file(tst_ta, &metainfo_tst);
    cleanup_file(iut_ta, &source_file);
    cleanup_file(tst_ta, &dest_file);
}

/** Options of the tracker */
static tapi_bttrack_opt opt;
/** Options of ctorrent on IUT */
static tapi_ctorrent_opt opt_iut;
/** Options of ctorrent on TST */
static tapi_ctorrent_opt opt_tst;

/**
 * Start the tracker and check that it is running.
 *
 * @param tracker       Tracker.
 */
/*@ requires te_fc_bttrack_usable(tracker);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0; */
static void
start_tracker(tapi_bttrack_app *tracker)
{
    te_errno rc_tracker_wait;

    TEST_STEP("Start the torrent tracker");
    CHECK_RC(tapi_bttrack_start(tracker));

    TEST_STEP("Check that torrent tracker is running");
    rc_tracker_wait = tapi_bttrack_wait(tracker, TE_SEC2MS(10));
    if (TE_RC_GET_ERROR(rc_tracker_wait) != TE_EINPROGRESS)
    {
        /*@ assert defect: te_fc_error(rc_tracker_wait) != TE_EINPROGRESS; */
        TEST_VERDICT("Torrent tracker is not running");
    }
}

/**
 * Create the file to be transferred and metainfo files.
 *
 * @param ta_iut        Test Agent on IUT.
 * @param ta_tst        Test Agent on TST.
 * @param factory_iut   Job factory on IUT.
 * @param tracker       Tracker.
 * @param metainfo_iut  Metainfo file on IUT.
 * @param metainfo_tst  Metainfo file on TST.
 * @param source_file   File to be transferred.
 * @param content       Contents of the file.
 */
/*@ requires te_fc_str(ta_iut) && te_fc_str(ta_tst);
    requires te_fc_factory_usable(factory_iut);
    requires te_fc_bttrack_usable(tracker);
    requires te_fc_str(metainfo_iut) && te_fc_str(metainfo_tst) &&
      te_fc_str(source_file) && te_fc_str(content);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0; */
static void
create_files(const char *ta_iut, const char *ta_tst,
             tapi_job_factory_t *factory_iut, tapi_bttrack_app *tracker,
             const char *metainfo_iut, const char *metainfo_tst,
             const char *source_file, const char *content)
{
    te_errno rc_create_metainfo;

    TEST_STEP("Create a file to be transferred");
    CHECK_RC(tapi_file_create_ta(ta_iut, source_file, "%s",
                                 content));

    TEST_STEP("Create metainfo file on iut");
    rc_create_metainfo = tapi_ctorrent_create_metainfo_file(factory_iut,
                                                            tracker,
                                                            metainfo_iut,
                                                            source_file,
                                                            -1);
    if (TE_RC_GET_ERROR(rc_create_metainfo) != TE_EEXIST)
    {
        if (rc_create_metainfo != 0)
        {
            /*@ assert defect: rc_create_metainfo != 0; */
            TEST_FAIL("Failed to create metainfo file, error %r",
                      rc_create_metainfo);
        }
    }
    else
    {
        WARN("The file already exists");
        TEST_SUBSTEP("Remove the file");
        CHECK_RC(tapi_file_ta_unlink_fmt(ta_iut, "%s",
                                         metainfo_iut));

        TEST_SUBSTEP("Create the metainfo file again");
        CHECK_RC(tapi_ctorrent_create_metainfo_file(factory_iut, tracker,
                                                    metainfo_iut,
                                                    source_file, -1));
    }

    TEST_STEP("Copy the file to tst");
    CHECK_RC(tapi_file_copy_ta(ta_iut, metainfo_iut,
                               ta_tst, metainfo_tst));
}

/**
 * Transfer the file, stop and continue if it takes long.
 *
 * @param app_iut   ctorrent which has the file.
 * @param app_tst   ctorrent which downloads it.
 */
/*@ requires te_fc_ctorrent_usable(app_iut) && te_fc_ctorrent_usable(app_tst);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0; */
static void
download(tapi_ctorrent_app *app_iut, tapi_ctorrent_app *app_tst)
{
    bool completed;

    TEST_STEP("Start seeding on iut");
    CHECK_RC(tapi_ctorrent_start(app_iut));

    TEST_STEP("Start downloading on tst");
    CHECK_RC(tapi_ctorrent_start(app_tst));

    VSLEEP(10, "Wait for some time");

    TEST_STEP("Check completion");
    CHECK_RC(tapi_ctorrent_check_completion(app_tst, TE_SEC2MS(60),
                                            &completed));
    if (completed)
    {
        RING("The download is completed");
        return;
    }
    RING("The download is not completed");

    TEST_STEP("Stop ctorrent on tst");
    CHECK_RC(tapi_ctorrent_stop(app_tst, TE_SEC2MS(10)));

    VSLEEP(5, "Do not download on tst");

    TEST_STEP("Continue downloading on tst");
    CHECK_RC(tapi_ctorrent_start(app_tst));

    TEST_STEP("Wait for completion");
    CHECK_RC(tapi_ctorrent_wait_completion(app_tst, TE_SEC2MS(60)));
}

int
main(int argc, char **argv)
{
    rcf_rpc_server         *pco_iut     = NULL;
    rcf_rpc_server         *pco_tst     = NULL;
    const struct sockaddr  *iut_addr    = NULL;
    const char             *iut_ip      = NULL;
    tapi_job_factory_t     *factory_iut = NULL;
    tapi_job_factory_t     *factory_tst = NULL;

    tapi_bttrack_app  *tracker = NULL;

    tapi_ctorrent_app *app_iut = NULL;
    tapi_ctorrent_app *app_tst = NULL;

    const char *content = "Source file content";

    /* Variables are set when they are defined */
    /*@ admit names: te_fc_names; */

    TEST_START;
    //@ ghost te_fc_checked = 0;
    opt = tapi_bttrack_default_opt;
    opt_iut = tapi_ctorrent_default_opt;
    opt_tst = tapi_ctorrent_default_opt;

    generate_file_names();

    TEST_GET_PCO(pco_iut);
    TEST_GET_PCO(pco_tst);

    TEST_STEP("Initialize factory on pco_iut");
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory_iut));

    TEST_STEP("Initialize factory on pco_tst");
    CHECK_RC(tapi_job_factory_rpc_create(pco_tst, &factory_tst));

    TEST_STEP("Get IUT ip");
    TEST_GET_ADDR(pco_iut, iut_addr);
    iut_ip = te_sockaddr_get_ipstr(iut_addr);
    if (iut_ip == NULL)
    {
        /*@ assert defect: iut_ip == \null; */
        TEST_FAIL("Failed to get pco_iut ip address");
    }

    TEST_STEP("Create torrent tracker on pco_iut");
    opt.dfile = dfile.ptr;
    CHECK_RC(tapi_bttrack_create(factory_iut, iut_ip, &opt, &tracker));

    start_tracker(tracker);
    create_files(pco_iut->ta, pco_tst->ta, factory_iut, tracker,
                 metainfo_iut.ptr, metainfo_tst.ptr, source_file.ptr, content);

    TEST_STEP("Create ctorrent app on iut");
    opt_iut.metainfo_file = metainfo_iut.ptr;
    opt_iut.save_to_file  = source_file.ptr;
    CHECK_RC(tapi_ctorrent_create_app(factory_iut, &opt_iut, &app_iut));

    TEST_STEP("Create ctorrent app on tst");
    opt_tst.metainfo_file = metainfo_tst.ptr;
    opt_tst.save_to_file  = dest_file.ptr;
    CHECK_RC(tapi_ctorrent_create_app(factory_tst, &opt_tst, &app_tst));

    download(app_iut, app_tst);

    TEST_STEP("Check that contents of source and destination files match");
    check_dest_content(pco_tst->ta, dest_file.ptr, content);

    /*@ assert objective: te_fc_checked == 1; */
    TEST_SUCCESS;

cleanup:
    /* What is known is said piece by piece, all at once is too much */
    /*@ assert tracker_nth: te_fc_app_nth(tracker, 0); */
    /*@ assert app_iut_nth: te_fc_app_nth(app_iut, 1); */
    /*@ assert app_tst_nth: te_fc_app_nth(app_tst, 2); */
    /*@ assert tracker_usable:
          tracker == \null || te_fc_bttrack_usable(tracker); */
    /*@ assert app_iut_usable:
          app_iut == \null || te_fc_ctorrent_usable(app_iut); */
    /*@ assert app_tst_usable:
          app_tst == \null || te_fc_ctorrent_usable(app_tst); */
    /*@ assert tracker_app_iut: tracker == \null || app_iut == \null ||
          tracker->job != app_iut->job; */
    /*@ assert tracker_app_tst: tracker == \null || app_tst == \null ||
          tracker->job != app_tst->job; */
    /*@ assert app_iut_app_tst: app_iut == \null || app_tst == \null ||
          app_iut->job != app_tst->job; */
    /*@ assert apps: te_fc_jobs_owed ==
          (tracker == \null ? 0 : 1) +
          (app_iut == \null ? 0 : 1) +
          (app_tst == \null ? 0 : 1); */
    /*@ assert nth:
          te_fc_factory_nth(factory_iut, 0) &&
          te_fc_factory_nth(factory_tst, 1); */
    /*@ assert factory_iut_live:
          factory_iut == \null || te_fc_factories_live(factory_iut); */
    /*@ assert factory_tst_live:
          factory_tst == \null || te_fc_factories_live(factory_tst); */
    /*@ assert factories_differ:
          factory_iut == \null || factory_iut != factory_tst; */
    /*@ assert owned: te_fc_factories_owed ==
          (factory_iut == \null ? 0 : 1) +
          (factory_tst == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_bttrack_destroy(tracker));
    /*@ assert apps_left: te_fc_jobs_owed ==
          (app_iut == \null ? 0 : 1) +
          (app_tst == \null ? 0 : 1); */
    /*@ assert iut_left:
          app_iut == \null || te_fc_ctorrent_usable(app_iut); */
    /*@ assert tst_left:
          app_tst == \null || te_fc_ctorrent_usable(app_tst); */
    CLEANUP_CHECK_RC(tapi_ctorrent_destroy(app_iut, TE_SEC2MS(10)));
    /*@ assert app_left: te_fc_jobs_owed ==
          (app_tst == \null ? 0 : 1); */
    CLEANUP_CHECK_RC(tapi_ctorrent_destroy(app_tst, TE_SEC2MS(10)));

    /* Applications are not factories, so nothing is changed above */
    /*@ assert still_iut_live:
          factory_iut == \null || te_fc_factories_live(factory_iut); */
    /*@ assert still_tst_live:
          factory_tst == \null || te_fc_factories_live(factory_tst); */
    tapi_job_factory_destroy(factory_iut);
    /*@ assert tst_live_left:
          factory_tst == \null || te_fc_factories_live(factory_tst); */
    /*@ assert owned_left:
          te_fc_factories_owed == (factory_tst == \null ? 0 : 1); */
    tapi_job_factory_destroy(factory_tst);
    /*@ assert nothing_owned: te_fc_factories_owed == 0; */

    if (pco_iut != NULL && pco_tst != NULL)
        cleanup_files(pco_iut->ta, pco_tst->ta);
    te_string_free(&dfile);

    TEST_END;
}

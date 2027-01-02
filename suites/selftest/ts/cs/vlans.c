/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check VLAN support in Configurator
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page cs-vlans Add and delete VLAN interfaces
 *
 * @objective Check that VLAN interfaces can be added and deleted both
 *            directly and with TAPI, and that Configurator sees it.
 *
 * @par Scenario:
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "vlans"

#include "te_config.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "te_str.h"
#include "conf_api.h"
#include "tapi_test.h"
#include "tapi_cfg_base.h"

/** Test Agent where VLAN interfaces are created */
#define TA "Agt_A"
/** VLAN which is added directly */
#define VLAN_CFG 12
/** VLAN which is added with TAPI */
#define VLAN_TAPI 10

//@ ghost int te_fc_checked;

/**
 * Check whether Configurator has a VLAN and give a verdict if it is not as
 * expected.
 *
 * @param if_name   Name of the parent interface.
 * @param vid       VLAN ID.
 * @param expected  Whether the VLAN should be there.
 */
/*@ requires te_fc_str(if_name);
    requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
    assigns te_fc_jump, te_fc_cfg_state, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_vlan(const char *if_name, unsigned int vid, bool expected)
{
    cfg_handle handle;
    te_errno rc;

    rc = cfg_find_fmt(&handle, "/agent:" TA "/interface:%s/vlans:%u",
                      if_name, vid);
    if (rc != 0 && TE_RC_GET_ERROR(rc) != TE_ENOENT)
    {
        /*@ assert defect: rc != 0 && te_fc_error(rc) != TE_ENOENT; */
        TEST_VERDICT("Failed to look for a VLAN: %r", rc);
    }
    if ((rc == 0) != expected)
    {
        /*@ assert defect: !(rc == 0 <==> expected); */
        TEST_VERDICT("VLAN is %s", expected ? "not found after it is added" :
                     "found after it is deleted");
    }
    //@ ghost te_fc_checked++;
}

int
main(int argc, char *argv[])
{
    char *if_name = NULL;
    char *vlan_ifn = NULL;
    char *vlan_oid = NULL;
    cfg_handle *handles = NULL;
    unsigned int n_handles = 0;
    cfg_handle new_addr;
    struct sockaddr_in sa = { .sin_family = AF_INET };
    bool vlan_cfg_added = false;
    bool vlan_tapi_added = false;

    TEST_START;
    //@ ghost te_fc_checked = 0;

    TEST_STEP("Find an interface on the Test Agent");
    CHECK_RC(cfg_find_pattern("/agent:" TA "/interface:*", &n_handles,
                              &handles));
    if (n_handles < 1)
    {
        /*@ assert defect: n_handles == 0; */
        TEST_FAIL("There is no any accessible interface on " TA);
    }
    CHECK_RC(cfg_get_inst_name(handles[n_handles - 1], &if_name));

    TEST_STEP("Add a VLAN to the interface, check that it is there");
    check_vlan(if_name, VLAN_CFG, false);
    rc = cfg_add_instance_fmt(NULL, CVT_NONE, NULL,
                              "/agent:" TA "/interface:%s/vlans:%u",
                              if_name, VLAN_CFG);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to add a VLAN: %r", rc);
    }
    vlan_cfg_added = true;
    check_vlan(if_name, VLAN_CFG, true);

    TEST_STEP("Delete the VLAN, check that it is not there");
    rc = cfg_del_instance_fmt(false, "/agent:" TA "/interface:%s/vlans:%u",
                              if_name, VLAN_CFG);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to delete a VLAN: %r", rc);
    }
    vlan_cfg_added = false;
    check_vlan(if_name, VLAN_CFG, false);

    TEST_STEP("Add a VLAN with TAPI, check that it is there");
    rc = tapi_cfg_base_if_add_vlan(TA, if_name, VLAN_TAPI, &vlan_ifn);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to add a VLAN with TAPI: %r", rc);
    }
    vlan_tapi_added = true;
    check_vlan(if_name, VLAN_TAPI, true);

    TEST_STEP("Add an IP address to the VLAN interface");
    RING("Name of the created VLAN interface: %s", vlan_ifn);
    vlan_oid = te_string_fmt("/agent:" TA "/interface:%s", vlan_ifn);
    sa.sin_addr.s_addr = htonl(0xc0a80001);
    rc = tapi_cfg_base_add_net_addr(vlan_oid, CONST_SA(&sa), 24, false,
                                    &new_addr);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to add an IP address to a VLAN interface: %r",
                     rc);
    }

    TEST_STEP("Delete the VLAN with TAPI, check that it is not there");
    rc = tapi_cfg_base_if_del_vlan(TA, if_name, VLAN_TAPI);
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("Failed to delete a VLAN with TAPI: %r", rc);
    }
    vlan_tapi_added = false;
    check_vlan(if_name, VLAN_TAPI, false);

    /*@ assert objective: te_fc_checked == 5 && rc == 0; */
    TEST_SUCCESS;

cleanup:
    if (vlan_cfg_added)
    {
        CLEANUP_CHECK_RC(cfg_del_instance_fmt(
                             false, "/agent:" TA "/interface:%s/vlans:%u",
                             if_name, VLAN_CFG));
    }
    if (vlan_tapi_added)
        CLEANUP_CHECK_RC(tapi_cfg_base_if_del_vlan(TA, if_name, VLAN_TAPI));
    free(handles);
    free(if_name);
    free(vlan_ifn);
    free(vlan_oid);

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

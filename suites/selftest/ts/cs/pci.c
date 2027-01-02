/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI PCI functions testing
 *
 * TAPI PCI functions testing.
 */

/** @page cs-pci A sample of PCI management TAPI
 *
 * @objective Check that PCI management routines work correctly.
 *
 * @par Scenario:
 *
 * @author Artem Andreev <Artem.Andreev@oktetlabs.ru>
 */

#define TE_TEST_NAME "cs/pci"


#ifndef TEST_START_VARS
#define TEST_START_VARS TEST_START_ENV_VARS
#endif

#ifndef TEST_START_SPECIFIC
#define TEST_START_SPECIFIC TEST_START_ENV
#endif

#ifndef TEST_END_SPECIFIC
#define TEST_END_SPECIFIC TEST_END_ENV
#endif

#include "te_config.h"
#include "conf_api.h"
#include "tapi_cfg_pci.h"
#include "tapi_cfg_base.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_file.h"
#include "te_vector.h"

/* What for_each_pci_instance() changes, see tools/frama-c/README.md */
#define TE_FC_CB_ASSIGNS \
    te_fc_jump, vnd_oids.data.ptr, vnd_oids.data.size, vnd_oids.data.len
#define TE_FC_CB_INVARIANT \
    te_fc_jump == 0 && te_fc_strings(&vnd_oids)

/* A vector of strings */
/*@ predicate te_fc_strings{L}(te_vec *vec) =
      vec->element_size == sizeof(char *); */

//@ ghost int te_fc_classes;
//@ ghost int te_fc_configs;

/*@ requires \valid((te_vec *)data);
    requires te_fc_strings((te_vec *)data) && te_fc_jump == 0;
    assigns te_fc_jump, ((te_vec *)data)->data.ptr,
            ((te_vec *)data)->data.size, ((te_vec *)data)->data.len;
    ensures te_fc_jump == 0 && te_fc_strings((te_vec *)data); */
static te_errno
for_each_pci_instance(cfg_handle handle, void *data)
{
    char *oid = NULL;
    te_vec *list = data;

    CHECK_RC(cfg_get_oid_str(handle, &oid));
    CHECK_RC(TE_VEC_APPEND(list, oid));

    return 0;
}

/*@ requires te_fc_str(ta) && te_fc_str(pci_oid) && te_fc_str(vnd_oid);
    requires te_fc_jump == 0 && te_fc_configs < INT_MAX;
    assigns te_fc_jump, te_fc_cfg_state, te_fc_configs;
    ensures te_fc_jump == 0;
    ensures checked: te_fc_configs == \old(te_fc_configs) + 1; */
static void
check_spdk_config(const char *ta, const char *pci_oid, const char *vnd_oid)
{
    char *filename;
    char *filename2;
    char *filename3;
    te_errno rc;
    unsigned int class_id;
    char *contents1;
    char *contents2;
    const char *name1;
    const char *name2;
    const te_errno exp_notblk = TE_RC(TE_TA_UNIX, TE_ENOTBLK);
    const te_errno exp_exist = TE_RC(TE_CS, TE_EEXIST);
    const te_errno exp_noent = TE_RC(TE_CS, TE_ENOENT);

    CHECK_RC(tapi_cfg_pci_get_class(pci_oid, &class_id, NULL, NULL));
    if (class_id != TE_PCI_CLASS_MASS_STORAGE_CONTROLLER)
    {
        rc = tapi_cfg_pci_get_spdk_config_filename(pci_oid, "Test",
                                                   true, &filename);
        if (rc != exp_notblk)
        {
            /*@ assert defect: rc != exp_notblk; */
            TEST_VERDICT("SPDK config added to a non-storage device");
        }

        rc = tapi_cfg_pci_get_spdk_config_filename(vnd_oid, "Test",
                                                   true, &filename);
        if (rc != exp_notblk)
        {
            /*@ assert defect: rc != exp_notblk; */
            TEST_VERDICT("SPDK config added to a non-storage device");
        }
        //@ ghost te_fc_configs++;
        return;
    }

    CHECK_RC(tapi_cfg_pci_get_spdk_config_filename(pci_oid, "Test",
                                                   true, &filename));
    rc = tapi_cfg_pci_get_spdk_config_filename(pci_oid, "Test",
                                               true, &filename);
    if (rc != exp_exist)
    {
        /*@ assert defect: rc != exp_exist; */
        TEST_VERDICT("Duplicate SPDK config was added");
    }

    CHECK_RC(tapi_cfg_pci_get_spdk_config_filename(vnd_oid, "Test",
                                                   false, &filename2));
    if (strcmp(filename, filename2) != 0)
    {
        ERROR("Two filenames of the same SPDK config differ: '%s' vs '%s'",
              filename, filename2);
        /*@ assert defect: !te_fc_same_str(filename, filename2); */
        TEST_VERDICT("Config filenames differ");
    }

    rc = tapi_cfg_pci_get_spdk_config_filename(vnd_oid, "Test1",
                                               false, &filename3);
    if (rc != exp_noent)
    {
        /*@ assert defect: rc != exp_noent; */
        TEST_VERDICT("Non-existing SPDK config file was retrieved");
    }
    CHECK_RC(tapi_cfg_pci_get_spdk_config_filename(vnd_oid, "Test1",
                                                   true, &filename3));
    if (strcmp(filename, filename3) == 0)
    {
        ERROR("Two filenames of different SPDK configs are the same '%s'",
              filename3);
        /*@ assert defect: te_fc_same_str(filename, filename3); */
        TEST_VERDICT("Config filenames are the same");
    }

    CHECK_RC(tapi_file_read_ta(ta, filename, &contents1));
    CHECK_RC(tapi_file_read_ta(ta, filename3, &contents2));
    name1 = strstr(contents1, "\"Test\"");
    name2 = strstr(contents2, "\"Test1\"");
    if (name1 == NULL || name2 == NULL)
    {
        /*@ assert defect: name1 == \null || name2 == \null; */
        TEST_VERDICT("No config name in JSON file");
    }

    free(contents1);
    free(contents2);
    free(filename);
    free(filename2);
    free(filename3);
    //@ ghost te_fc_configs++;
}

/*@ requires te_fc_str(oid);
    requires te_fc_jump == 0 && te_fc_classes < INT_MAX;
    assigns te_fc_jump, te_fc_cfg_state, te_fc_classes;
    ensures te_fc_jump == 0;
    ensures checked: te_fc_classes == \old(te_fc_classes) + 1; */
static void
check_pci_class(const char *oid)
{
    unsigned int class_id;
    unsigned int subclass_id;
    unsigned int intf_id;

    CHECK_RC(tapi_cfg_pci_get_class(oid, &class_id, &subclass_id, &intf_id));

    /*
     * We assume that all reserved PCI functions are either network devices
     * or NVMe controllers. That may change in the future.
     */

    if (class_id == TE_PCI_CLASS_NETWORK_CONTROLLER)
    {
        if (subclass_id != TE_PCI_SUBCLASS_ETHERNET_CONTROLLER)
        {
            /*@ assert defect:
                  subclass_id != TE_PCI_SUBCLASS_ETHERNET_CONTROLLER; */
            TEST_VERDICT("Unexpected subclass %s (%04x)",
                         te_pci_subclass_id2str(subclass_id), subclass_id);
        }

        if (intf_id !=
            te_pci_progintf_default(TE_PCI_SUBCLASS_ETHERNET_CONTROLLER))
        {
            /*@ assert defect:
                  intf_id != TE_PCI_SUBCLASS_ETHERNET_CONTROLLER * 0x100; */
            TEST_VERDICT("Unexpected interface %s (%06x)",
                         te_pci_progintf_id2str(intf_id), intf_id);
        }
    }
    else if (class_id == TE_PCI_CLASS_MASS_STORAGE_CONTROLLER)
    {
        if (subclass_id != TE_PCI_SUBCLASS_NON_VOLATILE_MEMORY_CONTROLLER)
        {
            /*@ assert defect: subclass_id !=
                  TE_PCI_SUBCLASS_NON_VOLATILE_MEMORY_CONTROLLER; */
            TEST_VERDICT("Unexpected subclass %s (%04x)",
                         te_pci_subclass_id2str(subclass_id), subclass_id);
        }

        if (intf_id != TE_PCI_PROG_INTERFACE_NVM_CONTROLLER_NVME)
        {
            /*@ assert defect:
                  intf_id != TE_PCI_PROG_INTERFACE_NVM_CONTROLLER_NVME; */
            TEST_VERDICT("Unexpected interface %s (%06x)",
                         te_pci_progintf_id2str(intf_id), intf_id);
        }
    }
    else
    {
        /*@ assert defect: class_id != TE_PCI_CLASS_NETWORK_CONTROLLER &&
              class_id != TE_PCI_CLASS_MASS_STORAGE_CONTROLLER; */
        TEST_VERDICT("Unexpected class %s (%02x)",
                     te_pci_class_id2str(class_id),
                     class_id);
    }

    RING("Reported class for %s is %s (%02x)", oid,
         te_pci_class_id2str(class_id), class_id);
    RING("Reported subclass for %s is %s (%04x)", oid,
         te_pci_subclass_id2str(subclass_id), subclass_id);
    RING("Reported interface for %s is %s (%06x)", oid,
         te_pci_progintf_id2str(intf_id), intf_id);
    //@ ghost te_fc_classes++;
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    te_vec vnd_oids = TE_VEC_INIT(char *);
    te_vec pci_oids = TE_VEC_INIT(char *);
    unsigned int n_devs;
    unsigned int i;

    TEST_START;
    TEST_GET_PCO(pco_iut);

    TEST_STEP("Get list of PCI devices");
    CHECK_RC(cfg_find_pattern_iter_fmt(for_each_pci_instance, &vnd_oids,
                                       "/agent:%s/hardware:/pci:"
                                       "/vendor:*/device:*/instance:*",
                                       pco_iut->ta));
    n_devs = te_vec_size(&vnd_oids);
    if (n_devs == 0)
        TEST_SKIP("No PCI devices grabbed");
    /*@ admit params: n_devs < 65536; */
    //@ ghost te_fc_classes = te_fc_configs = 0;

    TEST_STEP("Check the resolving of PCI instance OIDs");
    /*@ loop invariant 0 <= i <= n_devs;
        loop invariant pci_oids.element_size == sizeof(char *);
        loop invariant pci_oids.data.len == i * sizeof(char *);
        loop invariant te_fc_jump == 0;
        loop assigns i, rc, te_fc_jump, te_fc_cfg_state, pci_oids.data.ptr,
          pci_oids.data.size, pci_oids.data.len;
        loop variant n_devs - i; */
    for (i = 0; i < n_devs; i++)
    {
        const char *vnd_oid = TE_VEC_GET(char *, &vnd_oids, i);
        char *pci_oid = NULL;

        CHECK_NOT_NULL(vnd_oid);
        CHECK_RC(tapi_cfg_pci_resolve_device_oid(&pci_oid, "%s", vnd_oid));
        CHECK_NOT_NULL(pci_oid);
        CHECK_RC(TE_VEC_APPEND(&pci_oids, pci_oid));
    }

    TEST_STEP("Check that resolving of PCI OIDs is idempotent");
    /*@ loop invariant 0 <= i <= n_devs;
        loop invariant te_fc_jump == 0;
        loop assigns i, rc, te_fc_jump, te_fc_cfg_state;
        loop variant n_devs - i; */
    for (i = 0; i < n_devs; i++)
    {
        const char *exp_oid = TE_VEC_GET(char *, &pci_oids, i);
        char *pci_oid = NULL;

        CHECK_NOT_NULL(exp_oid);
        CHECK_RC(tapi_cfg_pci_resolve_device_oid(&pci_oid, "%s", exp_oid));
        CHECK_NOT_NULL(pci_oid);
        if (strcmp(pci_oid, exp_oid) != 0)
        {
            /*@ assert defect: !te_fc_same_str(pci_oid, exp_oid); */
            TEST_VERDICT("PCI OID '%s' is not resolved to itself, "
                         "got '%s' instead", exp_oid, pci_oid);
        }
        /*@ assert same: te_fc_same_str(pci_oid, exp_oid); */
        free(pci_oid);
    }

    TEST_STEP("Check the device class by PCI instance OID and by PCI OID, "
              "check SPDK config generation");
    /*@ loop invariant 0 <= i <= n_devs;
        loop invariant te_fc_jump == 0;
        loop invariant te_fc_classes == 2 * i && te_fc_configs == i;
        loop assigns i, rc, te_fc_jump, te_fc_cfg_state, te_fc_classes,
          te_fc_configs;
        loop variant n_devs - i; */
    for (i = 0; i < n_devs; i++)
    {
        const char *pci_oid = TE_VEC_GET(char *, &pci_oids, i);
        const char *vnd_oid = TE_VEC_GET(char *, &vnd_oids, i);

        CHECK_NOT_NULL(pci_oid);
        CHECK_NOT_NULL(vnd_oid);
        check_pci_class(vnd_oid);
        check_pci_class(pci_oid);
        check_spdk_config(pco_iut->ta, pci_oid, vnd_oid);
    }

    /*@ assert objective: n_devs > 0 && te_fc_classes == 2 * n_devs &&
          te_fc_configs == n_devs; */
    TEST_SUCCESS;

cleanup:
    te_vec_deep_free(&vnd_oids);
    te_vec_deep_free(&pci_oids);

    TEST_END;
}

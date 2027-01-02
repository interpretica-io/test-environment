/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: PCI devices
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_PCI_H__
#define __TE_FC_TAPI_CFG_PCI_H__

/* It is an inline function, WP cannot see through it */
#define te_pci_progintf_default te_fc_real_te_pci_progintf_default
#include <te_pci.h>
#undef te_pci_progintf_default
#include_next "tapi_cfg_pci.h"

#include <te_framac.h>
#include <conf_api.h>

/*
 * WP does not use contracts of variadic functions. That there is a name is
 * not promised, there is a test of it.
 */
/*@ requires \valid(pci_dev_oid);
    requires te_fc_str(fmt);
    assigns *pci_dev_oid, te_fc_cfg_state;
    ensures \result != 0 ==> *pci_dev_oid == \old(*pci_dev_oid);
    ensures \result == 0 ==> *pci_dev_oid == \null ||
      te_fc_result_str(*pci_dev_oid); */
extern te_errno te_fc_pci_resolve(char **pci_dev_oid, const char *fmt);
#define tapi_cfg_pci_resolve_device_oid(oid_, fmt_, args_...) \
    te_fc_pci_resolve(oid_, fmt_)

/*@ requires te_fc_str(pci_oid);
    requires class_id == \null || \valid(class_id);
    requires subclass_id == \null || \valid(subclass_id);
    requires intf_id == \null || \valid(intf_id);
    assigns *class_id, *subclass_id, *intf_id, te_fc_cfg_state; */
extern te_errno tapi_cfg_pci_get_class(const char *pci_oid,
                                       unsigned int *class_id,
                                       unsigned int *subclass_id,
                                       unsigned int *intf_id);

/* Whether names of files differ is not promised */
/*@ requires te_fc_str(pci_oid) && te_fc_str(cfg_name);
    requires \valid(filename);
    assigns *filename, te_fc_cfg_state;
    ensures \result != 0 ==> *filename == \old(*filename);
    ensures \result == 0 ==> te_fc_result_str(*filename); */
extern te_errno tapi_cfg_pci_get_spdk_config_filename(const char *pci_oid,
                                                      const char *cfg_name,
                                                      bool create,
                                                      char **filename);

/*@ requires subclass < 0x10000;
    assigns \nothing;
    ensures \result == subclass * 0x100; */
extern unsigned int te_pci_progintf_default(unsigned int subclass);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_pci_class_id2str(unsigned int class);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_pci_subclass_id2str(unsigned int subclass);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_pci_progintf_id2str(unsigned int progintf);

#endif /* !__TE_FC_TAPI_CFG_PCI_H__ */

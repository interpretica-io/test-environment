/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: virtual machines
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_VM_H__
#define __TE_FC_TAPI_CFG_VM_H__

#include_next "tapi_cfg_vm.h"

#include <te_framac.h>
#include <conf_api.h>

/* It is not checked that machines are deleted: it is only configuration */

/*@ requires te_fc_str(ta) && te_fc_str(vm_name);
    requires tmpl == \null || te_fc_str(tmpl);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_vm_add(const char *ta, const char *vm_name,
                                const char *tmpl, bool start);

/*@ requires te_fc_str(ta) && te_fc_str(vm_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_vm_del(const char *ta, const char *vm_name);

/*@ requires te_fc_str(ta) && te_fc_str(vm_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_vm_start(const char *ta, const char *vm_name);

/*@ requires te_fc_str(ta) && te_fc_str(vm_name);
    requires te_fc_str(pci_pt_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_vm_pass_pci(const char *ta, const char *vm_name,
                                     const char *pci_pt_name,
                                     unsigned long vendor, unsigned long device,
                                     unsigned long instance);

#endif /* !__TE_FC_TAPI_CFG_VM_H__ */

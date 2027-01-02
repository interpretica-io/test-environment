/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: base configuration
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_BASE_H__
#define __TE_FC_TAPI_CFG_BASE_H__

#include <sys/utsname.h>

#include_next "tapi_cfg_base.h"

#include <te_framac.h>
#include <conf_api.h>

/*@ requires te_fc_str(ta);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *tapi_cfg_base_get_ta_dir(const char *ta,
                                      tapi_cfg_base_ta_dir kind);

/*@ requires te_fc_str(oid);
    requires addr != \null;
    requires cfg_hndl == \null || \valid(cfg_hndl);
    assigns *cfg_hndl, te_fc_cfg_state; */
extern te_errno tapi_cfg_base_add_net_addr(const char *oid,
                                           const struct sockaddr *addr,
                                           int prefix, bool set_bcast,
                                           cfg_handle *cfg_hndl);

/* The name of the host is not set */
/*@ requires te_fc_str(ta);
    requires \valid(uts);
    assigns *uts;
    ensures \result == 0 ==>
      valid_read_string(&uts->sysname[0]) &&
      valid_read_string(&uts->release[0]) &&
      valid_read_string(&uts->version[0]) &&
      valid_read_string(&uts->machine[0]); */
extern te_errno tapi_cfg_base_get_ta_uname(const char *ta,
                                           struct utsname *uts);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(vlan_ifname);
    assigns *vlan_ifname, te_fc_cfg_state;
    ensures \result == 0 ==> te_fc_result_str(*vlan_ifname); */
extern te_errno tapi_cfg_base_if_add_vlan(const char *ta, const char *if_name,
                                          uint16_t vid, char **vlan_ifname);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_base_if_del_vlan(const char *ta, const char *if_name,
                                          uint16_t vid);

/*@ requires te_fc_str(ta) && te_fc_str(ifname) && te_fc_str(peer);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_base_if_add_veth(const char *ta, const char *ifname,
                                          const char *peer);

/*@ requires te_fc_str(ta) && te_fc_str(ifname);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_base_if_del_veth(const char *ta, const char *ifname);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_base_if_vlan_egress_qos_set(const char *ta,
                                                     const char *if_name,
                                                     uint16_t vid,
                                                     uint32_t prio,
                                                     uint8_t pcp);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(pcp);
    assigns *pcp, te_fc_cfg_state; */
extern te_errno tapi_cfg_base_if_vlan_egress_qos_get(const char *ta,
                                                     const char *if_name,
                                                     uint16_t vid,
                                                     uint32_t prio,
                                                     uint8_t *pcp);

/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_base_if_vlan_egress_qos_del(const char *ta,
                                                     const char *if_name,
                                                     uint16_t vid,
                                                     uint32_t prio);

/*@ requires te_fc_str(agent) && \valid(loadavg);
    assigns *loadavg; */
extern te_errno tapi_cfg_base_get_loadavg(const char *agent,
                                          tapi_cfg_base_loadavg *loadavg);

/*@ requires te_fc_str(agent) && \valid(runnable) && \valid(total);
    assigns *runnable, *total; */
extern te_errno tapi_cfg_base_get_proc_number(const char *agent,
                                              uint64_t *runnable,
                                              uint64_t *total);

/*@ requires te_fc_str(agent) && \valid(latest_pid);
    assigns *latest_pid; */
extern te_errno tapi_cfg_base_get_latest_pid(const char *agent,
                                             uint64_t *latest_pid);

#endif /* !__TE_FC_TAPI_CFG_BASE_H__ */

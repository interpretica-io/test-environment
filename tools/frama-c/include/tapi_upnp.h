/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: UPnP
 *
 * All of UPnP is here. Its headers are installed only if TE is built with
 * GUPnP, otherwise add them with -c "-I<te>/lib/tapi_upnp".
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_UPNP_H__
#define __TE_FC_TAPI_UPNP_H__

#include <te_framac.h>
#include <rcf_rpc.h>
#include <tapi_jmp.h>

/* These are inline functions, get them out of the way */
#define tapi_upnp_get_argument_name te_fc_real_tapi_upnp_get_argument_name
#define tapi_upnp_get_argument_direction \
    te_fc_real_tapi_upnp_get_argument_direction
#include_next "tapi_upnp.h"
#include "tapi_upnp_cp.h"
#include "tapi_upnp_device_info.h"
#include "tapi_upnp_service_info.h"
#include "tapi_upnp_content_directory.h"
#include "tapi_upnp_resources.h"
#undef tapi_upnp_get_argument_name
#undef tapi_upnp_get_argument_direction

/*@ requires te_fc_str(ta);
    requires te_fc_str(iface);
    requires target == \null || te_fc_str(target);
    assigns \nothing; */
extern te_errno tapi_upnp_cp_start(const char *ta, const char *target,
                                   const char *iface);

/*@ requires te_fc_str(ta);
    assigns \nothing; */
extern te_errno tapi_upnp_cp_stop(const char *ta);

/*@ requires te_fc_str(ta);
    assigns \nothing; */
extern bool tapi_upnp_cp_started(const char *ta);

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns te_fc_jump;
    ensures te_fc_jump == 0 ==> \result == 0; */
extern te_errno rpc_upnp_cp_connect(rcf_rpc_server *rpcs);
#define rpc_upnp_cp_connect(args_...) TE_FC_CALL(rpc_upnp_cp_connect(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns te_fc_jump;
    ensures te_fc_jump == 0 ==> \result == 0; */
extern te_errno rpc_upnp_cp_disconnect(rcf_rpc_server *rpcs);
#define rpc_upnp_cp_disconnect(args_...) \
    TE_FC_CALL(rpc_upnp_cp_disconnect(args_))

/*
 * Lists. An element is valid, and there is an end of a list, no more is
 * known. Every element takes one from te_fc_upnp_left, so the loop variant
 * is te_fc_upnp_left + (var == \null ? 0 : 1).
 */
extern unsigned int te_fc_upnp_left;

/*@ assigns te_fc_upnp_left;
    ensures \result == \null ||
      (\valid(\result) && te_fc_result_str(\result->name));
    ensures te_fc_upnp_left <= \old(te_fc_upnp_left);
    ensures \result != \null ==> te_fc_upnp_left < \old(te_fc_upnp_left); */
extern tapi_upnp_action *te_fc_upnp_action(tapi_upnp_action *action);

/*@ assigns te_fc_upnp_left;
    ensures \result == \null || \valid(\result);
    ensures te_fc_upnp_left <= \old(te_fc_upnp_left);
    ensures \result != \null ==> te_fc_upnp_left < \old(te_fc_upnp_left); */
extern tapi_upnp_argument *te_fc_upnp_argument(tapi_upnp_argument *argument);

/*@ assigns te_fc_upnp_left;
    ensures \result == \null ||
      (\valid(\result) && te_fc_result_str(\result->uri));
    ensures te_fc_upnp_left <= \old(te_fc_upnp_left);
    ensures \result != \null ==> te_fc_upnp_left < \old(te_fc_upnp_left); */
extern tapi_upnp_resources_uri_node *te_fc_upnp_uri(
                                        tapi_upnp_resources_uri_node *node);

#define TE_FC_UPNP_ITEM(var_, item_) \
    _Generic((var_),                                                \
             tapi_upnp_action *: te_fc_upnp_action,                 \
             tapi_upnp_argument *: te_fc_upnp_argument,             \
             tapi_upnp_resources_uri_node *: te_fc_upnp_uri)(item_)

#undef SLIST_FOREACH
#define SLIST_FOREACH(var_, head_, field_) \
    for ((var_) = TE_FC_UPNP_ITEM(var_, (head_)->slh_first);        \
         (var_) != NULL;                                            \
         (var_) = TE_FC_UPNP_ITEM(var_, (var_)->field_.sle_next))

/*@ requires \valid_read(argument);
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *tapi_upnp_get_argument_name(
                        const tapi_upnp_argument *argument);

/*@ requires \valid_read(argument);
    assigns \nothing; */
extern te_upnp_arg_direction tapi_upnp_get_argument_direction(
                                const tapi_upnp_argument *argument);

/** Values of arguments, tests do not read them */
extern int te_fc_upnp_args_changed;

/*@ requires \valid(argument);
    requires value == \null || te_fc_str(value);
    assigns te_fc_upnp_args_changed; */
extern te_errno tapi_upnp_set_argument_value(tapi_upnp_argument *argument,
                                             const char *value);

/* The list is not changed if it fails, and it may be empty if it does not */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires name == \null || te_fc_str(name);
    requires \valid(devices);
    assigns *devices, te_fc_jump;
    ensures te_fc_jump == 0 && \result == 0 ==>
      devices->slh_first == \null || \valid(devices->slh_first); */
extern te_errno tapi_upnp_get_device_info(rcf_rpc_server *rpcs,
                                          const char *name,
                                          tapi_upnp_devices *devices);
#define tapi_upnp_get_device_info(args_...) \
    TE_FC_CALL(tapi_upnp_get_device_info(args_))

/*@ requires \valid(devices);
    assigns *devices;
    ensures devices->slh_first == \null; */
extern void tapi_upnp_free_device_info(tapi_upnp_devices *devices);

/*@ requires \valid_read(devices);
    assigns \nothing; */
extern void tapi_upnp_print_device_info(const tapi_upnp_devices *devices);

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires device == \null || \valid(device);
    requires service_id == \null || te_fc_str(service_id);
    requires \valid(services);
    assigns *services, te_fc_jump;
    ensures te_fc_jump == 0 && \result == 0 ==>
      services->slh_first == \null || \valid(services->slh_first); */
extern te_errno tapi_upnp_get_service_info(rcf_rpc_server *rpcs,
                                           tapi_upnp_device_info *device,
                                           const char *service_id,
                                           tapi_upnp_services *services);
#define tapi_upnp_get_service_info(args_...) \
    TE_FC_CALL(tapi_upnp_get_service_info(args_))

/*@ requires \valid(services);
    assigns *services;
    ensures services->slh_first == \null; */
extern void tapi_upnp_free_service_info(tapi_upnp_services *services);

/*@ requires \valid_read(services);
    assigns \nothing; */
extern void tapi_upnp_print_service_info(const tapi_upnp_services *services);

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires \valid_read(service);
    requires \valid(action);
    assigns te_fc_jump; */
extern te_errno tapi_upnp_invoke_action(rcf_rpc_server *rpcs,
                                        const tapi_upnp_service_info *service,
                                        tapi_upnp_action *action);
#define tapi_upnp_invoke_action(args_...) \
    TE_FC_CALL(tapi_upnp_invoke_action(args_))

/* What was in the container is released */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires \valid_read(service);
    requires path_filter == \null || te_fc_str(path_filter);
    requires \valid(container);
    assigns *container, te_fc_jump; */
extern te_errno tapi_upnp_cd_get_tree(rcf_rpc_server *rpcs,
                                      const tapi_upnp_service_info *service,
                                      const char *path_filter,
                                      tapi_upnp_cd_container_node *container);
#define tapi_upnp_cd_get_tree(args_...) \
    TE_FC_CALL(tapi_upnp_cd_get_tree(args_))

/*@ requires \valid(root);
    assigns *root; */
extern void tapi_upnp_cd_remove_tree(tapi_upnp_cd_container_node *root);

/*@ requires \valid(container);
    requires \valid(media);
    assigns *media; */
extern te_errno tapi_upnp_resources_get_media_uri(
                    tapi_upnp_cd_container_node *container,
                    tapi_upnp_cd_resource_type type,
                    tapi_upnp_media_uri *media);

/*@ requires \valid(media);
    assigns *media;
    ensures media->slh_first == \null; */
extern void tapi_upnp_resources_free_media_uri(tapi_upnp_media_uri *media);

#endif /* !__TE_FC_TAPI_UPNP_H__ */

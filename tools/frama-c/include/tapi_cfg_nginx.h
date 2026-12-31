/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: nginx in the Configurator
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_NGINX_H__
#define __TE_FC_TAPI_CFG_NGINX_H__

#include_next "tapi_cfg_nginx.h"

#include "te_framac.h"
#include "conf_api.h"

/* What nginx does is not known, it is what tests check */
/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_add(const char *ta, const char *inst_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_del(const char *ta, const char *inst_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_enable(const char *ta, const char *inst_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_disable(const char *ta, const char *inst_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    requires \valid(config_path);
    assigns *config_path;
    ensures \result != 0 ==> *config_path == \old(*config_path);
    ensures \result == 0 ==> te_fc_result_str(*config_path); */
extern te_errno tapi_cfg_nginx_config_path_get(const char *ta,
                                               const char *inst_name,
                                               char **config_path);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    requires \valid(wrk_ps_num);
    assigns *wrk_ps_num; */
extern te_errno tapi_cfg_nginx_wrk_ps_num_get(const char *ta,
                                              const char *inst_name,
                                              unsigned int *wrk_ps_num);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_wrk_ps_num_set(const char *ta,
                                              const char *inst_name,
                                              unsigned int wrk_ps_num);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(srv_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_http_server_add(const char *ta,
                                               const char *inst_name,
                                               const char *srv_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(srv_name) && te_fc_str(entry_name) &&
             te_fc_str(addr_spec);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_http_listen_entry_add(const char *ta,
                                                     const char *inst_name,
                                                     const char *srv_name,
                                                     const char *entry_name,
                                                     const char *addr_spec);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(cmd_prefix);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_cmd_prefix_set(const char *ta,
                                              const char *inst_name,
                                              const char *cmd_prefix);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(srv_name) && te_fc_str(ssl_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_http_server_ssl_name_set(const char *ta,
                                                        const char *inst_name,
                                                        const char *srv_name,
                                                        const char *ssl_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(srv_name) && te_fc_str(entry_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_http_listen_entry_ssl_enable(
                                                    const char *ta,
                                                    const char *inst_name,
                                                    const char *srv_name,
                                                    const char *entry_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(ssl_name);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_ssl_add(const char *ta,
                                       const char *inst_name,
                                       const char *ssl_name);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(ssl_name) && te_fc_str(cert);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_ssl_cert_set(const char *ta,
                                            const char *inst_name,
                                            const char *ssl_name,
                                            const char *cert);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(ssl_name) && te_fc_str(key);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_ssl_key_set(const char *ta,
                                           const char *inst_name,
                                           const char *ssl_name,
                                           const char *key);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(ssl_name) && te_fc_str(ciphers);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_ssl_ciphers_set(const char *ta,
                                               const char *inst_name,
                                               const char *ssl_name,
                                               const char *ciphers);

/*@ requires te_fc_str(ta) && te_fc_str(inst_name) &&
             te_fc_str(ssl_name) && te_fc_str(protocols);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_nginx_ssl_protocols_set(const char *ta,
                                                 const char *inst_name,
                                                 const char *ssl_name,
                                                 const char *protocols);

#endif /* !__TE_FC_TAPI_CFG_NGINX_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: test environment
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_ENV_H__
#define __TE_FC_TAPI_ENV_H__

#include_next "tapi_env.h"

#include "te_framac.h"
#include "rcf_rpc.h"
#include "tapi_jmp.h"

/*@ requires te_fc_str(cfg);
    requires \valid(env);
    assigns *env; */
extern te_errno tapi_env_get(const char *cfg, tapi_env *env);

/*@ requires \valid(env);
    assigns *env; */
extern te_errno tapi_env_free(tapi_env *env);

/*
 * The server belongs to the environment: it can be used, but it is not an
 * object the test has to release.
 */
/*@ requires \valid(env);
    requires te_fc_str(name);
    requires te_fc_room(te_fc_rpcs_num);
    assigns te_fc_rpcs_num,
            te_fc_rpcs[te_fc_rpcs_num].sid,
            te_fc_rpcs[te_fc_rpcs_num].err_jump,
            te_fc_rpcs[te_fc_rpcs_num].iut_err_jump;
    ensures te_fc_rpcs_num == \old(te_fc_rpcs_num) + 1;
    ensures \result == \null ||
      (\result == &te_fc_rpcs[\old(te_fc_rpcs_num)] &&
       te_fc_rpcs[\old(te_fc_rpcs_num)].sid == TE_FC_LINGERS &&
       te_fc_rpcs[\old(te_fc_rpcs_num)].err_jump &&
       te_fc_rpcs[\old(te_fc_rpcs_num)].iut_err_jump); */
extern rcf_rpc_server *tapi_env_get_pco(tapi_env *env, const char *name);

/*@ requires \valid(env);
    requires te_fc_str(name);
    requires addrlen == \null || \valid(addrlen);
    assigns *addrlen;
    ensures \result == \null || \valid_read(\result); */
extern const struct sockaddr *tapi_env_get_addr(tapi_env *env,
                                                const char *name,
                                                socklen_t *addrlen);

/*@ requires \valid(env);
    requires te_fc_str(name);
    assigns \nothing;
    ensures \result == \null ||
      (\valid_read(\result) && te_fc_result_str(\result->if_name)); */
extern const struct if_nameindex *tapi_env_get_if(tapi_env *env,
                                                  const char *name);

/* A test without the environment is not run, whatever the reason is */
#undef TEST_START_ENV
#define TEST_START_ENV \
    do {                                                            \
        rc = tapi_env_get("env", &env);                             \
        if (rc != 0)                                                \
            TEST_STOP;                                              \
    } while (0)

#undef TEST_GET_ADDR
#define TEST_GET_ADDR(pco_, addr_) \
    do {                                                            \
        TEST_GET_ADDR_NO_PORT(addr_);                               \
        if ((pco_) == NULL || te_fc_any() != 0)                     \
            TEST_STOP;                                              \
    } while (0)

/*@ requires \valid(env);
    requires te_fc_str(name);
    assigns \nothing;
    ensures \result == \null || \valid_read(\result); */
extern const tapi_env_if *tapi_env_get_env_if(tapi_env *env,
                                              const char *name);

/*@ requires \valid_read(iface);
    assigns \nothing;
    ensures \result == \null || \valid_read(\result); */
extern const cfg_net_node_t *tapi_env_get_if_net_node(
                                                const tapi_env_if *iface);

/*@ requires \valid(env);
    requires te_fc_str(name);
    assigns \nothing;
    ensures \result == \null ||
      (\valid_read(\result) && te_fc_result_str(\result->ta)); */
extern tapi_env_host *tapi_env_get_host(tapi_env *env, const char *name);

#endif /* !__TE_FC_TAPI_ENV_H__ */

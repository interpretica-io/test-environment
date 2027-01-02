/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Common functions of ATM tests
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __ATM_TS_H__
#define __ATM_TS_H__

#include "te_config.h"

#include "rcf_rpc.h"
#include "ndn_atm.h"
#include "tapi_env.h"
#include "tapi_rpc.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_sockaddr.h"
#include "tapi_socket.h"
#include "tapi_tad.h"
#include "tapi_test.h"

/** Payload type bit telling that there was congestion */
#define ATM_PTI_CONGESTION 0x2

/**
 * Connect a socket of an RPC server to a socket of the agent, ATM cells are
 * sent over them.
 *
 * @param[in]     ta        Agent
 * @param[in]     addr      Address on the agent
 * @param[in]     pco       RPC server
 * @param[in,out] srv_csap  Listening CSAP, it is not there on return
 * @param[out]    pco_s     Socket of the RPC server
 * @param[out]    ta_s      Socket of the agent
 */
/*@ requires te_fc_str(ta) && \valid_read(addr);
    requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires \valid(srv_csap) && \valid(pco_s) && \valid(ta_s);
    requires \separated(srv_csap, pco_s, ta_s, pco);
    assigns *srv_csap, *pco_s, *ta_s, te_fc_jump,
            pco->_errno, pco->err_jump, pco->iut_err_jump;
    ensures *srv_csap == CSAP_INVALID_HANDLE && *pco_s >= 0;
    ensures te_fc_rpcs_strict(pco); */
static inline void
connect_atm_sockets(const char *ta, const struct sockaddr *addr,
                    rcf_rpc_server *pco, csap_handle_t *srv_csap,
                    int *pco_s, int *ta_s)
{
    int enable = 1;

    CHECK_RC(tapi_tcp_server_csap_create(ta, 0, addr, srv_csap));

    *pco_s = rpc_socket(pco, rpc_socket_domain_by_addr(addr),
                        RPC_SOCK_STREAM, RPC_PROTO_DEF);
    rpc_setsockopt(pco, *pco_s, RPC_TCP_NODELAY, &enable);
    rpc_connect(pco, *pco_s, addr);

    CHECK_RC(tapi_tcp_server_recv(ta, 0, *srv_csap, 1000000, ta_s));

    CHECK_RC(tapi_tad_csap_destroy(ta, 0, *srv_csap));
    *srv_csap = CSAP_INVALID_HANDLE;
}

/**
 * Fill the header of a cell, all but the checksum in the last byte of it:
 * TAD does not calculate it.
 *
 * @param hdr           Where to put the header
 * @param gfc           Generic flow control, zero if there is no such field
 * @param vpi           Virtual path
 * @param vci           Virtual channel
 * @param payload_type  Payload type
 * @param clp           Cell loss priority
 */
/*@ requires \valid(hdr + (0 .. ATM_HEADER_LEN - 2));
    assigns hdr[0 .. ATM_HEADER_LEN - 2];
    ensures hdr[0] == (uint8_t)((gfc << 4) | (vpi >> 4));
    ensures hdr[1] == (uint8_t)((vpi << 4) | (vci >> 12));
    ensures hdr[2] == (uint8_t)(vci >> 4);
    ensures hdr[3] ==
      (uint8_t)((vci << 4) | (payload_type << 1) | (clp ? 1 : 0)); */
static inline void
fill_atm_header(uint8_t *hdr, uint8_t gfc, uint16_t vpi, uint16_t vci,
                uint8_t payload_type, bool clp)
{
    hdr[0] = (uint8_t)((gfc << 4) | (vpi >> 4));
    hdr[1] = (uint8_t)((vpi << 4) | (vci >> 12));
    hdr[2] = (uint8_t)(vci >> 4);
    hdr[3] = (uint8_t)((vci << 4) | (payload_type << 1) | (clp ? 1 : 0));
}

#endif /* !__ATM_TS_H__ */

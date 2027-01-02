/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Common functions of tests of TCP connections
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __IPSTACK_TCP_H__
#define __IPSTACK_TCP_H__

#include "te_config.h"

#include "rcf_rpc.h"
#include "tapi_env.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_test.h"
#include "tapi_tcp.h"
#include "tapi_sockaddr.h"
#include "tapi_route_gw.h"

/**
 * Connect an emulated client to a socket. IP and MAC addresses of the client
 * are made up, so the kernel of its host does not interfere.
 *
 * @param[in]  iut_pco      RPC server with the socket
 * @param[in]  tst_ta       Agent with the emulated client
 * @param[in]  iut_addr     Address to listen on
 * @param[in]  tst_addr     Address from the network of the client
 * @param[in]  iut_mac      MAC address of @p iut_if
 * @param[in]  tst_mac      MAC address of @p tst_if
 * @param[in]  iut_if       Interface of the socket
 * @param[in]  tst_if       Interface of the client
 * @param[out] sock         Listening socket at first, then the accepted one
 * @param[out] conn         Emulated connection
 */
/*@ requires te_fc_rpcs_live(iut_pco) && te_fc_str((char *)iut_pco->ta);
    requires te_fc_rpcs_strict(iut_pco);
    requires te_fc_str(tst_ta);
    requires \valid_read(iut_addr) && \valid_read(tst_addr);
    requires \valid_read(iut_mac) && \valid_read(tst_mac);
    requires \valid_read(iut_if) && te_fc_str(iut_if->if_name);
    requires \valid_read(tst_if) && te_fc_str(tst_if->if_name);
    requires \valid(sock) && \valid(conn);
    requires \separated(sock, conn, iut_pco);
    assigns *sock, *conn, te_fc_jump, te_fc_cfg_state,
            iut_pco->_errno, iut_pco->err_jump,
            iut_pco->iut_err_jump;
    ensures *sock >= 0 && *conn > 0;
    ensures te_fc_rpcs_strict(iut_pco); */
static inline void
open_tcp_connection(rcf_rpc_server *iut_pco, const char *tst_ta,
                    const struct sockaddr *iut_addr,
                    const struct sockaddr *tst_addr,
                    const struct sockaddr *iut_mac,
                    const struct sockaddr *tst_mac,
                    const struct if_nameindex *iut_if,
                    const struct if_nameindex *tst_if,
                    int *sock, tapi_tcp_handler_t *conn)
{
    struct sockaddr_in fake_addr;
    uint8_t            fake_mac[ETHER_ADDR_LEN];
    bool               optval = true;
    int                listener;

    fake_addr = *CONST_SIN(tst_addr);
    fake_addr.sin_addr.s_addr =
        htonl((ntohl(fake_addr.sin_addr.s_addr) & 0xffffff00U) |
              (uint32_t)rand_range(50, 100));

    memcpy(fake_mac, tst_mac->sa_data, sizeof(fake_mac));
    fake_mac[ETHER_ADDR_LEN - 1] ^= rand_range(1, UINT8_MAX);

    listener = rpc_socket(iut_pco, RPC_PF_INET, RPC_SOCK_STREAM,
                          RPC_PROTO_DEF);
    *sock = listener;
    rpc_setsockopt(iut_pco, listener, RPC_SO_REUSEADDR, &optval);
    rpc_bind(iut_pco, listener, iut_addr);
    rpc_listen(iut_pco, listener, 1);

    CHECK_RC(tapi_update_arp(iut_pco->ta, iut_if->if_name, NULL, NULL,
                             SA(&fake_addr), fake_mac, false));
    CFG_WAIT_CHANGES;

    CHECK_RC(tapi_tcp_init_connection(tst_ta, TAPI_TCP_CLIENT,
                                      SA(&fake_addr), iut_addr,
                                      tst_if->if_name, fake_mac,
                                      (const uint8_t *)iut_mac->sa_data,
                                      0, conn));
    CHECK_RC(tapi_tcp_wait_open(*conn, 3000));

    *sock = rpc_accept(iut_pco, listener, NULL, NULL);
    rpc_close(iut_pco, listener);
}

/* How many times the socket got what was expected, for proofs only */
//@ ghost int te_fc_checked;

/**
 * Check that a socket gets the data, or that nothing comes.
 *
 * @param pco           RPC server with the socket
 * @param sock          Socket
 * @param exp_data      Expected data
 * @param buf           Buffer of the same length
 * @param len           Length of the data
 * @param expected      Whether the data is to be received
 */
/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires sock >= 0 && 0 < len <= INT_MAX;
    requires \valid_read(exp_data + (0 .. len - 1));
    requires \valid(buf + (0 .. len - 1));
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump, buf[0 .. len - 1], pco->_errno, pco->err_jump,
            pco->iut_err_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static inline void
check_socket_data(rcf_rpc_server *pco, int sock, const uint8_t *exp_data,
                  uint8_t *buf, size_t len, bool expected)
{
    bool    readable;
    ssize_t received = 0;

    RPC_GET_READABILITY(readable, pco, sock, 1);

    if (readable != expected)
    {
        /*@ assert defect: readable != expected; */
        if (expected)
            TEST_FAIL("Can not receive TCP packet");
        else
            TEST_FAIL("TCP packet was received despite of "
                      "incorrect checksum");
    }

    if (expected)
    {
        received = rpc_recv(pco, sock, buf, len, 0);
        if (received != (ssize_t)len)
        {
            /*@ assert defect: received != len; */
            TEST_FAIL("Number of sent bytes differs from "
                      "number of received bytes");
        }
        if (memcmp(exp_data, buf, len) != 0)
        {
            /*@ assert defect: !te_fc_same_bytes(exp_data, len, 1, buf); */
            TEST_FAIL("Received data corrupted");
        }
    }

    /*@ assert objective_data: readable == expected &&
          (expected ==> received == len &&
           te_fc_same_bytes(exp_data, len, 1, buf)); */
    //@ ghost te_fc_checked++;
}

#endif /* !__IPSTACK_TCP_H__ */

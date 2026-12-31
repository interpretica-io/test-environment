/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check TCP/IP4/ETH CSAP data-sending behaviour
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page ipstack-ip4_send_msg_tcp Send and receive TCP packets via
 *        tapi_tpc_send_msg and tapi_tcp_recv_msg function.
 *
 * @objective Check usability of functions tapi_tcp_send_msg
 *            and tapi_tcp_recv_msg.
 *
 * @param pco_iut       TA wich will be TCP server
 * @param pco_tst       TA wich will be TCP client
 * @param iut_addr      IUT local IPv4 address
 * @param tst_addr      TST local IPv4 address
 * @param iut_mac       IUT local MAC address
 * @param tst_mac       TST remote MAC address
 *
 * @par Scenario:
 *
 * -# Create TCP socket on @p pco_iut.
 * -# Send TCP init connection packet from @p pco_tst
 * -# Accept TCP connection on @p pco_iut.
 * -# Send TCP packet via socket from @p pco_iut
 * -# Receive TCP packet via tapi_tcp_recv_msg function on @p pco_tst
 * -# Send TCP packet via tapi_tcp_send_msg function from @p pco_tst
 * -# Receive TCP packet via socket on @p pco_iut
 * -# Close connection by sending RST from @p pco_tst.
 *
 */
#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME "ipstack/ip4_send_msg_tcp"

#define TEST_START_VARS     TEST_START_ENV_VARS
#define TEST_START_SPECIFIC TEST_START_ENV
#define TEST_END_SPECIFIC   TEST_END_ENV

#include "te_config.h"

#if HAVE_STRING_H
#include <string.h>
#endif

#if HAVE_NETINET_IP_H
#include <netinet/ip.h>
#endif

#include "tad_common.h"
#include "rcf_rpc.h"
#include "asn_usr.h"
#include "ndn_ipstack.h"
#include "tapi_ndn.h"
#include "tapi_env.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_test.h"
#include "tapi_rpc_params.h"
#include "tapi_mem.h"
#include "tapi_tcp.h"
#include "tapi_sockaddr.h"
#include "tapi_route_gw.h"
#include "ipstack_tcp.h"

/* How many times the message was as expected, for proofs only */
//@ ghost int te_fc_msg_checked;

/* Check that tapi_tcp_recv_msg() gets what is sent via the socket */
/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires sock >= 0 && conn != 0;
    requires 0 < len <= INT_MAX;
    requires \valid_read(send_buf + (0 .. len - 1));
    requires \valid(recv_buf + (0 .. len - 1));
    requires te_fc_msg_checked < INT_MAX;
    assigns te_fc_msg_checked, te_fc_jump, recv_buf[0 .. len - 1],
            pco->_errno, pco->err_jump, pco->iut_err_jump;
    ensures counted: te_fc_msg_checked == \old(te_fc_msg_checked) + 1;
    ensures te_fc_rpcs_strict(pco); */
static void
check_recv_msg(rcf_rpc_server *pco, int sock, tapi_tcp_handler_t conn,
               const uint8_t *send_buf, uint8_t *recv_buf, size_t len)
{
    size_t  recv_bytes;
    ssize_t sent;
    uint8_t flags;

    /* Send data via socket. */
    recv_bytes = len;
    sent = rpc_send(pco, sock, send_buf, len, 0);
    if (sent != (ssize_t)len)
    {
        /*@ assert defect: sent != len; */
        TEST_FAIL("Sending data by socket failed");
    }

    MSLEEP(100);
    /* Receive data via tapi_tcp_recv_msg. */
    CHECK_RC(tapi_tcp_recv_msg(conn, 100, TAPI_TCP_AUTO, recv_buf,
                               &recv_bytes, NULL, NULL, &flags));
    if (recv_bytes != len)
    {
        /*@ assert defect: recv_bytes != len; */
        TEST_FAIL("Number of sent bytes differs from "
                  "number of received by tapi_tcp_recv_msg");
    }
    if (memcmp(send_buf, recv_buf, len) != 0)
    {
        /*@ assert defect:
              !te_fc_same_bytes(send_buf, len, 1, recv_buf); */
        TEST_FAIL("Data, received by tapi_tcp_recv_msg, corrupted");
    }
    /*@ assert objective_recv_msg: sent == len &&
          recv_bytes == len &&
          te_fc_same_bytes(send_buf, len, 1, recv_buf); */
    //@ ghost te_fc_msg_checked++;
}

int
main(int argc, char *argv[])
{
    rcf_rpc_server            *iut_pco = NULL;
    rcf_rpc_server            *tst_pco = NULL;

    const struct sockaddr     *iut_addr = NULL;
    const struct sockaddr     *tst_addr = NULL;

    const struct sockaddr     *iut_mac = NULL;
    const struct sockaddr     *tst_mac = NULL;

    const struct if_nameindex *iut_if = NULL;
    const struct if_nameindex *tst_if = NULL;

    int                        payload_len;

    int                        iut_tcp_sock = -1;
    tapi_tcp_handler_t         tcp_conn = 0;

    uint8_t                   *send_buf = NULL;
    uint8_t                   *recv_buf = NULL;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    //@ ghost te_fc_msg_checked = 0;
    TEST_GET_PCO(iut_pco);
    TEST_GET_PCO(tst_pco);
    TEST_GET_ADDR(iut_pco, iut_addr);
    TEST_GET_ADDR(tst_pco, tst_addr);
    TEST_GET_LINK_ADDR(iut_mac);
    TEST_GET_LINK_ADDR(tst_mac);
    TEST_GET_IF(iut_if);
    TEST_GET_IF(tst_if);
    TEST_GET_INT_PARAM(payload_len);

    /* Check payload_len parameter. */
    if (payload_len < 1)
    {
        /*@ assert defect: payload_len < 1; */
        TEST_FAIL("Invalid payload_len parameter %d", payload_len);
    }

    open_tcp_connection(iut_pco, tst_pco->ta, iut_addr, tst_addr, iut_mac,
                        tst_mac, iut_if, tst_if, &iut_tcp_sock, &tcp_conn);

    /* Prepare send and receive buffers. */
    send_buf = te_make_buf_by_len(payload_len);
    recv_buf = tapi_malloc(payload_len);

    /* Send data via socket, receive it via tapi_tcp_recv_msg. */
    check_recv_msg(iut_pco, iut_tcp_sock, tcp_conn, send_buf, recv_buf,
                   payload_len);

    /* Otherwise the same data is there before it is received again */
    memset(recv_buf, 0, payload_len);

    /*
     * Send data via tapi_tcp_send_msg. A segment without ACK flag would be
     * dropped, since the connection is established.
     */
    CHECK_RC(tapi_tcp_send_msg(tcp_conn, send_buf, payload_len,
                               TAPI_TCP_AUTO, 0, TAPI_TCP_AUTO, 0, NULL, 0));
    /* Give data some time to be received. */
    MSLEEP(100);
    /* Receive data via socket. */
    check_socket_data(iut_pco, iut_tcp_sock, send_buf, recv_buf,
                      payload_len, true);

    /*@ assert objective: te_fc_msg_checked == 1 && te_fc_checked == 1; */
    TEST_SUCCESS;
cleanup:
    if (tcp_conn != 0)
    {
        CLEANUP_CHECK_RC(tapi_tcp_send_rst(tcp_conn));
        CLEANUP_CHECK_RC(tapi_tcp_destroy_connection(tcp_conn));
    }
    CLEANUP_RPC_CLOSE(iut_pco, iut_tcp_sock);

    free(send_buf);
    free(recv_buf);

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

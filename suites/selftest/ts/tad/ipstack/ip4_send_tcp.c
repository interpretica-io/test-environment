/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check TCP/IP4/ETH CSAP data-sending behaviour
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page ipstack-ip4_send_tcp Send TCP packets via CSAP
 *        and accept it via STREAM socket.
 *
 * @objective Check that tcp.ip4.eth CSAP can send TCP packets with
 *            user-specified payload length and checksum.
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
 * -# Send TCP packet with random generated payload data from @p pco_tst
 * -# Receive TCP packet on @p pco_iut
 * -# Close connection by sending RST from @ pco_tst.
 *
 */
#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME "ipstack/ip4_send_tcp"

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
#include "tapi_mem.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_test.h"
#include "tapi_rpc_params.h"
#include "tapi_ip4.h"
#include "tapi_tcp.h"
#include "tapi_sockaddr.h"
#include "tapi_route_gw.h"
#include "ipstack_tcp.h"

#define TCP_FLAG_ACK 0x10

/*
 * Send a segment with the data, tell whether its checksum is correct
 * according to the test parameter.
 */
/*@ requires conn != 0;
    requires 0 < len && \valid_read(data + (0 .. len - 1));
    requires te_fc_str(check_sum);
    assigns te_fc_jump; */
static bool
send_segment(tapi_tcp_handler_t conn, const uint8_t *data, size_t len,
             const char *check_sum)
{
    asn_value *template = NULL;
    asn_value *pdu = NULL;
    asn_value *pdu_ip = NULL;
    bool       correct = (strcmp(check_sum, "correct") == 0);

    CHECK_RC(tapi_tad_tmpl_ptrn_add_layer(&template, false,
                                          ndn_tcp_header, "#tcp", &pdu));
    CHECK_RC(asn_write_int32(pdu, TCP_FLAG_ACK, "flags.#plain"));
    CHECK_RC(asn_write_int32(pdu, tapi_tcp_next_ackn(conn), "ackn.#plain"));
    CHECK_RC(asn_write_int32(pdu, tapi_tcp_next_seqn(conn), "seqn.#plain"));
    CHECK_RC(tapi_tad_tmpl_ptrn_set_payload_plain(&template, false,
                                                  data, len));
    if (!correct)
    {
        CHECK_RC(tapi_ip4_add_pdu(&template, &pdu_ip, false, 0, 0,
                                  -1, -1, -1));
        CHECK_RC(asn_write_int32(pdu_ip, rand_range(1, 255),
                                 "pld-checksum.#diff"));
    }

    CHECK_RC(tapi_tcp_send_template(conn, template, RCF_MODE_BLOCKING));
    CHECK_RC(tapi_tcp_update_sent_seq(conn, len));

    asn_free_value(template);
    return correct;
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

    const char                *check_sum = NULL;

    int                        iut_tcp_sock = -1;
    tapi_tcp_handler_t         tcp_conn = 0;

    uint8_t                   *send_buf = NULL;
    uint8_t                   *recv_buf = NULL;

    bool                       checksum_correct;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    TEST_GET_PCO(iut_pco);
    TEST_GET_PCO(tst_pco);
    TEST_GET_ADDR(iut_pco, iut_addr);
    TEST_GET_ADDR(tst_pco, tst_addr);
    TEST_GET_LINK_ADDR(iut_mac);
    TEST_GET_LINK_ADDR(tst_mac);
    TEST_GET_IF(iut_if);
    TEST_GET_IF(tst_if);
    TEST_GET_INT_PARAM(payload_len);
    TEST_GET_STRING_PARAM(check_sum);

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

    /* Send data. */
    checksum_correct = send_segment(tcp_conn, send_buf, payload_len,
                                    check_sum);

    /* Give data some time to be received. */
    MSLEEP(100);

    /* Receive data. */
    check_socket_data(iut_pco, iut_tcp_sock, send_buf, recv_buf,
                      payload_len, checksum_correct);

    /*@ assert objective: te_fc_checked == 1; */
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

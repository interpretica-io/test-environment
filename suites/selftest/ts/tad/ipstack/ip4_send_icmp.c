/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check ICMP4/IP4/ETH CSAP data-sending behaviour
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page ipstack-ip4_send_icmp Send ICMP datagram via icmp4.ip4.eth CSAP and receive it via RAW socket
 *
 * @objective Check that ip4.eth CSAP can send ICMP
 *            datagrams with user-specified type, code and
 *            checksum fields.
 *
 * @param host_csap     TA with CSAP
 * @param pco           TA with RAW socket
 * @param csap_addr     CSAP local IPv4 address
 * @param sock_addr     CSAP remote IPv4 address
 * @param csap_hwaddr   CSAP local MAC address
 * @param sock_hwaddr   CSAP remote MAC address
 * @param type          ICMP message's type
 * @param code          ICMP message's code
 * @param chksum        ICMP message's checksum
 *                      (correct or corrupted by user)
 *
 * @par Scenario:
 *
 * -# Create icmp4.ip4.eth CSAP on @p pco_csap.
 * -# Create IPv4 raw socket on @p pco_sock.
 * -# Send IPv4 datagram with ICMP message having
 *    user-specified type, code and checksum.
 * -# Receive datagram via socket.
 * -# In case @p chksum is specified as 'correct', check that
 *    ICMP message has correctly formed type, code and checksum fields
 * -# In other cases check that ICMP message has incorrect
 *    checksum field.
 * -# Destroy CSAP and close socket
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "ipstack/ip4_send_icmp"

#define TEST_START_VARS         TEST_START_ENV_VARS
#define TEST_START_SPECIFIC     TEST_START_ENV
#define TEST_END_SPECIFIC       TEST_END_ENV

#include "te_config.h"

#if HAVE_STRING_H
#include <string.h>
#endif

#if HAVE_NETINET_IP_H
#include <netinet/ip.h>
#endif

#if HAVE_NETINET_IP_ICMP_H
#include <netinet/ip_icmp.h>
#endif

#include "tad_common.h"
#include "rcf_rpc.h"
#include "asn_usr.h"
#include "ndn_eth.h"
#include "ndn_ipstack.h"
#include "tapi_ndn.h"
#include "tapi_tad.h"
#include "tapi_eth.h"
#include "tapi_ip4.h"
#include "tapi_icmp4.h"
#include "tapi_env.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_test.h"
#include "tapi_rpc_params.h"
#include "tapi_sockaddr.h"
#include "ipstack_ts.h"

static const uint16_t ip_eth = ETHERTYPE_IP;

/*@ requires \valid_read(csap_addr) && \valid_read(sock_addr);
    requires \valid_read(csap_hwaddr) && \valid_read(sock_hwaddr);
    requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid(csap);
    assigns *csap, te_fc_jump;
    ensures *csap != CSAP_INVALID_HANDLE; */
static void
create_icmp_csap(const char *ta, const char *if_name,
                 const struct sockaddr *csap_addr,
                 const struct sockaddr *sock_addr,
                 const struct sockaddr *csap_hwaddr,
                 const struct sockaddr *sock_hwaddr,
                 csap_handle_t *csap)
{
    asn_value *csap_spec = NULL;

    CHECK_RC(tapi_tad_csap_add_layer(&csap_spec, ndn_icmp4_csap,
                                     "#icmp4", NULL));
    CHECK_RC(tapi_ip4_add_csap_layer(&csap_spec,
                                     SIN(csap_addr)->sin_addr.s_addr,
                                     SIN(sock_addr)->sin_addr.s_addr,
                                     IPPROTO_ICMP, -1, -1));
    CHECK_RC(tapi_eth_add_csap_layer(&csap_spec, if_name, TAD_ETH_RECV_NO,
                                     (const uint8_t *)sock_hwaddr->sa_data,
                                     (const uint8_t *)csap_hwaddr->sa_data,
                                     &ip_eth, TE_BOOL3_ANY, TE_BOOL3_ANY));
    CHECK_RC(tapi_tad_csap_create(ta, 0, "icmp4.ip4.eth", csap_spec, csap));

    asn_free_value(csap_spec);
}

/* Make a template of a message */
/*@ requires \valid_read(csap_addr) && \valid_read(sock_addr);
    requires \valid_read(csap_hwaddr) && \valid_read(sock_hwaddr);
    assigns te_fc_jump;
    ensures \result != \null; */
static asn_value *
make_icmp_template(int type, int code,
                   const struct sockaddr *csap_addr,
                   const struct sockaddr *sock_addr,
                   const struct sockaddr *csap_hwaddr,
                   const struct sockaddr *sock_hwaddr)
{
    asn_value *template = NULL;

    CHECK_RC(tapi_icmp4_add_pdu(&template, NULL, false, type, code));
    CHECK_RC(tapi_ip4_add_pdu(&template, NULL, false,
                              SIN(csap_addr)->sin_addr.s_addr,
                              SIN(sock_addr)->sin_addr.s_addr,
                              IPPROTO_ICMP, -1, -1));
    CHECK_RC(tapi_eth_add_pdu(&template, NULL, false,
                              (const uint8_t *)sock_hwaddr->sa_data,
                              (const uint8_t *)csap_hwaddr->sa_data,
                              &ip_eth, TE_BOOL3_ANY, TE_BOOL3_ANY));

    return template;
}

/* Fill fields which messages of the type have */
/*@ requires template != \null;
    requires te_fc_rpcs_live(pco);
    assigns te_fc_jump, pco->_errno, pco->err_jump, pco->iut_err_jump; */
static void
set_icmp_fields(asn_value *template, rcf_rpc_server *pco, int type)
{
    if (type == 0 || type == 8 || type == 13 || type == 14
            || type == 15 || type == 16
            || type == 17 || type == 18)
    {
        /*
         * More fields should be filled in the case
         * of echo request/reply (type == 8/0),
         * timestamp request/reply (type == 13/14),
         * information request/replu (type == 15/16)
         * or address mask request/reply (type == 17/18)
         */

        /* identifier field */
        CHECK_RC(asn_write_int32(template, rpc_getpid(pco),
                                "pdus.0.#icmp4.id.#plain"));
        /* sequence number field */
        CHECK_RC(asn_write_int32(template, 0,
                                "pdus.0.#icmp4.seq.#plain"));

        /*
         * timestamps fields should be filled in the case
         * of timestamps request/reply
         */
        if (type == 13 || type == 14)
        {
            CHECK_RC(asn_write_int32(template, 0,
                                    "pdus.0.#icmp4.orig-ts.#plain"));
            CHECK_RC(asn_write_int32(template, 0,
                                    "pdus.0.#icmp4.rx-ts.#plain"));
            CHECK_RC(asn_write_int32(template, 0,
                                    "pdus.0.#icmp4.tx-ts.#plain"));
        }
    }

    if (type == 12)
    {
        /*
         * Protocol inreachible error.
         * ptr field should be filled
         */
        CHECK_RC(asn_write_int32(template, IPPROTO_ICMP,
                                 "pdus.0.#icmp4.ptr.#plain"));

    }

    if (type == 5)
    {
        /*
         * Redirection messages.
         * gw field should be filled
         */
        CHECK_RC(asn_write_int32(template, 0,
                                 "pdus.0.#icmp4.redirect-gw.#plain"));

    }
}

/* How many times the message was as expected, for proofs only */
//@ ghost int te_fc_checked;

/* Check the received message */
/*@ requires 0 < buf_len <= SSIZE_MAX;
    requires \valid_read(packet + (0 .. buf_len - 1));
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_message(const uint8_t *packet, size_t buf_len, ssize_t received,
              int type, int code, bool sum_ok)
{
    struct iphdr   ip_hdr;
    struct icmphdr icmp_hdr;
    size_t         ip_hdr_len;
    uint16_t       sum;

    if (received < (ssize_t)(sizeof(ip_hdr) + sizeof(icmp_hdr)))
    {
        /*@ assert defect: received <
              sizeof(struct iphdr) + sizeof(struct icmphdr); */
        TEST_FAIL("Number of received bytes is less than "
                  "minimal expected %zu", sizeof(ip_hdr) + sizeof(icmp_hdr));
    }
    if ((size_t)received > buf_len)
    {
        /*@ assert defect: received > buf_len; */
        TEST_FAIL("More bytes are received than there is space for");
    }
    memcpy(&ip_hdr, packet, sizeof(ip_hdr));

    /* Check header length */
    ip_hdr_len = (size_t)ip_hdr.ihl * 4;
    if (ip_hdr_len < sizeof(ip_hdr) ||
        ip_hdr_len + sizeof(icmp_hdr) > (size_t)received)
    {
        /*@ assert defect: ip_hdr_len < sizeof(struct iphdr) ||
              ip_hdr_len + sizeof(struct icmphdr) > received; */
        TEST_FAIL("Header length field is wrong");
    }
    if (ip_hdr_len > sizeof(ip_hdr))
        WARN("IP header has %zu bytes of additional options",
             ip_hdr_len - sizeof(ip_hdr));

    memcpy(&icmp_hdr, packet + ip_hdr_len, sizeof(icmp_hdr));
    sum = calculate_checksum(packet + ip_hdr_len, sizeof(icmp_hdr));

    if (icmp_hdr.type != type)
    {
        /*@ assert defect: icmp_hdr.type != type; */
        TEST_FAIL("ICMP message was received with corrupted type field");
    }
    if (icmp_hdr.code != code)
    {
        /*@ assert defect: icmp_hdr.code != code; */
        TEST_FAIL("ICMP message was received with corrupted code field");
    }
    if (sum_ok && sum != UINT16_MAX)
    {
        /*@ assert defect: sum_ok && sum != UINT16_MAX; */
        TEST_FAIL("ICMP message was unexpectedly received with "
                  "corrupted checksum field");
    }
    if (!sum_ok && sum == UINT16_MAX)
    {
        /*@ assert defect: !sum_ok && sum == UINT16_MAX; */
        TEST_FAIL("ICMP message was unexpectedly received with "
                  "correct checksum field");
    }

    /*@ assert objective_message: icmp_hdr.type == type &&
          icmp_hdr.code == code && (sum_ok <==> sum == UINT16_MAX); */
    //@ ghost te_fc_checked++;
}

int
main(int argc, char *argv[])
{
    tapi_env_host              *host_csap = NULL;
    rcf_rpc_server             *pco = NULL;
    rcf_rpc_server             *pco_a = NULL;
    const struct sockaddr      *csap_addr;
    const struct sockaddr      *sock_addr;
    const struct sockaddr      *csap_hwaddr;
    const struct sockaddr      *sock_hwaddr;
    const struct if_nameindex  *csap_if;
    int                         type;
    int                         code;
    const char                 *chksum;

    csap_handle_t               send_csap = CSAP_INVALID_HANDLE;
    asn_value                  *template = NULL;

    int                         recv_socket = -1;

    uint8_t                    *recv_buf = NULL;
    size_t                      recv_buf_len = 0;
    ssize_t                     r;


    bool sum_ok;

    TEST_START;
    //@ ghost te_fc_checked = 0;

    TEST_GET_HOST(host_csap);
    TEST_GET_PCO(pco);
    TEST_GET_PCO(pco_a);
    TEST_GET_ADDR(pco_a, csap_addr);
    TEST_GET_ADDR(pco, sock_addr);
    TEST_GET_LINK_ADDR(csap_hwaddr);
    TEST_GET_LINK_ADDR(sock_hwaddr);
    TEST_GET_IF(csap_if);
    TEST_GET_INT_PARAM(type);
    TEST_GET_INT_PARAM(code);
    TEST_GET_STRING_PARAM(chksum);

    /* Create buffer to receive ICMP message */
    recv_buf_len = sizeof(struct icmphdr) +
                   sizeof(struct iphdr) +
                   MAX_IPOPTLEN;
    recv_buf = te_make_buf_by_len(recv_buf_len);

    /* Create RAW socket */
    recv_socket = rpc_socket(pco, RPC_PF_INET,
                             RPC_SOCK_RAW, RPC_IPPROTO_ICMP);

    /* Create CSAP */
    create_icmp_csap(host_csap->ta, csap_if->if_name, csap_addr, sock_addr,
                     csap_hwaddr, sock_hwaddr, &send_csap);

    /* Prepare data-sending template */
    template = make_icmp_template(type, code, csap_addr, sock_addr,
                                  csap_hwaddr, sock_hwaddr);
    set_icmp_fields(template, pco, type);
    sum_ok = set_checksum(template, chksum);

    /* Start sending data via CSAP */
    CHECK_RC(tapi_tad_trsend_start(host_csap->ta, 0, send_csap,
                                   template, RCF_MODE_NONBLOCKING));

    MSLEEP(100);

    /* Start receiving data via socket */
    RPC_AWAIT_IUT_ERROR(pco);
    r = rpc_recv(pco, recv_socket, recv_buf, recv_buf_len,
                 RPC_MSG_DONTWAIT);

    check_message(recv_buf, recv_buf_len, r, type, code, sum_ok);

    /*@ assert objective: te_fc_checked == 1; */
    TEST_SUCCESS;

cleanup:

    CLEANUP_RPC_CLOSE(pco, recv_socket);

    asn_free_value(template);

    if (host_csap != NULL)
        CLEANUP_CHECK_RC(rcf_ta_csap_destroy(host_csap->ta,
                                             0,
                                             send_csap));

    free(recv_buf);

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

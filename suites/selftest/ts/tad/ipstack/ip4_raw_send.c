/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check IP4/ETH CSAP data-sending behaviour
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page ipstack-ip4_raw_send Send IP datagram via ip4.eth CSAP and receive it via RAW socket
 *
 * @objective Check that ip4.eth CSAP can send correctly formed
 *            IP datagrams.
 *
 * @param host_csap     TA with CSAP
 * @param csap_if       Interface on @p host_csap connected to the host
 *                      with @p pco
 * @param pco           TA with RAW socket
 * @param csap_addr     CSAP local IPv4 address
 * @param sock_addr     CSAP remote IPv4 address
 * @param csap_hwaddr   CSAP local MAC address
 * @param sock_hwaddr   CSAP remote MAC address
 * @param pld_len       Datagram's payload length
 * @param proto         IP header's protocol field
 * @param hcsum         IP header checksum (correct, =<value>, +<diff>)
 *
 * @par Scenario:
 *
 * -# Create ip4.eth CSAP on @p host_csap TA and @p csap_if interface.
 *    Specify @p proto as IPv4 protocol to be used, @p csap_addr as
 *    local IPv4 address, @p sock_addr as remote IPv4 address,
 *    @p csap_hwaddr as local Ethernet address,
 *    @p sock_hwaddr as remote Ethernet address.
 * -# Create IPv4 raw socket with @p proto protocol on @p pco_sock.
 * -# Prepare ip4.eth traffic template with payload of @p pld_len length:
 *      - if @p hcsum is @c correct, skip 'h-checksum' specification;
 *      - if @p hcsum is @c =<value>, specify 'h-checksum' as plain value;
 *      - if @p hcsum is @c +<diff>, specify 'h-checksum' as script
 *        "expr:<diff>".
 * -# Send prepared IPv4 datagrem via created CSAP.
 * -# Receive datagram via socket.
 * -# Check that correct IPv4 addresses and protocol are set in IPv4
 *    header.
 * -# Check that IPv4 header has correct checksum
 * -# Destroy CSAP and close socket
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "ipstack/ip4_raw_send"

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

#include "tad_common.h"
#include "rcf_rpc.h"
#include "asn_usr.h"
#include "ndn_eth.h"
#include "ndn_ipstack.h"
#include "tapi_ndn.h"
#include "tapi_tad.h"
#include "tapi_ip4.h"
#include "tapi_env.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_test.h"
#include "tapi_rpc_params.h"
#include "tapi_sockaddr.h"
#include "ipstack_ts.h"

/* Make a template of a packet */
/*@ requires len == 0 || \valid_read((char *)payload + (0 .. len - 1));
    assigns te_fc_jump;
    ensures \result != \null; */
static asn_value *
make_ip4_template(const void *payload, size_t len)
{
    asn_value *template = NULL;

    CHECK_RC(tapi_tad_tmpl_ptrn_add_layer(&template, false,
                                          ndn_ip4_header,
                                          "#ip4", NULL));
    CHECK_RC(tapi_tad_tmpl_ptrn_add_layer(&template, false,
                                          ndn_eth_header,
                                          "#eth", NULL));
    CHECK_RC(tapi_tad_tmpl_ptrn_set_payload_plain(&template, false,
                                                  payload, len));

    return template;
}

/*
 * Set the checksum of the header according to the test parameter, tell
 * whether the packet has to be received.
 */
/*@ requires template != \null;
    requires te_fc_str(hcsum);
    assigns te_fc_jump; */
static te_bool3
set_header_checksum(asn_value *template, const char *hcsum)
{
    const char *value_str;
    uintmax_t   value = 0;
    char        buf[32];

    if (strcmp(hcsum, "correct") == 0)
        return TE_BOOL3_TRUE;

    value_str = te_str_strip_prefix(hcsum, "=");
    if (value_str != NULL)
    {
        CHECK_RC(te_strtoumax(value_str, 0, &value));
        CHECK_RC(asn_write_int32(template, value,
                                 "pdus.0.#ip4.h-checksum.#plain"));
        return TE_BOOL3_ANY;
    }

    value_str = te_str_strip_prefix(hcsum, "+");
    if (value_str == NULL)
    {
        /*@ assert defect: value_str == \null; */
        TEST_FAIL("Invalid 'hcsum' parameter value '%s'", hcsum);
    }

    CHECK_RC(te_strtoumax(value_str, 0, &value));
    TE_SPRINTF(buf, "expr:%ju", value);
    CHECK_RC(asn_write_string(template, buf,
                              "pdus.0.#ip4.h-checksum.#script"));
    return TE_BOOL3_FALSE;
}

/* How many times the packet was as expected, for proofs only */
//@ ghost int te_fc_checked;

/* Check the received packet */
/*@ requires received >= 0 && \valid_read(packet + (0 .. received - 1));
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_packet(const uint8_t *packet, ssize_t received, size_t payload_len,
             int proto, in_addr_t src_addr, in_addr_t dst_addr)
{
    struct iphdr hdr;
    size_t       hdr_len;
    size_t       tot_len;
    uint16_t     sum;

    if (received < (ssize_t)sizeof(hdr))
    {
        /*@ assert defect: received < sizeof(struct iphdr); */
        TEST_FAIL("Received packet is too short");
    }
    memcpy(&hdr, packet, sizeof(hdr));

    /* Check header length */
    hdr_len = (size_t)hdr.ihl * 4;
    if (hdr_len < sizeof(hdr) || hdr_len > (size_t)received)
    {
        /*@ assert defect: hdr_len < sizeof(struct iphdr) ||
                           hdr_len > received; */
        TEST_FAIL("Header length field is wrong");
    }
    if (hdr_len > sizeof(hdr))
        WARN("IP header has %zu bytes of additional options",
             hdr_len - sizeof(hdr));

    /* Check total length */
    tot_len = ntohs(hdr.tot_len);
    if (tot_len != payload_len + hdr_len)
    {
        /*@ assert defect: tot_len != (size_t)(payload_len + hdr_len); */
        TEST_FAIL("Total length field differs from expected");
    }
    if ((size_t)received != tot_len)
    {
        /*@ assert defect: received != tot_len; */
        TEST_FAIL("Number of received bytes differs from expected");
    }

    /* Check protocol */
    if (hdr.protocol != proto)
    {
        /*@ assert defect: hdr.protocol != proto; */
        TEST_FAIL("Protocol field was corrupted");
    }

    /* IP checksum test */
    sum = calculate_checksum(packet, hdr_len);
    if (sum != UINT16_MAX)
    {
        /*@ assert defect: sum != UINT16_MAX; */
        TEST_FAIL("IP header's checksum was corrupted");
    }

    /* Check IP addresses */
    if (hdr.saddr != src_addr)
    {
        /*@ assert defect: hdr.saddr != src_addr; */
        TEST_FAIL("Source IP field was corrupted");
    }
    if (hdr.daddr != dst_addr)
    {
        /*@ assert defect: hdr.daddr != dst_addr; */
        TEST_FAIL("Destination IP field was corrupted");
    }

    /*@ assert objective_packet: received == tot_len &&
          tot_len == (size_t)(payload_len + hdr_len) &&
          hdr.protocol == proto && sum == UINT16_MAX &&
          hdr.saddr == src_addr && hdr.daddr == dst_addr; */
    //@ ghost te_fc_checked++;
}

/* How many times it was as expected whether there is a packet */
//@ ghost int te_fc_received;

/* Check that a packet is received or not, and what is in it */
/*@ requires te_fc_rpcs_live(pco);
    requires recv_socket >= 0;
    requires 0 < buf_len <= SSIZE_MAX;
    requires \valid(buf + (0 .. buf_len - 1));
    requires te_fc_checked < INT_MAX && te_fc_received < INT_MAX;
    assigns te_fc_checked, te_fc_received, te_fc_jump, buf[0 .. buf_len - 1],
            pco->_errno, pco->err_jump, pco->iut_err_jump;
    ensures counted: te_fc_received == \old(te_fc_received) + 1; */
static void
check_reception(rcf_rpc_server *pco, int recv_socket, uint8_t *buf,
                size_t buf_len, te_bool3 receive, size_t payload_len,
                int proto, in_addr_t src_addr, in_addr_t dst_addr)
{
    ssize_t received;

    RPC_AWAIT_IUT_ERROR(pco);
    received = rpc_recv(pco, recv_socket, buf, buf_len, RPC_MSG_DONTWAIT);
    if (received == -1)
    {
        if (RPC_ERRNO(pco) != RPC_EAGAIN)
        {
            /*@ assert defect: pco->_errno != RPC_EAGAIN; */
            TEST_FAIL("recv() failed with unexpected errno %r",
                      RPC_ERRNO(pco));
        }
        if (receive == TE_BOOL3_TRUE)
        {
            /*@ assert defect: receive == TE_BOOL3_TRUE; */
            TEST_FAIL("IPv4 packet is expected to be received, "
                      "but it is not");
        }
    }
    else
    {
        if (receive == TE_BOOL3_FALSE)
        {
            /*@ assert defect: receive == TE_BOOL3_FALSE; */
            TEST_FAIL("IPv4 packet is expected to be not received, "
                      "but it is");
        }
        if ((size_t)received > buf_len)
        {
            /*@ assert defect: received > buf_len; */
            TEST_FAIL("More bytes are received than there is space for");
        }
        check_packet(buf, received, payload_len, proto, src_addr, dst_addr);
    }

    /*@ assert objective_reception: received == -1 ?
          receive != TE_BOOL3_TRUE && pco->_errno == RPC_EAGAIN :
          receive != TE_BOOL3_FALSE &&
          te_fc_checked == \at(te_fc_checked, Pre) + 1; */
    //@ ghost te_fc_received++;
}

int
main(int argc, char *argv[])
{
    unsigned int                pld_len;
    const char                 *hcsum;


    tapi_env_host               *host_csap = NULL;
    rcf_rpc_server              *pco = NULL;
    rcf_rpc_server              *pco_a = NULL;
    const struct sockaddr       *csap_addr;
    const struct sockaddr       *sock_addr;
    const struct sockaddr       *csap_hwaddr;
    const struct sockaddr       *sock_hwaddr;
    const struct if_nameindex   *csap_if;

    rpc_socket_proto            proto;

    csap_handle_t               ip4_send_csap = CSAP_INVALID_HANDLE;
    int                         recv_socket = -1;

    asn_value                   *template = NULL;

    uint8_t                    *send_buf = NULL;
    uint8_t                    *recv_buf = NULL;
    size_t                      send_buf_len;
    size_t                      recv_buf_len;

    te_bool3                    receive;


    TEST_START;
    //@ ghost te_fc_checked = 0;
    //@ ghost te_fc_received = 0;

    TEST_GET_HOST(host_csap);
    TEST_GET_PCO(pco);
    TEST_GET_PCO(pco_a);
    TEST_GET_ADDR(pco_a, csap_addr);
    TEST_GET_ADDR(pco, sock_addr);
    TEST_GET_LINK_ADDR(csap_hwaddr);
    TEST_GET_LINK_ADDR(sock_hwaddr);
    TEST_GET_IF(csap_if);
    TEST_GET_UINT_PARAM(pld_len);
    TEST_GET_PROTOCOL(proto);
    TEST_GET_STRING_PARAM(hcsum);

    /* Create send-recv buffers */
    send_buf_len = pld_len;
    recv_buf_len = pld_len + sizeof(struct iphdr) + MAX_IPOPTLEN;
    send_buf = te_make_buf_by_len(send_buf_len);
    recv_buf = te_make_buf_by_len(recv_buf_len);

    /* Create RAW socket */
    recv_socket = rpc_socket(pco, RPC_PF_INET,
                             RPC_SOCK_RAW, proto);

    CHECK_RC(tapi_ip4_eth_csap_create(host_csap->ta, 0, csap_if->if_name,
                                  TAD_ETH_RECV_NO,
                                  (const uint8_t *)csap_hwaddr->sa_data,
                                  (const uint8_t *)sock_hwaddr->sa_data,
                                  SIN(csap_addr)->sin_addr.s_addr,
                                  SIN(sock_addr)->sin_addr.s_addr,
                                  proto_rpc2h(proto),
                                  &ip4_send_csap));

    /* Prepare data-sending template */
    template = make_ip4_template(send_buf, send_buf_len);
    receive = set_header_checksum(template, hcsum);

    /* Start sending data */
    CHECK_RC(tapi_tad_trsend_start(host_csap->ta, 0, ip4_send_csap,
                               template, RCF_MODE_BLOCKING));

    MSLEEP(100);

    /* Start receiving data */
    check_reception(pco, recv_socket, recv_buf, recv_buf_len, receive,
                    send_buf_len, proto_rpc2h(proto),
                    SIN(csap_addr)->sin_addr.s_addr,
                    SIN(sock_addr)->sin_addr.s_addr);

    /*@ assert objective: te_fc_received == 1; */
    TEST_SUCCESS;

cleanup:

    CLEANUP_RPC_CLOSE(pco, recv_socket);

    asn_free_value(template);

    if (host_csap != NULL)
        CLEANUP_CHECK_RC(rcf_ta_csap_destroy(host_csap->ta,
                                             0, ip4_send_csap));

    free(send_buf);
    free(recv_buf);

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

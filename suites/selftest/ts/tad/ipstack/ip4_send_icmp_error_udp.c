/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Check UDP/IP4/ICMP4/IP4/ETH CSAP behaviour
 * when sendind ICMP messages with udp error replies
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page ipstack-ip4_send_icmp_error_udp Send ICMP datagram with udp error replu message via udp.ip4.icmp4.ip4.eth CSAP and check UDP socket error
 *
 * @objective Check that udp.ip4.icmp4.ip4.eth CSAP can be used to
 *            send ICMP datagrams with user-specified UDP error reply
 *            messages.
 *
 * @param host_csap     TA with CSAP
 * @param pco           TA with UDP socket
 * @param csap_addr     CSAP local IPv4 address
 * @param sock_addr     CSAP remote IPv4 address
 * @param csap_hwaddr   CSAP local MAC address
 * @param sock_hwaddr   CSAP remote MAC address
 * @param type          ICMP message's type
 * @param code          ICMP message's code
 * @param exp_errno     Expected error of the socket, or @c EOK if
 *                      the message should not be reported to it
 *
 * @par Scenario:
 *
 * -# Create udp.ip4.icmp4.ip4.eth CSAP on @p pco_csap.
 * -# Create datagram socket on @p pco_sock.
 * -# Send ICMP message having user-specified
 *    udp error reply message.
 * -# Check that UDP socket has socket error appropriate to
 *    the sent error message.
 * -# Check that socket error was reset by getsockopt() call.
 * -# If an error is expected, call recvmsg() with flag MSG_ERRQUEUE
 *    to receive ICMP error message via socket.
 * -# Check received message to have the same IP/port, type and code
 *    fields as sent message has.
 * -# Call recvmsg() to make sure that socket has
 *    no messages else.
 * -# Destroy CSAP and close socket
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "ipstack/ip4_send_icmp_error_udp"

#define TEST_START_VARS         TEST_START_ENV_VARS
#define TEST_START_SPECIFIC     TEST_START_ENV
#define TEST_END_SPECIFIC       TEST_END_ENV

#define TST_CMSG_LEN   300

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

#include <linux/types.h>
#include <linux/errqueue.h>

#include "tad_common.h"
#include "rcf_rpc.h"
#include "asn_usr.h"
#include "ndn_eth.h"
#include "ndn_ipstack.h"
#include "tapi_ndn.h"
#include "tapi_tad.h"
#include "tapi_eth.h"
#include "tapi_ip4.h"
#include "tapi_udp.h"
#include "tapi_icmp4.h"
#include "tapi_env.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_test.h"
#include "tapi_rpc_params.h"
#include "tapi_sockaddr.h"

/** Address in a received message */
static struct sockaddr_storage msg_name;
/** Data of a received message */
static uint8_t rx_buf[100];
/** Ancillary data of a received message */
static uint8_t cmsg_buf[TST_CMSG_LEN];
/** Where to put data of a message */
static struct rpc_iovec rx_vector;
/** Received message */
static rpc_msghdr rx_msghdr;

/* How many checks are passed */
//@ ghost int te_fc_checked;

/**
 * Receive a message from the error queue of a socket.
 *
 * @param pco       RPC server, its expectation of errors is kept.
 * @param s         Socket.
 *
 * @return What recvmsg() returned.
 */
/*@ requires not_released: te_fc_rpcs_live(pco) && s >= 0;
    requires te_fc_jump == 0;
    assigns te_fc_jump, rx_msghdr, rx_vector, pco->_errno, pco->err_jump,
            pco->iut_err_jump;
    ensures te_fc_rpcs_strict(pco) && te_fc_jump == 0;
    ensures rx_msghdr.msg_namelen <= sizeof(struct sockaddr_storage); */
static ssize_t
recv_error(rcf_rpc_server *pco, int s)
{
    rx_vector.iov_base = rx_buf;
    rx_vector.iov_len = rx_vector.iov_rlen = sizeof(rx_buf);

    rx_msghdr = (rpc_msghdr){
        .msg_iov = &rx_vector,
        .msg_iovlen = 1,
        .msg_riovlen = 1,
        .msg_control = cmsg_buf,
        .msg_controllen = TST_CMSG_LEN,
        .real_msg_controllen = TST_CMSG_LEN,
        .msg_cmsghdr_num = 1,
        .msg_name = &msg_name,
        .msg_namelen = sizeof(msg_name),
        .msg_rnamelen = sizeof(msg_name),
        /* MSG_ERRQUEUE is expected there, the test checks it */
        .msg_flags_mode = RPC_MSG_FLAGS_NO_CHECK,
    };

    return rpc_recvmsg(pco, s, &rx_msghdr, RPC_MSG_ERRQUEUE);
}

/**
 * Check SO_ERROR of a socket.
 *
 * @param pco       RPC server.
 * @param s         Socket.
 * @param exp_errno Expected error.
 */
/*@ requires not_released: te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires s >= 0 && 0 <= te_fc_checked < 1000;
    requires te_fc_jump == 0;
    assigns te_fc_jump, te_fc_checked, pco->_errno, pco->err_jump,
            pco->iut_err_jump;
    ensures te_fc_rpcs_strict(pco) && te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_so_error(rcf_rpc_server *pco, int s, rpc_errno exp_errno)
{
    int sock_error = 0;

    rpc_getsockopt(pco, s, RPC_SO_ERROR, &sock_error);
    if (sock_error != (int)exp_errno)
    {
        /*@ assert defect: sock_error != (int)exp_errno; */
        TEST_FAIL("SO_ERROR is set to %s instead of expected %s",
                  errno_rpc2str(sock_error), errno_rpc2str(exp_errno));
    }
    //@ ghost te_fc_checked++;
}

/**
 * Check that the error queue of a socket has the ICMP error sent.
 *
 * @param pco       RPC server.
 * @param s         Socket.
 * @param addr      Address the ICMP error is about.
 * @param type      Type of the ICMP message.
 * @param code      Code of the ICMP message.
 * @param exp_errno Expected error.
 */
/*@ requires not_released: te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires s >= 0 && 0 <= te_fc_checked < 1000;
    requires \valid_read(addr);
    requires te_fc_jump == 0;
    assigns te_fc_jump, te_fc_checked, pco->_errno, pco->err_jump,
            pco->iut_err_jump,
            te_fc_sockaddrcmp_rc, rx_msghdr, rx_vector;
    ensures te_fc_rpcs_strict(pco) && te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_icmp_error(rcf_rpc_server *pco, int s, const struct sockaddr *addr,
                 int type, int code, rpc_errno exp_errno)
{
    const struct sock_extended_err *error;
    const struct cmsghdr *cmsg;
    rpc_errno got_errno;

    (void)recv_error(pco, s);

    /* Check that protocol name is equal to the destination IP */
    if (te_sockaddrcmp(SA(&msg_name), rx_msghdr.msg_namelen,
                       addr, te_sockaddr_get_size(addr)) != 0)
    {
        /*@ assert defect: te_fc_sockaddrcmp_rc != 0; */
        TEST_FAIL("Returned message name is not the same as "
                  "destination addr reside in ICMP message payload");
    }

    /* Check that message's flag is set to MSG_ERRQUEUE */
    if ((rx_msghdr.msg_flags & RPC_MSG_ERRQUEUE) == 0)
    {
        /*@ assert defect: (rx_msghdr.msg_flags & RPC_MSG_ERRQUEUE) == 0; */
        TEST_FAIL("Unexpected msghdr.msg_flags value returned, "
                  "expected MSG_ERRQUEUE");
    }

    /* Get returned ancillary data */
    cmsg = CMSG_FIRSTHDR(&rx_msghdr);
    if (cmsg == NULL)
    {
        /*@ assert defect: cmsg == \null; */
        TEST_FAIL("Ancillary data on pco_iut socket is not received");
    }

    /* Check ancilliary data */
    if (cmsg->cmsg_level != SOL_IP || cmsg->cmsg_type != IP_RECVERR)
    {
        /*@ assert defect:
              cmsg->cmsg_level != SOL_IP || cmsg->cmsg_type != IP_RECVERR; */
        TEST_FAIL("Returned unexpected type of ancillary data");
    }
    error = (const struct sock_extended_err *)CMSG_DATA(cmsg);
    got_errno = errno_h2rpc(error->ee_errno);
    if (got_errno != exp_errno)
    {
        /*@ assert defect: got_errno != exp_errno; */
        TEST_FAIL("Returned unexpected error in ancillary data: %s",
                  errno_rpc2str(got_errno));
    }
    if (error->ee_origin != SO_EE_ORIGIN_ICMP || error->ee_type != type ||
        error->ee_code != code || error->ee_pad != 0)
    {
        /*@ assert defect: error->ee_origin != SO_EE_ORIGIN_ICMP ||
              error->ee_type != type || error->ee_code != code ||
              error->ee_pad != 0; */
        TEST_FAIL("Returned unexpected values of ancillary data");
    }
    //@ ghost te_fc_checked++;
}

/**
 * Check that the error queue of a socket is empty.
 *
 * @param pco       RPC server.
 * @param s         Socket.
 */
/*@ requires not_released: te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires s >= 0 && 0 <= te_fc_checked < 1000;
    requires te_fc_jump == 0;
    assigns te_fc_jump, te_fc_checked, pco->_errno, pco->err_jump,
            pco->iut_err_jump, rx_msghdr, rx_vector;
    ensures te_fc_rpcs_strict(pco) && te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_no_errors(rcf_rpc_server *pco, int s)
{
    ssize_t received;

    RPC_AWAIT_IUT_ERROR(pco);
    received = recv_error(pco, s);
    if (received != -1)
    {
        /*@ assert defect: received != -1; */
        TEST_FAIL("recvmsg() return %d, but it is expected to "
                  "return -1, because error queue is empty", (int)received);
    }
    if (RPC_ERRNO(pco) != RPC_EAGAIN)
    {
        /*@ assert defect: pco->_errno != RPC_EAGAIN; */
        TEST_VERDICT("recvmsg() returns -1, but errno is set to %s instead "
                     "of %s", errno_rpc2str(RPC_ERRNO(pco)),
                     errno_rpc2str(RPC_EAGAIN));
    }
    //@ ghost te_fc_checked++;
}

/**
 * Prepare an ICMP error about a UDP datagram.
 *
 * @param sock_addr     Address of the socket.
 * @param csap_addr     Address of the CSAP.
 * @param sock_mac      MAC address of the host with the socket.
 * @param csap_mac      MAC address of the host with the CSAP.
 * @param type          Type of the ICMP message.
 * @param code          Code of the ICMP message.
 *
 * @return Template.
 */
/*@ requires \valid_read(CONST_SIN(sock_addr));
    requires \valid_read(CONST_SIN(csap_addr));
    requires \valid_read(sock_mac + (0 .. 5));
    requires \valid_read(csap_mac + (0 .. 5));
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0 && \result != \null; */
static asn_value *
build_template(const struct sockaddr *sock_addr,
               const struct sockaddr *csap_addr,
               const uint8_t *sock_mac, const uint8_t *csap_mac,
               int type, int code)
{
    const uint16_t ip_eth = ETHERTYPE_IP;
    asn_value *template = NULL;

    /*
     * Prepare UDP error message's UDP header, src_port being
     * port to which UDP socket is bound
     */
    CHECK_RC(tapi_udp_add_pdu(&template, NULL,
                              false,
                              CONST_SIN(sock_addr)->sin_port,
                              CONST_SIN(csap_addr)->sin_port));
    /*
     * Prepare UDP error message's IP header, src_addr
     * being IP to which UDP socket is bound
     */
    CHECK_RC(tapi_ip4_add_pdu(&template, NULL,
                              false,
                              SIN(sock_addr)->sin_addr.s_addr,
                              SIN(csap_addr)->sin_addr.s_addr,
                              IPPROTO_UDP,
                              -1,
                              -1));
    /* Fill ICMP error message's type and code fields */
    CHECK_RC(tapi_icmp4_add_pdu(&template, NULL,
                                false, type, code));
    /* Prepare ICMP error message's IP header */
    CHECK_RC(tapi_ip4_add_pdu(&template, NULL,
                              false,
                              SIN(csap_addr)->sin_addr.s_addr,
                              SIN(sock_addr)->sin_addr.s_addr,
                              IPPROTO_ICMP,
                              -1,
                              -1));
    /* Prepare ICMP error message's ETH header */
    CHECK_RC(tapi_eth_add_pdu(&template, NULL,
                              false,
                              sock_mac,
                              csap_mac,
                              &ip_eth,
                              TE_BOOL3_ANY,
                              TE_BOOL3_ANY));

    return template;
}

/**
 * Create a CSAP which sends ICMP errors about UDP datagrams.
 *
 * @param ta            Test Agent.
 * @param if_name       Interface.
 * @param sock_addr     Address of the socket.
 * @param csap_addr     Address of the CSAP.
 * @param sock_mac      MAC address of the host with the socket.
 * @param csap_mac      MAC address of the host with the CSAP.
 *
 * @return CSAP.
 */
/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid_read(CONST_SIN(sock_addr));
    requires \valid_read(CONST_SIN(csap_addr));
    requires \valid_read(sock_mac + (0 .. 5));
    requires \valid_read(csap_mac + (0 .. 5));
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0 && \result != CSAP_INVALID_HANDLE; */
static csap_handle_t
create_csap(const char *ta, const char *if_name,
            const struct sockaddr *sock_addr, const struct sockaddr *csap_addr,
            const uint8_t *sock_mac, const uint8_t *csap_mac)
{
    csap_handle_t csap = CSAP_INVALID_HANDLE;

    CHECK_RC(tapi_udp_ip4_icmp_ip4_eth_csap_create(
                 ta, 0, if_name, TAD_ETH_RECV_NO, sock_mac, csap_mac,
                 CONST_SIN(csap_addr)->sin_addr.s_addr,
                 CONST_SIN(sock_addr)->sin_addr.s_addr,
                 CONST_SIN(sock_addr)->sin_addr.s_addr,
                 CONST_SIN(csap_addr)->sin_addr.s_addr,
                 CONST_SIN(sock_addr)->sin_port,
                 CONST_SIN(csap_addr)->sin_port,
                 &csap));

    return csap;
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
    rpc_errno                   exp_errno;

    csap_handle_t               send_csap = CSAP_INVALID_HANDLE;
    asn_value                  *template = NULL;

    int                         recv_socket = -1;

    int                         recverr = 1;

    TEST_START;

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
    TEST_GET_ERRNO_PARAM(exp_errno);

    /* Create UDP socket */
    recv_socket = rpc_socket(pco, RPC_PF_INET,
                             RPC_SOCK_DGRAM, RPC_IPPROTO_UDP);
    /* Bind socket to the local IP/port */
    rpc_bind(pco, recv_socket, sock_addr);

    /*
     * Prepare socket to receive ICMP error
     * messages
     */
    rpc_setsockopt(pco, recv_socket, RPC_IP_RECVERR, &recverr);

    /* Create CSAP */
    send_csap = create_csap(host_csap->ta, csap_if->if_name, sock_addr,
                            csap_addr, (const uint8_t *)sock_hwaddr->sa_data,
                            (const uint8_t *)csap_hwaddr->sa_data);

    template = build_template(sock_addr, csap_addr,
                              (const uint8_t *)sock_hwaddr->sa_data,
                              (const uint8_t *)csap_hwaddr->sa_data,
                              type, code);

    /* Start sending data via CSAP */
    CHECK_RC(tapi_tad_trsend_start(host_csap->ta, 0, send_csap,
                                   template, RCF_MODE_NONBLOCKING));

    MSLEEP(100);

    //@ ghost te_fc_checked = 0;
    check_so_error(pco, recv_socket, exp_errno);
    /* The previous call resets the error */
    check_so_error(pco, recv_socket, 0);
    if (exp_errno != RPC_EOK)
        check_icmp_error(pco, recv_socket, csap_addr, type, code, exp_errno);
    check_no_errors(pco, recv_socket);

    /*@ assert objective:
          te_fc_checked == (exp_errno != RPC_EOK ? 4 : 3); */
    TEST_SUCCESS;

cleanup:

    CLEANUP_RPC_CLOSE(pco, recv_socket);

    asn_free_value(template);

    if (host_csap != NULL)
        CLEANUP_CHECK_RC(rcf_ta_csap_destroy(host_csap->ta, 0,
                                             send_csap));

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

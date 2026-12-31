/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Send/receive test for IEEE Std 802.3 frames with Ethernet2 and LLC
 * encapsulation, 802.1Q tagged/untagged.
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page eth-send_recv Send/receive of untagged/tagged Ethernet2/LLC+SNAP encapsulated frames
 *
 * @objective Check possibility of Ethernet CSAP to send and receive
 *            802.1Q untagged/tagged frames, Ethernet2 vs LLC/SNAP
 *            encapsulated frames.
 *
 * @reference @ref IEEE802_1Q
 *
 * @param host_send     Host to send data
 * @param if_send       Interface of the @p host_send to send data to
 * @param hwaddr_send   IEEE 802.3 MAC address of the sender
 * @param host_recv     Host to receive data
 * @param if_recv       Interface of the @p host_recv to receive data from
 * @param hwaddr_recv   IEEE 802.3 MAC address of the receiver
 * @param tagged        Whether any/untagged/tagged frames should be
 *                      accepted by traffic pattern
 * @param llc_snap      Whether any/Ethernet2/LLC+SNAP frames should be
 *                      accepted by traffic pattern
 *
 * @par Scenario:
 *
 * -# Create eth CSAPs on @p host_send and @p host_recv with
 *    corresponding interfaces and MAC addresses. CSAPs should accept
 *    any types of tagged/untagged and encapsulation.
 * -# Prepare eth layer traffic pattern with one unit using @p tagged
 *    and @p llc_snap parameters.
 * -# Start to receive on corresponding CSAP using prepared pattern and
 *    1 second timeout.
 * -# Send four 802.3 frames:
 *      - untagged with Ethernet2 encapsulation;
 *      - tagged with Ethernet2 encapsulation;
 *      - untagged with LLC/SNAP encapsulation;
 *      - tagged with LLC/SNAP encapsulation.
 * -# Wait for receive operation completion and check number of received
 *    frames:
 *      - If both @p tagged and @p llc_snap parameters are @c any,
 *        four frames should be received;
 *      - If either @p tagged or @p llc_snap parameter is @c any,
 *        two frames should be received;
 *      - Otherwise, only one frame should be received.
 * -# Destroy created CSAPs.
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "eth/send_recv"

#define TEST_START_VARS         TEST_START_ENV_VARS
#define TEST_START_SPECIFIC     TEST_START_ENV
#define TEST_END_SPECIFIC       TEST_END_ENV

#include "te_config.h"

#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_ndn.h"
#include "tapi_tad.h"
#include "tapi_eth.h"


static const uint16_t tst_eth_type = 0xf0f0;
static const uint8_t  tst_priority = 1;

/* Create an Ethernet CSAP which accepts frames of any kind */
/*@ requires te_fc_str(ta) && te_fc_str(if_name);
    requires \valid_read(remote + (0 .. 5));
    requires \valid_read(local + (0 .. 5));
    requires \valid(csap);
    assigns *csap, te_fc_jump;
    ensures *csap != CSAP_INVALID_HANDLE; */
static void
create_eth_csap(const char *ta, const char *if_name, unsigned int recv_mode,
                const uint8_t *remote, const uint8_t *local,
                csap_handle_t *csap)
{
    asn_value *csap_spec = NULL;

    CHECK_RC(tapi_eth_add_csap_layer(&csap_spec, if_name, recv_mode,
                                     remote, local, NULL,
                                     TE_BOOL3_ANY /* tagged/untagged */,
                                     TE_BOOL3_ANY /* Ethernet2/LLC */));
    CHECK_RC(tapi_tad_csap_create(ta, 0, "eth", csap_spec, csap));

    asn_free_value(csap_spec);
}

/* Make a template or a pattern of frames */
/*@ assigns te_fc_jump;
    ensures \result != \null; */
static asn_value *
make_eth_pdu(bool is_pattern, te_bool3 tagged, te_bool3 llc_snap)
{
    asn_value *spec = NULL;
    asn_value *pdu = NULL;

    CHECK_RC(tapi_eth_add_pdu(&spec, &pdu, is_pattern, NULL, NULL,
                              &tst_eth_type, tagged, llc_snap));

    if (tagged == TE_BOOL3_TRUE)
        CHECK_RC(tapi_eth_pdu_tag_header(pdu, &tst_priority, NULL));

    if (llc_snap == TE_BOOL3_TRUE)
        CHECK_RC(tapi_eth_pdu_llc_snap(pdu));

    return spec;
}

/*@ requires te_fc_str(ta);
    requires csap != CSAP_INVALID_HANDLE;
    assigns te_fc_jump; */
static void
test_send_eth_frame(const char *ta, csap_handle_t csap,
                    te_bool3 tagged, te_bool3 llc_snap)
{
    asn_value *tmpl = make_eth_pdu(false, tagged, llc_snap);

    CHECK_RC(tapi_tad_trsend_start(ta, 0, csap, tmpl, RCF_MODE_BLOCKING));

    asn_free_value(tmpl);
}

int
main(int argc, char **argv)
{
    tapi_env_host              *host_send = NULL;
    tapi_env_host              *host_recv = NULL;
    const struct if_nameindex  *if_send = NULL;
    const struct if_nameindex  *if_recv = NULL;
    const struct sockaddr      *hwaddr_send = NULL;
    const struct sockaddr      *hwaddr_recv = NULL;

    te_bool3    tagged;
    te_bool3    llc_snap;

    csap_handle_t   send_csap = CSAP_INVALID_HANDLE;
    csap_handle_t   recv_csap = CSAP_INVALID_HANDLE;

    asn_value  *pattern = NULL;

    unsigned int    num;
    unsigned int    exp_num;


    TEST_START;
    TEST_GET_HOST(host_send);
    TEST_GET_IF(if_send);
    TEST_GET_LINK_ADDR(hwaddr_send);
    TEST_GET_HOST(host_recv);
    TEST_GET_IF(if_recv);
    TEST_GET_LINK_ADDR(hwaddr_recv);
    TEST_GET_BOOL3_PARAM(tagged);
    TEST_GET_BOOL3_PARAM(llc_snap);

    /* Create send CSAP */
    create_eth_csap(host_send->ta, if_send->if_name, TAD_ETH_RECV_NO,
                    (const uint8_t *)hwaddr_recv->sa_data,
                    (const uint8_t *)hwaddr_send->sa_data, &send_csap);

    /* Create receive CSAP */
    create_eth_csap(host_recv->ta, if_recv->if_name, TAD_ETH_RECV_ALL,
                    (const uint8_t *)hwaddr_send->sa_data,
                    (const uint8_t *)hwaddr_recv->sa_data, &recv_csap);

    /* Prepare receive pattern and start receiver */
    pattern = make_eth_pdu(true, tagged, llc_snap);
    CHECK_RC(tapi_tad_trrecv_start(host_recv->ta, 0, recv_csap,
                                   pattern, 1000, 0, RCF_TRRECV_PACKETS));

    /* Send various frames */
    test_send_eth_frame(host_send->ta, send_csap,
                        TE_BOOL3_FALSE, TE_BOOL3_FALSE);
    test_send_eth_frame(host_send->ta, send_csap,
                        TE_BOOL3_TRUE, TE_BOOL3_FALSE);
    test_send_eth_frame(host_send->ta, send_csap,
                        TE_BOOL3_FALSE, TE_BOOL3_TRUE);
    test_send_eth_frame(host_send->ta, send_csap,
                        TE_BOOL3_TRUE, TE_BOOL3_TRUE);

    rc = tapi_tad_trrecv_wait(host_recv->ta, 0, recv_csap, NULL, &num);
    if (TE_RC_GET_ERROR(rc) != TE_ETIMEDOUT)
    {
        /*@ assert defect: te_fc_error(rc) != TE_ETIMEDOUT; */
        TEST_FAIL("Unexpected status of wait operation: %r", rc);
    }

    /* Every unspecified property matches two kinds of frames */
    exp_num = (tagged == TE_BOOL3_ANY ? 2 : 1) *
              (llc_snap == TE_BOOL3_ANY ? 2 : 1);
    if (num != exp_num)
    {
        /*@ assert defect: num != exp_num; */
        TEST_FAIL("Unexpected number of packets is received");
    }

    /*@ assert objective: te_fc_error(rc) == TE_ETIMEDOUT &&
          num == (tagged == TE_BOOL3_ANY ? 2 : 1) *
                 (llc_snap == TE_BOOL3_ANY ? 2 : 1); */
    TEST_SUCCESS;

cleanup:

    asn_free_value(pattern);

    if (host_send != NULL)
        CLEANUP_CHECK_RC(tapi_tad_csap_destroy(host_send->ta, 0,
                                               send_csap));
    if (host_recv != NULL)
        CLEANUP_CHECK_RC(tapi_tad_csap_destroy(host_recv->ta, 0,
                                               recv_csap));

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

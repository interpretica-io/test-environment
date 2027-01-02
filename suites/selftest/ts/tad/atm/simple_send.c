/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * A test example
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page atm-simple_send Create ATM over Socket CSAP and send one cell
 *
 * @objective Check possibility of CSAP ATM layer creation and sending
 *            a cell using created CSAP.
 *
 * @reference @ref ITU-T-Std-I361
 *
 * @param iut_host      Host with TA with tested TAD implementation
 * @param iut_addr      IPv4 address assigned to some interface
 *                      of the host @p iut_host
 * @param pco_tst       Auxiliary RPC server
 *
 * @par Scenario:
 *
 * -# Create socket CSAP with TCP listening socket on @p iut_host bound
 *    to @p iut_addr IPv4 address and some @p port.
 * -# Create TCP over IPv4 socket on @p pco_tst and connect it to
 *    @p iut_addr : @p port.
 * -# Receive accepted socket from CSAP with listening socket and close
 *    csap with listening socket.
 * \n @htmlonly &nbsp; @endhtmlonly
 * -# Create atm.socket CSAP over accepted socket using of UNI type and
 *    corresponding parameters passed to the test.
 * -# Prepare traffic template with specified @p gfc (the rest fields
 *    are unspecified in template and should be derifed from CSAP
 *    parameters) and some payload (may be shorter than ATM cell
 *    payload).
 * -# Send ATM cell using prepared template via created atm.socket CSAP.
 * -# Receive sent cell from the socket on @p pco_tst using @p recv()
 *    function. Check that payload of the cell match sent data. If
 *    length of the sent payload is less that ATM cell payload, check
 *    that the rest of octets are zeros. Check ATM cell header.
 * \n @htmlonly &nbsp; @endhtmlonly
 * -# Close socket on @p pco_tt.
 * -# Destroy all created CSAPs.
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "atm/simple_send"

#define TEST_START_VARS     TEST_START_ENV_VARS
#define TEST_START_SPECIFIC TEST_START_ENV
#define TEST_END_SPECIFIC   TEST_END_ENV

#include "te_config.h"

#include "logger_api.h"
#include "rcf_api.h"
#include "ndn_atm.h"
#include "te_bufs.h"
#include "tapi_sockaddr.h"
#include "tapi_rpc.h"
#include "tapi_rpcsock_macros.h"
#include "tapi_env.h"
#include "tapi_tad.h"
#include "tapi_socket.h"
#include "tapi_atm.h"

#include "tapi_test.h"
#include "atm_ts.h"


/*@ requires te_fc_str(ta) && \valid(csap);
    assigns *csap, te_fc_jump;
    ensures *csap != CSAP_INVALID_HANDLE; */
static void
create_atm_csap(const char *ta, ndn_atm_type type, uint16_t vpi,
                uint16_t vci, bool congestion, bool clp, int sock,
                csap_handle_t *csap)
{
    asn_value *csap_spec = NULL;

    CHECK_RC(tapi_atm_add_csap_layer(&csap_spec, NULL,
                                     type, &vpi, &vci, &congestion, &clp));
    CHECK_RC(tapi_tad_socket_add_csap_layer(&csap_spec, sock));
    CHECK_RC(tapi_tad_csap_create(ta, 0, "atm.socket", csap_spec, csap));

    asn_free_value(csap_spec);
}

/*@ requires te_fc_str(ta) && csap != CSAP_INVALID_HANDLE;
    requires len <= ATM_PAYLOAD_LEN;
    requires len == 0 || \valid_read(payload + (0 .. len - 1));
    assigns te_fc_jump; */
static void
send_atm_cell(const char *ta, csap_handle_t csap, uint8_t gfc,
              const uint8_t *payload, size_t len)
{
    asn_value *tmpl = NULL;

    CHECK_RC(tapi_atm_add_pdu(&tmpl, false, &gfc, NULL, NULL, NULL, NULL));
    CHECK_RC(tapi_atm_add_payload(tmpl, len, payload));
    CHECK_RC(tapi_tad_trsend_start(ta, 0, csap, tmpl, RCF_MODE_BLOCKING));

    asn_free_value(tmpl);
}

/* How many times the cell was as expected, for proofs only */
//@ ghost int te_fc_checked;

/* Check that the payload is received and is followed by zeros only */
/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco) && sock >= 0;
    requires \valid_read(exp_header + (0 .. ATM_HEADER_LEN - 2));
    requires len <= ATM_PAYLOAD_LEN;
    requires len == 0 || \valid_read(payload + (0 .. len - 1));
    requires te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump,
            pco->_errno, pco->err_jump, pco->iut_err_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_atm_cell(rcf_rpc_server *pco, int sock, const uint8_t *exp_header,
               const uint8_t *payload, size_t len)
{
    const uint8_t zeros[ATM_PAYLOAD_LEN] = { 0, };
    uint8_t       cell[ATM_CELL_LEN];
    ssize_t       r;

    r = rpc_read(pco, sock, cell, sizeof(cell));
    if (r != (ssize_t)sizeof(cell))
    {
        /*@ assert defect: r != ATM_CELL_LEN; */
        TEST_FAIL("Failed to read ATM cell bytes");
    }

    RING("Sent payload is %Tm\nReceived cell is %Tm",
         payload, len, cell, sizeof(cell));

    if (memcmp(exp_header, cell, ATM_HEADER_LEN - 1) != 0)
    {
        /*@ assert defect:
              !te_fc_same_bytes(exp_header, ATM_HEADER_LEN - 1, 1, cell); */
        TEST_FAIL("Header of ATM cell%Tm\nis not as expected%Tm",
                  cell, ATM_HEADER_LEN - 1, exp_header, ATM_HEADER_LEN - 1);
    }

    if (len > 0 && memcmp(payload, cell + ATM_HEADER_LEN, len) != 0)
    {
        /*@ assert defect:
              !te_fc_same_bytes(payload, len, 1, cell + ATM_HEADER_LEN); */
        TEST_FAIL("Payload received in ATM cell%Tm\n"
                  "does not match sent data%Tm",
                  cell + ATM_HEADER_LEN, len, payload, len);
    }

    if (memcmp(zeros, cell + ATM_HEADER_LEN + len,
               ATM_PAYLOAD_LEN - len) != 0)
    {
        /*@ assert defect: !te_fc_same_bytes(zeros, ATM_PAYLOAD_LEN - len, 1,
                                             cell + ATM_HEADER_LEN + len); */
        TEST_FAIL("The rest of ATM cell is not filled with zeros%Tm",
                  cell + ATM_HEADER_LEN + len, ATM_PAYLOAD_LEN - len);
    }

    /*@ assert objective_cell: r == ATM_CELL_LEN &&
          te_fc_same_bytes(exp_header, ATM_HEADER_LEN - 1, 1, cell) &&
          te_fc_same_bytes(payload, len, 1, cell + ATM_HEADER_LEN) &&
          te_fc_same_bytes(zeros, ATM_PAYLOAD_LEN - len, 1,
                           cell + ATM_HEADER_LEN + len); */
    //@ ghost te_fc_checked++;
}

int
main(int argc, char *argv[])
{
    tapi_env_host          *iut_host = NULL;
    rcf_rpc_server         *pco_tst = NULL;
    rcf_rpc_server         *pco_iut = NULL;

    const struct sockaddr  *iut_addr = NULL;

    ndn_atm_type            type = NDN_ATM_UNI; /* PARAM */
    uint16_t                vpi;
    uint16_t                vci;
    bool congestion;
    bool clp;
    uint8_t                 gfc;

    csap_handle_t           tcp_srv_csap = CSAP_INVALID_HANDLE;
    int                     tst_s = -1;
    int                     iut_s = -1;
    csap_handle_t           csap = CSAP_INVALID_HANDLE;
    uint8_t                *payload = NULL;
    size_t                  payload_len;
    uint8_t                 exp_header[ATM_HEADER_LEN - 1];


    TEST_START;
    //@ ghost te_fc_checked = 0;

    TEST_GET_HOST(iut_host);
    TEST_GET_PCO(pco_tst);
    TEST_GET_PCO(pco_iut);
    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_INT_PARAM(vpi);
    TEST_GET_INT_PARAM(vci);
    TEST_GET_BOOL_PARAM(congestion);
    TEST_GET_BOOL_PARAM(clp);
    TEST_GET_INT_PARAM(gfc);

    /* It may be NULL, if payload_len is 0 */
    payload = te_make_buf(0, ATM_PAYLOAD_LEN, &payload_len);

    connect_atm_sockets(iut_host->ta, iut_addr, pco_tst, &tcp_srv_csap,
                        &tst_s, &iut_s);

    create_atm_csap(iut_host->ta, type, vpi, vci, congestion, clp, iut_s,
                    &csap);

    send_atm_cell(iut_host->ta, csap, gfc, payload, payload_len);

    fill_atm_header(exp_header, gfc, vpi, vci,
                    congestion ? ATM_PTI_CONGESTION : 0, clp);
    check_atm_cell(pco_tst, tst_s, exp_header, payload, payload_len);

    /*@ assert objective: te_fc_checked == 1; */
    TEST_SUCCESS;

cleanup:

    free(payload);
    CLEANUP_RPC_CLOSE(pco_tst, tst_s);

    if (iut_host != NULL)
    {
        CLEANUP_CHECK_RC(tapi_tad_csap_destroy(iut_host->ta, 0, csap));
        CLEANUP_CHECK_RC(tapi_tad_csap_destroy(iut_host->ta, 0,
                                             tcp_srv_csap));
    }

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

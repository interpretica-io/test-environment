/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * AAL5 CSAP create and send.
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page atm-aal5_send Create AAL5.ATM over Socket CSAP and send one SDU
 *
 * @objective Check possibility of CSAP AAL5 layer creation and sending
 *            data using created CSAP.
 *
 * @reference @ref ITU-T-Std-I363_5, @ref ITU-T-Std-I361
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
 * -# Create aal5.atm.socket CSAP over accepted socket using parameters
 *    for corresponding layers: @p cpcs_uu, @p cpi, @p vpi, @p vci,
 *    @p congestion, @p clp, @p gfc.
 * -# Send random amount (0..255) of random data via created CSAP.
 * \n @htmlonly &nbsp; @endhtmlonly
 * -# Receive cells one by one using @p recv() function from the socket
 *    on @p pco_tst and check that:
 *     - integer number of cells is received;
 *     - payload of cells match send data;
 *     - if required, padding filled in by zeros is inserted before AAL5
 *       CPCS PDU trayler.
 * \n @htmlonly &nbsp; @endhtmlonly
 * -# Close socket on @p pco_tst.
 * -# Destroy all created CSAPs.
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "atm/aal5_send"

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


/** Payload type bit of the last cell of a PDU, as it is in the header */
#define ATM_HDR_LAST_CELL 0x2

/*@ requires te_fc_str(ta) && \valid(csap);
    assigns *csap, te_fc_jump;
    ensures *csap != CSAP_INVALID_HANDLE; */
static void
create_aal5_csap(const char *ta, ndn_atm_type type, uint16_t vpi,
                 uint16_t vci, bool congestion, bool clp, uint8_t cpcs_uu,
                 uint8_t cpi, int sock, csap_handle_t *csap)
{
    asn_value *csap_spec = NULL;

    CHECK_RC(tapi_atm_aal5_add_csap_layer(&csap_spec, &cpcs_uu, &cpi));
    CHECK_RC(tapi_atm_add_csap_layer(&csap_spec, NULL,
                                     type, &vpi, &vci, &congestion, &clp));
    CHECK_RC(tapi_tad_socket_add_csap_layer(&csap_spec, sock));
    CHECK_RC(tapi_tad_csap_create(ta, 0, "aal5.atm.socket", csap_spec,
                                  csap));

    asn_free_value(csap_spec);
}

/*@ requires te_fc_str(ta) && csap != CSAP_INVALID_HANDLE;
    requires len == 0 || \valid_read(payload + (0 .. len - 1));
    assigns te_fc_jump; */
static void
send_aal5_pdu(const char *ta, csap_handle_t csap, uint8_t gfc,
              const uint8_t *payload, size_t len)
{
    asn_value *tmpl = NULL;

    CHECK_RC(tapi_atm_aal5_add_pdu(&tmpl, false, NULL, NULL));
    CHECK_RC(tapi_atm_add_pdu(&tmpl, false, &gfc, NULL, NULL, NULL, NULL));
    CHECK_RC(asn_write_value_field(tmpl, payload, len, "payload.#bytes"));
    CHECK_RC(tapi_tad_trsend_start(ta, 0, csap, tmpl, RCF_MODE_BLOCKING));

    asn_free_value(tmpl);
}

/* How many cells were as expected, for proofs only */
//@ ghost int te_fc_checked;

/*
 * Check a cell: there is what is left of the payload, zeros after it, and
 * the trailer in the last cell.
 */
/*@ requires \valid_read(cell + (0 .. ATM_CELL_LEN - 1));
    requires left == 0 || \valid_read(payload + (0 .. left - 1));
    requires 0 <= te_fc_checked < INT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_aal5_cell(const uint8_t *cell, const uint8_t *payload, size_t left,
                size_t total_len, bool last)
{
    const uint8_t  zeros[ATM_PAYLOAD_LEN] = { 0, };
    const uint8_t *data = cell + ATM_HEADER_LEN;
    size_t         useful = MIN(left, ATM_PAYLOAD_LEN);
    size_t         padding = ATM_PAYLOAD_LEN - useful;
    size_t         len;

    if (last)
    {
        if (padding < AAL5_TRAILER_LEN)
        {
            /*@ assert defect: last && padding < AAL5_TRAILER_LEN; */
            TEST_FAIL("There is no space for the trailer in the last cell");
        }
        padding -= AAL5_TRAILER_LEN;
    }

    if (useful > 0 && memcmp(payload, data, useful) != 0)
    {
        /*@ assert defect: !te_fc_same_bytes(payload, useful, 1, data); */
        TEST_FAIL("Unexpected payload in received cell.\n"
                  "Expected:%Tm\nGot:%Tm\n", payload, useful, data, useful);
    }

    if (memcmp(zeros, data + useful, padding) != 0)
    {
        /*@ assert defect:
              !te_fc_same_bytes(zeros, padding, 1, data + useful); */
        TEST_FAIL("Unexpected padding%Tm", data + useful, padding);
    }

    /* Length is in the trailer, before four bytes of CRC */
    len = ((size_t)cell[ATM_CELL_LEN - 6] << 8) | cell[ATM_CELL_LEN - 5];
    if (last && len != total_len)
    {
        /*@ assert defect: last && len != total_len; */
        TEST_FAIL("Unexpected length in CPCS-PDU trailer: "
                  "%zu vs expected %zu", len, total_len);
    }

    /* TODO: Check CRC-32 */

    /* Check ATM-user-to-ATM-user indication */
    if (((cell[3] & ATM_HDR_LAST_CELL) != 0) != last)
    {
        /*@ assert defect: !((cell[3] & ATM_HDR_LAST_CELL) != 0 <==> last); */
        TEST_FAIL("Unexpected ATM-user-to-ATM-user indication in the cell");
    }

    /*@ assert objective_cell:
          te_fc_same_bytes(payload, useful, 1, data) &&
          te_fc_same_bytes(zeros, padding, 1, data + useful) &&
          (last ==> len == total_len) &&
          ((cell[3] & ATM_HDR_LAST_CELL) != 0 <==> last); */
    //@ ghost te_fc_checked++;
}

/* How many times the whole PDU was received, for proofs only */
//@ ghost int te_fc_pdus;

/* Receive cells of the PDU, check them and that there is nothing more */
/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco) && sock >= 0;
    requires len <= UINT8_MAX;
    requires len == 0 || \valid_read(payload + (0 .. len - 1));
    requires te_fc_checked == 0 && te_fc_pdus < INT_MAX;
    assigns te_fc_checked, te_fc_pdus, te_fc_jump,
            pco->_errno, pco->err_jump, pco->iut_err_jump;
    ensures counted: te_fc_pdus == \old(te_fc_pdus) + 1; */
static void
check_aal5_cells(rcf_rpc_server *pco, int sock, const uint8_t *payload,
                 size_t len)
{
    uint8_t cell[ATM_CELL_LEN];
    size_t  cells = (len + AAL5_TRAILER_LEN + ATM_PAYLOAD_LEN - 1) /
                    ATM_PAYLOAD_LEN;
    size_t  sent;
    size_t  i;
    ssize_t r;

    RING("It is expected to receive %zu bytes in %zu cells", len, cells);

    /*@ loop invariant 0 <= i <= cells;
        loop invariant te_fc_checked == i;
        loop invariant te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
        loop assigns i, r, sent, cell[0 .. ATM_CELL_LEN - 1], te_fc_checked,
                     te_fc_jump, pco->_errno, pco->err_jump,
                     pco->iut_err_jump;
        loop variant cells - i; */
    for (i = 0; i < cells; i++)
    {
        RPC_AWAIT_IUT_ERROR(pco);
        r = rpc_recv(pco, sock, cell, sizeof(cell), RPC_MSG_DONTWAIT);
        if (r != (ssize_t)sizeof(cell))
        {
            /*@ assert defect: r != ATM_CELL_LEN && i < cells; */
            TEST_FAIL("Unexpected result of receiving cell %zu: %zd", i, r);
        }
        RING("Received cell is %Tm", cell, sizeof(cell));

        sent = MIN(i * ATM_PAYLOAD_LEN, len);
        check_aal5_cell(cell, payload + sent, len - sent, len,
                        i == cells - 1);
    }

    RPC_AWAIT_IUT_ERROR(pco);
    r = rpc_recv(pco, sock, cell, sizeof(cell), RPC_MSG_DONTWAIT);
    if (r != -1)
    {
        /*@ assert defect: r != -1; */
        TEST_FAIL("Something is received after the last cell");
    }
    if (RPC_ERRNO(pco) != RPC_EAGAIN)
    {
        /*@ assert defect: pco->_errno != RPC_EAGAIN; */
        TEST_FAIL("recv() failed with unexpected errno %r", RPC_ERRNO(pco));
    }

    /*@ assert objective_pdu: te_fc_checked == cells && r == -1 &&
          pco->_errno == RPC_EAGAIN; */
    //@ ghost te_fc_pdus++;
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
    uint8_t                 cpcs_uu;
    uint8_t                 cpi;

    csap_handle_t           tcp_srv_csap = CSAP_INVALID_HANDLE;
    int                     tst_s = -1;
    int                     iut_s = -1;
    csap_handle_t           csap = CSAP_INVALID_HANDLE;
    uint8_t                *payload = NULL;
    size_t                  payload_len;


    TEST_START;
    //@ ghost te_fc_checked = 0;
    //@ ghost te_fc_pdus = 0;

    TEST_GET_HOST(iut_host);
    TEST_GET_PCO(pco_tst);
    TEST_GET_PCO(pco_iut);
    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_INT_PARAM(vpi);
    TEST_GET_INT_PARAM(vci);
    TEST_GET_BOOL_PARAM(congestion);
    TEST_GET_BOOL_PARAM(clp);
    TEST_GET_INT_PARAM(gfc);
    TEST_GET_INT_PARAM(cpcs_uu);
    TEST_GET_INT_PARAM(cpi);

    payload = te_make_buf(0, 0xff, &payload_len);

    connect_atm_sockets(iut_host->ta, iut_addr, pco_tst, &tcp_srv_csap,
                        &tst_s, &iut_s);

    create_aal5_csap(iut_host->ta, type, vpi, vci, congestion, clp, cpcs_uu,
                     cpi, iut_s, &csap);

    send_aal5_pdu(iut_host->ta, csap, gfc, payload, payload_len);
    te_sleep(1);

    check_aal5_cells(pco_tst, tst_s, payload, payload_len);

    /*@ assert objective: te_fc_pdus == 1; */
    TEST_SUCCESS;

cleanup:
    free(payload);

    CLEANUP_RPC_CLOSE(pco_tst, tst_s);

    if (iut_host != NULL)
    {
        CLEANUP_CHECK_RC(tapi_tad_csap_destroy(iut_host->ta, 0,
                                               tcp_srv_csap));
        CLEANUP_CHECK_RC(tapi_tad_csap_destroy(iut_host->ta, 0,
                                               csap));
    }

    TEST_END;
}

#endif /* !DOXYGEN_TEST_SPEC */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * A test example
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page atm-simple_recv Create ATM over Socket CSAP and receive one cell
 *
 * @objective Check possibility of CSAP ATM layer creation and
 *            receiving/matching cells using created CSAP.
 *
 * @reference @ref ITU-T-Std-I361
 *
 * @param iut_host      Host with TA with tested TAD implementation
 * @param iut_addr      IPv4 address assigned to some interface
 *                      of the host @p iut_host
 * @param pco_tst       Auxiliary RPC server
 * @param csap_*        Whether corresponding CSAP parameter should
 *                      be unspecified, match or do not match sent
 *                      data
 * @param ptrn_*        Whether corresponding traffic pattern parameter
 *                      should be unspecified, match or do not match sent
 *                      data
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
 * -# Create atm.socket CSAP over accepted socket using @p type and
 *    @p csap_* parameters passed to the test.
 * -# Prepare ATM layer pattern using @p ptrn_* parameters of the test
 *    and start receive operation on created CSAP using this pattern
 *    with 1 second timeout.
 * -# Send 53-bytes of prepared ATM cell to the socket on @p pco_tst
 *    using @b write() function.
 * -# Wait for receive operation completion. If any cell is received,
 *    check that its fields match fields of sent cell. Check that no
 *    cells are received, if at least or @p ptrn_* parameter is
 *    @c nomatch, or @p ptrn_* parameter is @c unspec and corresponding
 *    @p csap_* parameter is @c nomatch.
 * \n @htmlonly &nbsp; @endhtmlonly
 * -# Close socket on @p pco_tst.
 * -# Destroy all created CSAPs.
 *
 */

#ifndef DOXYGEN_TEST_SPEC

#define TE_TEST_NAME    "atm/simple_recv"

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


/** CSAP parameter specification type */
typedef enum csap_param_spec_type {
    CSAP_PARAM_UNSPEC,  /**< Unspecified */
    CSAP_PARAM_MATCH,   /**< Match with value to be sent */
    CSAP_PARAM_NOMATCH, /**< No match with value to be sent */
} csap_param_spec_type;

/**
 * The list of values allowed for parameter of type 'rpc_socket_domain'
 */
#define CSAP_PARAM_MAPPING_LIST \
    { "unspec",   CSAP_PARAM_UNSPEC },  \
    { "match",    CSAP_PARAM_MATCH },   \
    { "nomatch",  CSAP_PARAM_NOMATCH }

/**
 * Get the value of parameter of type 'csap_param_spec_type'
 *
 * @param var_name_  Name of the variable used to get the value of
 *                   "var_name_" parameter of type 'csap_param_spec_type'
 *                   (OUT)
 */
#define TEST_GET_CSAP_PARAM(var_name_) \
    TEST_GET_ENUM_PARAM(var_name_, CSAP_PARAM_MAPPING_LIST)


static const char             *type;
static csap_param_spec_type    csap_vpi;
static csap_param_spec_type    csap_vci;
static csap_param_spec_type    csap_congestion;
static csap_param_spec_type    csap_clp;
static csap_param_spec_type    ptrn_gfc;
static csap_param_spec_type    ptrn_vpi;
static csap_param_spec_type    ptrn_vci;
static csap_param_spec_type    ptrn_payload_type;
static csap_param_spec_type    ptrn_clp;
static uint8_t                 gfc;
static uint16_t                vpi;
static uint16_t                vci;
static uint8_t                 payload_type;
static bool congestion;
static bool clp;

/* What a callback changes, for proofs only */
#define TE_FC_CB_ASSIGNS te_fc_checked, te_fc_jump
#define TE_FC_CB_INVARIANT (te_fc_checked == te_fc_calls_)

/* How many packets were as expected, for proofs only */
//@ ghost unsigned int te_fc_checked;

/*@ requires packet != \null && te_fc_str(label);
    assigns te_fc_jump; */
static int32_t
get_field(const asn_value *packet, const char *label)
{
    int32_t value;

    CHECK_RC(asn_read_int32(packet, &value, label));
    return value;
}

/*@ requires packet != \null && \valid_read((bool *)user_data);
    requires te_fc_checked < UINT_MAX;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
my_callback(asn_value *packet, void *user_data)
{
    const bool *uni = user_data;

    int32_t got_gfc = 0;
    int32_t got_vpi;
    int32_t got_vci;
    int32_t got_payload_type;
    int32_t got_clp;

    /* There is no such field in NNI header, zero is expected then */
    if (*uni)
        got_gfc = get_field(packet, "pdus.0.#atm.gfc.#plain");
    if (got_gfc != gfc)
    {
        /*@ assert defect: got_gfc != gfc; */
        TEST_FAIL("Invalid GFC in received packet: %d instead of %d",
                  got_gfc, gfc);
    }

    got_vpi = get_field(packet, "pdus.0.#atm.vpi.#plain");
    if (got_vpi != vpi)
    {
        /*@ assert defect: got_vpi != vpi; */
        TEST_FAIL("Invalid VPI in received packet: %d instead of %d",
                  got_vpi, vpi);
    }

    got_vci = get_field(packet, "pdus.0.#atm.vci.#plain");
    if (got_vci != vci)
    {
        /*@ assert defect: got_vci != vci; */
        TEST_FAIL("Invalid VCI in received packet: %d instead of %d",
                  got_vci, vci);
    }

    got_payload_type = get_field(packet, "pdus.0.#atm.payload-type.#plain");
    if (got_payload_type != payload_type)
    {
        /*@ assert defect: got_payload_type != payload_type; */
        TEST_FAIL("Invalid payload-type in received packet: %d instead of %d",
                  got_payload_type, payload_type);
    }

    got_clp = get_field(packet, "pdus.0.#atm.clp.#plain");
    if (got_clp != clp)
    {
        /*@ assert defect: got_clp != clp; */
        TEST_FAIL("Invalid CLP in received packet: %d instead of %d",
                  got_clp, clp);
    }

    RING("Packet verification - OK");

    /*@ assert objective_packet: got_gfc == gfc &&
          got_vpi == vpi &&
          got_vci == vci &&
          got_payload_type == payload_type &&
          got_clp == clp; */
    //@ ghost te_fc_checked++;
}

/* Whether a field with these CSAP and pattern parameters is to match */
/*@ assigns \nothing;
    ensures \result <==> (ptrn == CSAP_PARAM_UNSPEC ?
      csap != CSAP_PARAM_NOMATCH : ptrn == CSAP_PARAM_MATCH); */
static bool
field_matches(csap_param_spec_type csap, csap_param_spec_type ptrn)
{
    if (ptrn == CSAP_PARAM_UNSPEC)
        return csap != CSAP_PARAM_NOMATCH;

    return ptrn == CSAP_PARAM_MATCH;
}

/* Choose the value according to the parameter */
#define PARAM_VALUE(spec_, match_, nomatch_) \
    ((spec_) == CSAP_PARAM_UNSPEC ? NULL :                          \
     (spec_) == CSAP_PARAM_MATCH ? (match_) : (nomatch_))

/* Get parameters of the test, tell whether there is GFC in the header */
/*@ assigns type, csap_vpi, csap_vci, csap_congestion, csap_clp, ptrn_gfc,
            ptrn_vpi, ptrn_vci, ptrn_payload_type, ptrn_clp, gfc, vpi, vci,
            payload_type, congestion, clp, te_fc_jump;
    ensures !\result ==> gfc == 0; */
static bool
get_params(int argc, char **argv)
{
    bool uni;

    TEST_GET_STRING_PARAM(type);

    TEST_GET_CSAP_PARAM(csap_vpi);
    TEST_GET_CSAP_PARAM(csap_vci);
    TEST_GET_CSAP_PARAM(csap_congestion);
    TEST_GET_CSAP_PARAM(csap_clp);

    TEST_GET_CSAP_PARAM(ptrn_gfc);
    TEST_GET_CSAP_PARAM(ptrn_vpi);
    TEST_GET_CSAP_PARAM(ptrn_vci);
    TEST_GET_CSAP_PARAM(ptrn_payload_type);
    TEST_GET_CSAP_PARAM(ptrn_clp);

    uni = (strcmp(type, "uni") == 0);
    gfc = 0;
    if (uni)
        TEST_GET_INT_PARAM(gfc);

    TEST_GET_INT_PARAM(vpi);
    if (vpi >= (1 << (uni ? 8 : 12)))
    {
        /*@ assert defect: vpi >= 256; */
        TEST_FAIL("Too big VPI parameter");
    }
    TEST_GET_INT_PARAM(vci);
    TEST_GET_INT_PARAM(payload_type);
    if (payload_type >= (1 << 3))
    {
        /*@ assert defect: payload_type >= 8; */
        TEST_FAIL("Too big payload-type parameter");
    }
    TEST_GET_BOOL_PARAM(congestion);
    if (congestion)
        payload_type |= ATM_PTI_CONGESTION;
    TEST_GET_BOOL_PARAM(clp);

    return uni;
}

/*@ requires te_fc_str(ta) && \valid(csap);
    requires \separated(csap, &te_fc_jump);
    assigns *csap, te_fc_jump;
    ensures *csap != CSAP_INVALID_HANDLE; */
static void
create_atm_csap(const char *ta, bool uni, int sock, csap_handle_t *csap)
{
    uint16_t   vpi_nomatch = (vpi + 1) & 0xff;
    uint16_t   vci_nomatch = (vci + 1) & 0xffff;
    bool       congestion_nomatch = !congestion;
    bool       clp_nomatch = !clp;
    asn_value *csap_spec = NULL;

    CHECK_RC(tapi_atm_add_csap_layer(
                 &csap_spec, NULL, uni ? NDN_ATM_UNI : NDN_ATM_NNI,
                 PARAM_VALUE(csap_vpi, &vpi, &vpi_nomatch),
                 PARAM_VALUE(csap_vci, &vci, &vci_nomatch),
                 PARAM_VALUE(csap_congestion, &congestion,
                             &congestion_nomatch),
                 PARAM_VALUE(csap_clp, &clp, &clp_nomatch)));
    CHECK_RC(tapi_tad_socket_add_csap_layer(&csap_spec, sock));
    CHECK_RC(tapi_tad_csap_create(ta, 0, "atm.socket", csap_spec, csap));

    asn_free_value(csap_spec);
}

/*@ requires te_fc_str(ta) && csap != CSAP_INVALID_HANDLE;
    assigns te_fc_jump; */
static void
start_receiver(const char *ta, bool uni, csap_handle_t csap)
{
    uint8_t    gfc_nomatch = (gfc + 1) & 0xf;
    uint16_t   vpi_nomatch = (vpi + 1) & 0xff;
    uint16_t   vci_nomatch = (vci + 1) & 0xffff;
    uint8_t    payload_type_nomatch = (payload_type + 1) & 0x7;
    bool       clp_nomatch = !clp;
    asn_value *ptrn = NULL;

    CHECK_RC(tapi_atm_add_pdu(
                 &ptrn, true,
                 !uni ? NULL : PARAM_VALUE(ptrn_gfc, &gfc, &gfc_nomatch),
                 PARAM_VALUE(ptrn_vpi, &vpi, &vpi_nomatch),
                 PARAM_VALUE(ptrn_vci, &vci, &vci_nomatch),
                 PARAM_VALUE(ptrn_payload_type, &payload_type,
                             &payload_type_nomatch),
                 PARAM_VALUE(ptrn_clp, &clp, &clp_nomatch)));
    CHECK_RC(tapi_tad_trrecv_start(ta, 0, csap, ptrn, 1000, 1,
                                   RCF_TRRECV_PACKETS));

    asn_free_value(ptrn);
}

/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco) && sock >= 0;
    assigns te_fc_jump, pco->_errno, pco->err_jump, pco->iut_err_jump; */
static void
send_cell(rcf_rpc_server *pco, int sock)
{
    uint8_t cell[ATM_CELL_LEN];
    ssize_t r;

    fill_atm_header(cell, gfc, vpi, vci, payload_type, clp);
    /* Initialize HEC as zero */
    cell[ATM_HEADER_LEN - 1] = 0;
    te_fill_buf(cell + ATM_HEADER_LEN, ATM_PAYLOAD_LEN);

    r = rpc_write(pco, sock, cell, sizeof(cell));
    if (r != (ssize_t)sizeof(cell))
    {
        /*@ assert defect: r != ATM_CELL_LEN; */
        TEST_FAIL("Failed to send ATM cell via socket");
    }
    RING("Sent ATM cell is %Tm", cell, sizeof(cell));
}

/* How many times the cell was received or not as expected, for proofs only */
//@ ghost int te_fc_received;

/* Check that the cell is received if and only if it is expected */
/*@ requires te_fc_str(ta) && csap != CSAP_INVALID_HANDLE;
    requires te_fc_checked == 0 && te_fc_received < INT_MAX;
    assigns te_fc_checked, te_fc_received, te_fc_jump;
    ensures counted: te_fc_received == \old(te_fc_received) + 1; */
static void
check_reception(const char *ta, bool uni, csap_handle_t csap, bool expected)
{
    unsigned int got = 0;
    te_errno     rc;

    rc = tapi_tad_trrecv_wait(ta, 0, csap,
                              tapi_tad_trrecv_make_cb_data(my_callback,
                                                           &uni),
                              &got);
    if (TE_RC_GET_ERROR(rc) != (expected ? 0 : TE_ETIMEDOUT))
    {
        /*@ assert defect:
              te_fc_error(rc) != (expected ? 0 : TE_ETIMEDOUT); */
        TEST_FAIL("Unexpected result of the trrecv_wait operation: %r", rc);
    }
    if (got != (expected ? 1 : 0))
    {
        /*@ assert defect: got != (expected ? 1 : 0); */
        TEST_FAIL("%u cells are received instead of %u", got,
                  expected ? 1 : 0);
    }

    /*@ assert objective_reception:
          te_fc_error(rc) == (expected ? 0 : TE_ETIMEDOUT) &&
          got == (expected ? 1 : 0) && te_fc_checked == got; */
    //@ ghost te_fc_received++;
}

int
main(int argc, char *argv[])
{
    tapi_env_host          *iut_host = NULL;
    rcf_rpc_server         *pco_tst = NULL;
    rcf_rpc_server         *pco_iut = NULL;

    const struct sockaddr  *iut_addr = NULL;

    bool                    uni;
    bool                    expected;

    csap_handle_t           tcp_srv_csap = CSAP_INVALID_HANDLE;
    int                     tst_s = -1;
    int                     iut_s = -1;
    csap_handle_t           csap = CSAP_INVALID_HANDLE;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    //@ ghost te_fc_received = 0;

    TEST_GET_HOST(iut_host);
    TEST_GET_PCO(pco_tst);
    TEST_GET_PCO(pco_iut);
    TEST_GET_ADDR(pco_iut, iut_addr);

    uni = get_params(argc, argv);

    /*
     * A parameter of the CSAP matters if the pattern says nothing about it.
     * Congestion is a part of the payload type.
     */
    expected = field_matches(csap_vpi, ptrn_vpi) &&
               field_matches(csap_vci, ptrn_vci) &&
               field_matches(csap_clp, ptrn_clp) &&
               field_matches(csap_congestion, ptrn_payload_type) &&
               (!uni || field_matches(CSAP_PARAM_UNSPEC, ptrn_gfc));

    connect_atm_sockets(iut_host->ta, iut_addr, pco_tst, &tcp_srv_csap,
                        &tst_s, &iut_s);

    create_atm_csap(iut_host->ta, uni, iut_s, &csap);
    start_receiver(iut_host->ta, uni, csap);
    send_cell(pco_tst, tst_s);
    check_reception(iut_host->ta, uni, csap, expected);

    /*@ assert objective: te_fc_received == 1; */
    TEST_SUCCESS;

cleanup:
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

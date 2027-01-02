/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test for network address string conversions
 *
 * Testing te_netaddr_from_te_str() and te_netaddr2te_str()
 *
 * Copyright (C) 2026 OKTET Ltd. All rights reserved.
 */

/** @page tools_netaddr Network address string conversion test
 *
 * @objective Testing te_netaddr_from_te_str() correctness
 *
 * Parse every textual form Configurator uses for an address value
 * and check that printing it back yields the original string, then
 * check that malformed input is rejected.
 *
 * @par Test sequence:
 *
 */

/** Logging subsystem entity name */
/* frama-c: -t */

#define TE_TEST_NAME    "netaddr"

#include "te_config.h"

#include <sys/socket.h>

#include "tapi_test.h"
#include "te_sockaddr.h"
#include "te_string.h"

/** An address that must survive a parse-print round trip */
typedef struct roundtrip_case {
    const char *str; /**< Textual form */
    int af;          /**< Address family it denotes */
} roundtrip_case;

static const roundtrip_case roundtrips[] = {
    { "192.0.2.1", AF_INET },
    { "0.0.0.0", AF_INET },
    { "255.255.255.255", AF_INET },
    { "2001:db8::1", AF_INET6 },
    { "::1", AF_INET6 },
    { "aa:bb:cc:dd:ee:ff", AF_LOCAL },
    { "00:00:00:00:00:00", AF_LOCAL },
    { "", AF_UNSPEC },
};

static const char *const invalid[] = {
    "192.0.2.256",
    "1.2.3.4.5",
    "aa:bb:cc:dd:ee",
    "aa:bb:cc:dd:ee:ff:00",
    "2001:db8::1::2",
    "not an address",
};

int
main(int argc, char **argv)
{
    unsigned int i;
    te_errno no_str_rc;
    te_errno no_addr_rc;

    TEST_START;

    TEST_STEP("Round-trip every supported address form");
    /*@ loop invariant 0 <= i <= sizeof(roundtrips) / sizeof(roundtrips[0]);
        loop assigns i;
        loop variant sizeof(roundtrips) / sizeof(roundtrips[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(roundtrips); i++)
    {
        const roundtrip_case *c = &roundtrips[i];
        struct sockaddr_storage addr;
        const char *const empty = "";
        const char *printed;
        te_string str = TE_STRING_INIT;

        /*@ assert rows: i == 0 || i == 1 || i == 2 || i == 3 || i == 4 ||
              i == 5 || i == 6 || i == 7; */
        /*@ assert text: valid_read_string(c->str); */
        CHECK_RC(te_netaddr_from_te_str(c->str, &addr));

        if (addr.ss_family != c->af)
        {
            /*@ assert defect: addr.ss_family != c->af; */
            TEST_VERDICT("'%s' parsed as family %d, expected %d",
                         c->str, (int)addr.ss_family, c->af);
        }

        CHECK_RC(te_netaddr2te_str(SA(&addr), &str));
        /*@ assert text_kept: valid_read_string(c->str); */
        //@ ghost te_fc_literal(empty, 0);
        printed = str.ptr == NULL ? empty : str.ptr;
        /*@ assert printed: valid_read_string(printed); */
        if (strcmp(printed, c->str) != 0)
        {
            /*@ assert defect: !te_fc_same_str(printed, c->str); */
            TEST_VERDICT("'%s' printed back as '%s'", c->str, printed);
        }
        /*@ assert objective_roundtrip: addr.ss_family == c->af &&
              te_fc_same_str(printed, c->str); */
        te_string_free(&str);
    }

    TEST_STEP("Reject malformed addresses");
    /*@ loop invariant 0 <= i <= sizeof(invalid) / sizeof(invalid[0]);
        loop assigns i;
        loop variant sizeof(invalid) / sizeof(invalid[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(invalid); i++)
    {
        struct sockaddr_storage addr;
        te_errno rc;

        /*@ assert rows: i == 0 || i == 1 || i == 2 || i == 3 || i == 4 ||
              i == 5; */
        /*@ assert text: valid_read_string(invalid[i]); */
        rc = te_netaddr_from_te_str(invalid[i], &addr);
        if (rc == 0)
        {
            /*@ assert defect: rc == 0; */
            TEST_VERDICT("'%s' was accepted", invalid[i]);
        }
        /*@ assert objective_refused: rc != 0; */
    }

    TEST_STEP("Reject NULL arguments");
    {
        struct sockaddr_storage addr;

        no_str_rc = te_netaddr_from_te_str(NULL, &addr);
        if (no_str_rc == 0)
        {
            /*@ assert defect: no_str_rc == 0; */
            TEST_VERDICT("A NULL string was accepted");
        }
        no_addr_rc = te_netaddr_from_te_str("192.0.2.1", NULL);
        if (no_addr_rc == 0)
        {
            /*@ assert defect: no_addr_rc == 0; */
            TEST_VERDICT("A NULL address was accepted");
        }
    }

    /* Addresses of the tables are checked above, one by one */
    /*@ assert objective: no_str_rc != 0 && no_addr_rc != 0; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

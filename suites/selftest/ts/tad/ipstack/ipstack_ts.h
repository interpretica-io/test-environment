/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * Common definitions of IP stack tests
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __IPSTACK_TS_H__
#define __IPSTACK_TS_H__

#include "te_config.h"

#include "te_str.h"
#include "asn_usr.h"
#include "tapi_test.h"

/**
 * Set the checksum of the IPv4 payload according to a test parameter.
 *
 * @param template  Template with the IPv4 layer next to the top one
 * @param chksum    @c correct or @c +<diff>
 *
 * @return @c true if the checksum is to be correct.
 */
/*@ requires template != \null;
    requires te_fc_str(chksum);
    assigns te_fc_jump; */
static inline bool
set_checksum(asn_value *template, const char *chksum)
{
    const char *diff_str;
    uintmax_t   diff = 0;

    if (strcmp(chksum, "correct") == 0)
        return true;

    diff_str = te_str_strip_prefix(chksum, "+");
    if (diff_str == NULL)
    {
        /*@ assert defect: diff_str == \null; */
        TEST_FAIL("Invalid 'chksum' parameter value '%s'", chksum);
    }

    CHECK_RC(te_strtoumax(diff_str, 0, &diff));
    CHECK_RC(asn_write_int32(template, diff,
                             "pdus.1.#ip4.pld-checksum.#diff"));
    return false;
}

#endif /* !__IPSTACK_TS_H__ */

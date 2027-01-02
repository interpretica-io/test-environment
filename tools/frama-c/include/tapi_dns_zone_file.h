/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: DNS zone files
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_DNS_ZONE_FILE_H__
#define __TE_FC_TAPI_DNS_ZONE_FILE_H__

#include_next "tapi_dns_zone_file.h"

#include <te_framac.h>

/*@ requires te_fc_str(ta);
    requires resource_records_n > 0;
    requires \valid(resource_records + (0 .. resource_records_n - 1));
    requires base_dir == \null || te_fc_str(base_dir);
    requires pathname == \null || te_fc_str(pathname);
    requires \valid(result_pathname);
    assigns *result_pathname;
    ensures \result != 0 ==> *result_pathname == \old(*result_pathname);
    ensures \result == 0 ==> te_fc_result_str(*result_pathname); */
extern te_errno tapi_dns_zone_file_create(const char *ta,
                                      tapi_dns_zone_file_rr *resource_records,
                                      size_t resource_records_n,
                                      const char *base_dir,
                                      const char *pathname,
                                      char **result_pathname);

/*@ requires te_fc_str(ta) && te_fc_str(pathname);
    assigns \nothing; */
extern te_errno tapi_dns_zone_file_destroy(const char *ta,
                                           const char *pathname);

#endif /* !__TE_FC_TAPI_DNS_ZONE_FILE_H__ */

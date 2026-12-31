/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: checksums
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAD_COMMON_H__
#define __TE_FC_TAD_COMMON_H__

#define calculate_checksum te_fc_real_calculate_checksum
#include_next "tad_common.h"
#undef calculate_checksum

#include "te_framac.h"

/* The sum of the data is not known, it is what tests check */
/*@ requires \valid_read((char *)data + (0 .. length - 1));
    assigns \nothing; */
extern uint16_t calculate_checksum(const void *data, size_t length);

#endif /* !__TE_FC_TAD_COMMON_H__ */

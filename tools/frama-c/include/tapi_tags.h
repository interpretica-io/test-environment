/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: TRC tags
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_TAGS_H__
#define __TE_FC_TAPI_TAGS_H__

#include_next "tapi_tags.h"

#include <te_framac.h>

/*@ requires te_fc_str(tag);
    requires value == \null || te_fc_str(value);
    assigns \nothing; */
extern te_errno tapi_tags_add_tag(const char *tag, const char *value);

#endif /* !__TE_FC_TAPI_TAGS_H__ */

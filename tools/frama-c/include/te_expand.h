/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: parameters in strings
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_EXPAND_H__
#define __TE_FC_TE_EXPAND_H__

#include_next "te_expand.h"

#include <te_framac.h>
#include <te_string.h>
#include <te_kvpair.h>

/* A part of the result may be there after a failure */
/*@ requires te_fc_str(src);
    requires posargs == \null ||
      \valid_read(posargs + (0 .. TE_EXPAND_MAX_POS_ARGS - 1));
    requires \valid_read(kvpairs);
    requires initialised: te_fc_string_init(dest);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_string_init(dest);
    ensures \result == 0 ==> te_fc_string_set(dest); */
extern te_errno
te_string_expand_kvpairs(const char *src,
                         const char *posargs[TE_EXPAND_MAX_POS_ARGS],
                         const te_kvpair_h *kvpairs, te_string *dest);

#endif /* !__TE_FC_TE_EXPAND_H__ */

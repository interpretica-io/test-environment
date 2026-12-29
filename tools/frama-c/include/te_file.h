/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: files of the Engine
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_FILE_H__
#define __TE_FC_TE_FILE_H__

#include_next "te_file.h"

#include "te_framac.h"

#include "te_string.h"

/* On success there is a string, though it may be empty */
/*@ requires initialised: te_fc_string_init(dest);
    requires fmt_not_null: te_fc_str(path_fmt);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_string_init(dest);
    ensures \result == 0 ==> te_fc_string_set(dest) &&
      \valid(dest->ptr + (0 .. dest->len)); */
extern te_errno te_file_read_string(te_string *dest, bool binary,
                                    size_t maxsize,
                                    const char *path_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern te_errno te_unlink_fmt(const char *fmt, ...);

#endif /* !__TE_FC_TE_FILE_H__ */

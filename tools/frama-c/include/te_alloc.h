/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: memory
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_ALLOC_H__
#define __TE_FC_ALLOC_H__

#include_next "te_alloc.h"

#include "te_framac.h"

/*
 * Memory is not tracked, see te_fc_free(). The contents is not known,
 * even if it is filled with zeroes.
 */

/*@ assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. size - 1)); */
extern void *te_alloc_internal(size_t size, bool initialize,
                               const char *filename, int line);

/*@ requires te_fc_str(s);
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *te_fc_strdup(const char *s);

#undef TE_STRDUP
#define TE_STRDUP(src_) te_fc_strdup(src_)

#endif /* !__TE_FC_ALLOC_H__ */

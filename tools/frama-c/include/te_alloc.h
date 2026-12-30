/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: memory
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_ALLOC_H__
#define __TE_FC_ALLOC_H__

#define te_is_valid_alloc      te_fc_real_te_is_valid_alloc
#define te_alloc_adjust_extent te_fc_real_te_alloc_adjust_extent
#include_next "te_alloc.h"
#undef te_is_valid_alloc
#undef te_alloc_adjust_extent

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

/* That a copy is the same is not promised, there is a test of it */
/*@ requires size == 0 || \valid_read((char *)src + (0 .. size - 1));
    assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. size - 1)); */
extern void *te_fc_memdup(const void *src, size_t size);

#undef TE_MEMDUP
#define TE_MEMDUP(src_, size_) te_fc_memdup(src_, size_)

/*@ requires te_fc_str(s);
    assigns \nothing;
    ensures te_fc_result_str(\result);
    ensures valid_read_string(s) && maxsize <= strlen(s) ==>
      \valid_read(\result + (0 .. maxsize)); */
extern char *te_fc_strndup(const char *s, size_t maxsize);

#undef TE_STRNDUP
#define TE_STRNDUP(src_, maxsize_) te_fc_strndup(src_, maxsize_)

/** What te_is_valid_alloc() returned last */
extern bool te_fc_alloc_valid;

/*@ assigns te_fc_alloc_valid;
    ensures \result == te_fc_alloc_valid; */
extern bool te_is_valid_alloc(size_t nmemb, size_t size);

/*@ requires \valid(length);
    requires offset < bufsize;
    assigns *length;
    ensures \result == 0 || \result == 1; */
extern bool te_alloc_adjust_extent(size_t bufsize, size_t offset,
                                   size_t *length);

#endif /* !__TE_FC_ALLOC_H__ */

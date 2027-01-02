/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: memory in tests
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_MEM_H__
#define __TE_FC_TAPI_MEM_H__

#include_next "tapi_mem.h"

#include <te_framac.h>
#include <rcf_api.h>

/*@ assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. size - 1));
    ensures size < TE_FC_POOL_SIZE ==> te_fc_result_buf(\result, size); */
extern void *tapi_malloc(size_t size);

/*
 * WP does not see that bytes are enough for elements of another type, so it
 * is told for the types tests use. Add a new one here if it is necessary.
 */
/*@ requires size == 0 || nmemb <= SIZE_MAX / size;
    assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. nmemb * size - 1));
    ensures \forall integer i; 0 <= i < nmemb * size ==>
      ((char *)\result)[i] == 0;
    ensures flags: size == sizeof(bool) ==>
      \valid((bool *)\result + (0 .. nmemb - 1));
    ensures pointers: size == sizeof(char *) ==>
      \valid((char **)\result + (0 .. nmemb - 1));
    ensures csaps: size == sizeof(rcf_trpoll_csap) ==>
      \valid((rcf_trpoll_csap *)\result + (0 .. nmemb - 1)); */
extern void *tapi_calloc(size_t nmemb, size_t size);

/*@ requires te_fc_str(s);
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *tapi_strdup(const char *s);

#endif /* !__TE_FC_TAPI_MEM_H__ */

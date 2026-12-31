/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: dynamic vectors
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_VECTOR_H__
#define __TE_FC_VECTOR_H__

/* These are inline functions, get them out of the way */
#define te_vec_size te_fc_real_te_vec_size
#define te_vec_get_safe_immutable te_fc_real_te_vec_get_safe_immutable
#define te_vec_get_safe_mutable te_fc_real_te_vec_get_safe_mutable
#define te_vec_append_array_safe te_fc_real_te_vec_append_array_safe
#include_next "te_vector.h"
#undef te_vec_size
#undef te_vec_get_safe_immutable
#undef te_vec_get_safe_mutable
#undef te_vec_append_array_safe

#include "te_framac.h"

/*@ requires \valid_read(vec);
    requires vec->data.len == 0 || vec->element_size > 0;
    assigns \nothing;
    ensures vec->data.len == 0 ==> \result == 0;
    ensures vec->data.len != 0 ==>
      \result == vec->data.len / vec->element_size; */
extern size_t te_vec_size(const te_vec *vec);

/*@ requires \valid_read(vec);
    requires vec->element_size == element_size && element_size > 0;
    requires in_range: (index + 1) * element_size <= vec->data.len;
    assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. element_size - 1)); */
extern const void *te_vec_get_safe_immutable(const te_vec *vec, size_t index,
                                       size_t element_size);

/*@ requires \valid_read(vec);
    requires vec->element_size == element_size && element_size > 0;
    requires in_range: (index + 1) * element_size <= vec->data.len;
    assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. element_size - 1)); */
extern void *te_vec_get_safe_mutable(te_vec *vec, size_t index,
                                       size_t element_size);

/*@ requires \valid(vec);
    requires same_type: element_size == vec->element_size;
    requires count == 0 || \valid_read((char *)elements);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len == \old(vec->data.len) + count * element_size; */
extern te_errno te_vec_append_array_safe(te_vec *vec, const void *elements,
                                         size_t count, size_t element_size);

/*@ requires \valid(vec);
    requires fmt_not_null: te_fc_str(fmt);
    requires vec->element_size == sizeof(char *);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len == \old(vec->data.len) + sizeof(char *); */
extern te_errno te_vec_append_str_fmt(te_vec *vec, const char *fmt, ...);

/*@ requires \valid(vec);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len == 0; */
extern void te_vec_reset(te_vec *vec);

/*@ requires \valid(vec);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len == 0; */
extern void te_vec_free(te_vec *vec);

/*@ requires \valid(vec);
    requires pointers: vec->element_size == sizeof(void *);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len == 0; */
extern void te_vec_deep_free(te_vec *vec);

/*
 * What is in a vector is not modelled, but an element of a vector of strings
 * is a string or NULL.
 */
/*@ requires \valid_read(vec);
    requires vec->element_size == sizeof(char *);
    requires in_range: (index + 1) * sizeof(char *) <= vec->data.len;
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_fc_vec_get_str(const te_vec *vec, size_t index);

#undef TE_VEC_GET
#define TE_VEC_GET(type_, te_vec_, index_) \
    (*_Generic((type_ *)NULL,                                           \
               char **: (type_ []){                                     \
                    (type_)te_fc_vec_get_str(te_vec_, index_)},         \
               const char **: (type_ []){                               \
                    (type_)te_fc_vec_get_str(te_vec_, index_)},         \
               default: (type_ *)te_vec_get_safe(te_vec_, index_,       \
                                                 sizeof(type_))))

/* How many strings there are is not promised, there is a test of it */
/*@ requires str == \null || te_fc_str(str);
    requires \valid(strvec);
    requires strvec->element_size == sizeof(char *);
    assigns strvec->data.ptr, strvec->data.size, strvec->data.len;
    ensures \result >= 0; */
extern te_errno te_vec_split_string(const char *str, te_vec *strvec, char sep,
                                    bool empty_is_none);

/** What te_vec_find_str() returned last */
extern bool te_fc_vec_found;

/*@ requires \valid_read(vec);
    requires vec->element_size == sizeof(char *);
    requires str == \null || te_fc_str(str);
    requires index == \null || \valid(index);
    assigns te_fc_vec_found, *index;
    ensures \result == te_fc_vec_found; */
extern bool te_vec_find_str(const te_vec *vec, const char *str,
                            unsigned int *index);

#endif /* !__TE_FC_VECTOR_H__ */

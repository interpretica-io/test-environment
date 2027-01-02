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
#define te_vec_get_immutable te_fc_real_te_vec_get_immutable
#define te_vec_get_mutable te_fc_real_te_vec_get_mutable
#define te_vec_get_safe_immutable te_fc_real_te_vec_get_safe_immutable
#define te_vec_get_safe_mutable te_fc_real_te_vec_get_safe_mutable
#define te_vec_append_array_safe te_fc_real_te_vec_append_array_safe
#define te_vec_get_index te_fc_real_te_vec_get_index
#define te_vec_append te_fc_real_te_vec_append
#define te_vec_append_array te_fc_real_te_vec_append_array
#define te_vec_replace te_fc_real_te_vec_replace
#define te_vec_transfer te_fc_real_te_vec_transfer
#define te_vec_transfer_append te_fc_real_te_vec_transfer_append
#define te_vec_search te_fc_real_te_vec_search
#include_next "te_vector.h"
#undef te_vec_size
#undef te_vec_get_immutable
#undef te_vec_get_mutable
#undef te_vec_get_safe_immutable
#undef te_vec_get_safe_mutable
#undef te_vec_append_array_safe
#undef te_vec_get_index
#undef te_vec_append
#undef te_vec_append_array
#undef te_vec_replace
#undef te_vec_transfer
#undef te_vec_transfer_append
#undef te_vec_search

#include <te_framac.h>

/*
 * A destructor of elements may change something. If it does, the test is to
 * say how to call it:
 *
 * #undef TE_FC_VEC_DESTROY
 * #define TE_FC_VEC_DESTROY() count_destroy(NULL)
 *
 * How many times it is called is not known, so its contract must only say
 * what it assigns. Nothing warns if it is forgotten, but a proof is wrong
 * then.
 */
#define TE_FC_VEC_DESTROY() ((void)0)

/*@ requires \valid_read(vec);
    requires vec->data.len == 0 || vec->element_size > 0;
    assigns \nothing;
    ensures vec->data.len == 0 ==> \result == 0;
    ensures vec->data.len != 0 ==>
      \result == vec->data.len / vec->element_size; */
extern size_t te_vec_size(const te_vec *vec);

/*@ requires \valid_read(vec) && vec->element_size > 0;
    requires in_range: (index + 1) * vec->element_size <= vec->data.len;
    assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. vec->element_size - 1)); */
extern const void *te_vec_get_immutable(const te_vec *vec, size_t index);

/*@ requires \valid_read(vec) && vec->element_size > 0;
    requires in_range: (index + 1) * vec->element_size <= vec->data.len;
    assigns \nothing;
    ensures \result != \null;
    ensures \valid((char *)\result + (0 .. vec->element_size - 1)); */
extern void *te_vec_get_mutable(te_vec *vec, size_t index);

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
#define te_vec_reset(vec_) \
    (TE_FC_VEC_DESTROY(), te_vec_reset(vec_))

/*@ requires \valid(vec);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.ptr == \null && vec->data.len == 0; */
extern void te_vec_free(te_vec *vec);
#define te_vec_free(vec_) \
    (TE_FC_VEC_DESTROY(), te_vec_free(vec_))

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

/*
 * Elements which are put or got are of int or of a pointer type: WP does not
 * see that bytes of an object are valid. How many elements there are is
 * promised only if a function does not change it.
 */

/*@ requires \valid(vec);
    requires null: element == \null;
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len == \old(vec->data.len) + vec->element_size; */
extern te_errno te_fc_vec_append_zero(te_vec *vec, const void *element);
#define te_vec_append(vec_, element_) te_fc_vec_append_zero(vec_, element_)

/*@ requires \valid(vec);
    requires null: elements == \null;
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len ==
      \old(vec->data.len) + count * vec->element_size; */
extern te_errno te_fc_vec_append_zeroes(te_vec *vec, const void *elements,
                                        size_t count);
#define te_vec_append_array(vec_, elements_, count_) \
    te_fc_vec_append_zeroes(vec_, elements_, count_)

/*@ requires \valid(vec);
    requires \valid_read(new_val);
    requires same_type: vec->element_size == sizeof(*new_val);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len % vec->element_size == 0; */
extern void *te_fc_vec_replace_int(te_vec *vec, size_t index,
                                   const int *new_val);

/*@ requires \valid(vec);
    requires \valid(dest);
    requires same_type: vec->element_size == sizeof(*dest);
    requires in_range: (index + 1) * vec->element_size <= vec->data.len;
    assigns *dest; */
extern void te_fc_vec_transfer_int(te_vec *vec, size_t index, int *dest);

/*@ requires \valid(vec);
    requires \valid_read(new_val);
    requires same_type: vec->element_size == sizeof(*new_val);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len % vec->element_size == 0; */
extern void *te_fc_vec_replace_ptr(te_vec *vec, size_t index,
                                   void **new_val);

/*@ requires \valid(vec);
    requires \valid(dest);
    requires same_type: vec->element_size == sizeof(*dest);
    requires in_range: (index + 1) * vec->element_size <= vec->data.len;
    assigns *dest; */
extern void te_fc_vec_transfer_ptr(te_vec *vec, size_t index, void **dest);

/*@ requires \valid(vec);
    requires null: dest == \null;
    requires in_range: (index + 1) * vec->element_size <= vec->data.len;
    assigns \nothing; */
extern void te_fc_vec_transfer_drop(te_vec *vec, size_t index, void *dest);

#define te_vec_replace(vec_, index_, new_val_) \
    (TE_FC_VEC_DESTROY(),                                               \
     _Generic((new_val_),                                               \
             int *: te_fc_vec_replace_int,                              \
             const int *: te_fc_vec_replace_int,                        \
             void **: te_fc_vec_replace_ptr)(vec_, index_, new_val_))

#define te_vec_transfer(vec_, index_, dest_) \
    (TE_FC_VEC_DESTROY(),                                               \
     _Generic((dest_),                                                  \
             int *: te_fc_vec_transfer_int,                             \
             void **: te_fc_vec_transfer_ptr,                           \
             default: te_fc_vec_transfer_drop)(vec_, index_, dest_))

/*@ requires \valid(vec);
    requires \valid(dest);
    requires same_type: vec->element_size == dest->element_size;
    assigns dest->data.ptr, dest->data.size, dest->data.len;
    ensures dest->data.len % dest->element_size == 0; */
extern size_t te_fc_vec_move(te_vec *vec, size_t start_index, size_t count,
                             te_vec *dest);

/*@ requires \valid(vec);
    requires null: dest == \null;
    assigns \nothing; */
extern size_t te_fc_vec_move_drop(te_vec *vec, size_t start_index,
                                  size_t count, void *dest);

#define te_vec_transfer_append(vec_, start_, count_, dest_) \
    (TE_FC_VEC_DESTROY(),                                               \
     _Generic((dest_),                                                  \
             te_vec *: te_fc_vec_move,                                  \
             default: te_fc_vec_move_drop)(vec_, start_, count_, dest_))

/*@ requires \valid(vec);
    assigns vec->data.ptr, vec->data.size, vec->data.len;
    ensures vec->data.len % vec->element_size == 0; */
extern void te_vec_remove(te_vec *vec, size_t start_index, size_t count);
#define te_vec_remove(vec_, start_index_, count_) \
    (TE_FC_VEC_DESTROY(), te_vec_remove(vec_, start_index_, count_))

/* That elements are sorted is not promised. Do not use old pointers to them. */
/*@ requires \valid(vec);
    assigns \nothing; */
extern void te_vec_sort(te_vec *vec, int (*compar)(const void *elt1,
                                                   const void *elt2));

/*@ requires \valid_read(vec);
    requires vec->element_size > 0 && vec->data.len > 0;
    requires ptr != \null;
    assigns \nothing; */
extern size_t te_vec_get_index(const te_vec *vec, const void *ptr);

/*@ requires \valid_read(vec);
    requires key != \null;
    requires \valid(minpos) && \valid(maxpos);
    assigns *minpos, *maxpos; */
extern bool te_fc_vec_search(const te_vec *vec, const void *key,
                             int (*compar)(const void *key, const void *elt),
                             unsigned int *minpos, unsigned int *maxpos);

/*@ requires \valid_read(vec);
    requires key != \null;
    requires null: minpos == \null && maxpos == \null;
    assigns \nothing; */
extern bool te_fc_vec_exists(const te_vec *vec, const void *key,
                             int (*compar)(const void *key, const void *elt),
                             void *minpos, void *maxpos);

#define te_vec_search(vec_, key_, compar_, minpos_, maxpos_) \
    _Generic((minpos_),                                                 \
             unsigned int *: te_fc_vec_search,                          \
             default: te_fc_vec_exists)(vec_, key_, compar_,            \
                                        minpos_, maxpos_)

/*
 * Index of the element where TE_VEC_FOREACH() is. That the loop does not stop
 * too early is not promised, count the elements.
 */
extern size_t te_fc_vec_iter;

/*@ requires \valid_read(vec);
    requires vec->element_size > 0;
    assigns te_fc_vec_iter;
    ensures te_fc_vec_iter == 0;
    ensures vec->data.len / vec->element_size == 0 ==> \result == \null;
    ensures \result != \null ==>
      \valid((char *)\result + (0 .. vec->element_size - 1)); */
extern void *te_fc_vec_first(const te_vec *vec);

/*@ requires \valid_read(vec);
    requires vec->element_size > 0;
    requires te_fc_vec_iter < vec->data.len / vec->element_size;
    assigns te_fc_vec_iter;
    ensures te_fc_vec_iter == \old(te_fc_vec_iter) + 1;
    ensures te_fc_vec_iter == vec->data.len / vec->element_size ==>
      \result == \null;
    ensures \result != \null ==>
      \valid((char *)\result + (0 .. vec->element_size - 1)); */
extern void *te_fc_vec_next(const te_vec *vec);

#undef TE_VEC_FOREACH
#define TE_VEC_FOREACH(te_vec_, elem_) \
    for ((elem_) = te_fc_vec_first(te_vec_); (elem_) != NULL;           \
         (elem_) = te_fc_vec_next(te_vec_))

#endif /* !__TE_FC_VECTOR_H__ */

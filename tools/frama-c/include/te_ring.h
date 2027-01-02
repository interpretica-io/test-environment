/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: ring buffers
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_RING_H__
#define __TE_FC_RING_H__

#define te_ring_put te_fc_real_te_ring_put
#define te_ring_get te_fc_real_te_ring_get
#define te_ring_put_many te_fc_real_te_ring_put_many
#define te_ring_get_many te_fc_real_te_ring_get_many
#include_next "te_ring.h"
#undef te_ring_put
#undef te_ring_get
#undef te_ring_put_many
#undef te_ring_get_many

#include <te_framac.h>
#include <te_vector.h>

/* Destructors are called with TE_FC_VEC_DESTROY(), see te_vector.h */

/* What is in a ring and how many elements there are is not promised */

/*@ requires \valid(ring);
    requires \valid_read(element);
    requires same_type: ring->data.element_size == sizeof(*element);
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len;
    ensures \result >= 0; */
extern te_errno te_fc_ring_put_uint(te_ring *ring,
                                    const unsigned int *element);

/*@ requires \valid(ring);
    requires \valid_read(element);
    requires same_type: ring->data.element_size == sizeof(*element);
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len;
    ensures \result >= 0; */
extern te_errno te_fc_ring_put_int(te_ring *ring, const int *element);

/* Elements of other types are not supported yet */
#define te_ring_put(ring_, element_) \
    (TE_FC_VEC_DESTROY(),                                               \
     _Generic((element_),                                               \
             unsigned int *: te_fc_ring_put_uint,                       \
             const unsigned int *: te_fc_ring_put_uint,                 \
             int *: te_fc_ring_put_int,                                 \
             const int *: te_fc_ring_put_int)(ring_, element_))

/*@ requires \valid(ring);
    requires null: element == \null;
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len;
    ensures \result >= 0; */
extern te_errno te_fc_ring_drop(te_ring *ring, void *element);

/*@ requires \valid(ring);
    requires \valid(element);
    requires same_type: ring->data.element_size == sizeof(*element);
    assigns *element,
      ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len;
    ensures \result >= 0; */
extern te_errno te_fc_ring_get_uint(te_ring *ring, unsigned int *element);

#define te_ring_get(ring_, element_) \
    (TE_FC_VEC_DESTROY(),                                               \
     _Generic((element_),                                               \
             unsigned int *: te_fc_ring_get_uint,                       \
             default: te_fc_ring_drop)(ring_, element_))

/*@ requires \valid_read(ring);
    requires \valid(dest);
    requires same_type: ring->data.element_size == dest->element_size;
    requires no_destructor: dest->destroy == \null;
    assigns dest->data.ptr, dest->data.size, dest->data.len; */
extern size_t te_ring_copy(const te_ring *ring, size_t count, te_vec *dest);

/*@ requires \valid(ring);
    requires count == 0 || \valid_read(elements + (0 .. count - 1));
    requires same_type: ring->data.element_size == sizeof(*elements);
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len; */
extern size_t te_fc_ring_put_many_uint(te_ring *ring, size_t count,
                                       const unsigned int *elements);

/*@ requires \valid(ring);
    requires count == 0 || \valid_read(elements + (0 .. count - 1));
    requires same_type: ring->data.element_size == sizeof(*elements);
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len; */
extern size_t te_fc_ring_put_many_ptr(te_ring *ring, size_t count,
                                       void **elements);

#define te_ring_put_many(ring_, count_, elements_) \
    _Generic((elements_),                                               \
             unsigned int *: te_fc_ring_put_many_uint,                  \
             const unsigned int *: te_fc_ring_put_many_uint,            \
             void **: te_fc_ring_put_many_ptr)(ring_, count_, elements_)

/*@ requires \valid(ring);
    requires \valid(dest);
    requires same_type:
      ring->data.element_size == dest->element_size;
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len,
      dest->data.ptr, dest->data.size, dest->data.len; */
extern size_t te_fc_ring_get_many(te_ring *ring, size_t count,
                                  te_vec *dest);

/*@ requires \valid(ring);
    requires null: dest == \null;
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len; */
extern size_t te_fc_ring_drop_many(te_ring *ring, size_t count,
                                   void *dest);

#define te_ring_get_many(ring_, count_, dest_) \
    (TE_FC_VEC_DESTROY(),                                               \
     _Generic((dest_),                                                  \
             te_vec *: te_fc_ring_get_many,                             \
             default: te_fc_ring_drop_many)(ring_, count_, dest_))

/*@ requires \valid(ring);
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len; */
extern void te_ring_resize(te_ring *ring, size_t new_ring_size);
#define te_ring_resize(ring_, new_ring_size_) \
    (TE_FC_VEC_DESTROY(), te_ring_resize(ring_, new_ring_size_))

/*@ requires \valid(ring);
    assigns ring->ring_size, ring->rptr, ring->fill, ring->data.data.ptr,
      ring->data.data.size, ring->data.data.len; */
extern void te_ring_free(te_ring *ring);
#define te_ring_free(ring_) \
    (TE_FC_VEC_DESTROY(), te_ring_free(ring_))

#endif /* !__TE_FC_RING_H__ */

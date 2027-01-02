/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: compound strings
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_COMPOUND_H__
#define __TE_FC_TE_COMPOUND_H__

#include_next "te_compound.h"

#include <te_framac.h>
#include <te_string.h>
#include <te_vector.h>
#include <te_kvpair.h>
#include <te_json.h>

/** What the functions returned last */
struct te_fc_compound_last {
    te_compound_kind kind;  /**< te_compound_classify() */
    bool valid;             /**< te_compound_validate() */
    bool found;             /**< te_compound_extract() */
    size_t count;           /**< te_compound_count() */
};
extern struct te_fc_compound_last te_fc_compound;

/** The string is changed but it is not thrown away */
#define te_fc_compound_kept(old_, str_) \
    (te_fc_string(str_) && ((old_) != \null ==> te_fc_string_set(str_)))

/*@ requires te_fc_string(comp);
    assigns te_fc_compound.kind;
    ensures \result == te_fc_compound.kind; */
extern te_compound_kind te_compound_classify(const te_string *comp);

/*@ requires te_fc_string(comp);
    assigns te_fc_compound.valid;
    ensures \result == te_fc_compound.valid; */
extern bool te_compound_validate(const te_string *comp);

/*@ requires comp == \null || te_fc_str(comp);
    assigns te_fc_compound.valid;
    ensures \result == te_fc_compound.valid; */
extern bool te_compound_validate_str(const char *comp);

/*@ requires te_fc_string(dst) && te_fc_string(comp);
    requires \separated(dst, comp);
    requires key == \null || te_fc_str(key);
    assigns dst->ptr, dst->size, dst->len, te_fc_compound.found;
    ensures \result == te_fc_compound.found;
    ensures te_fc_compound_kept(\old(dst->ptr), dst);
    ensures \result ==> te_fc_string_set(dst) &&
      \valid_read(dst->ptr + (0 .. dst->len)); */
extern bool te_compound_extract(te_string *dst, const te_string *comp,
                                const char *key, size_t idx);

/*@ requires te_fc_string(comp);
    requires key == \null || te_fc_str(key);
    assigns te_fc_compound.count;
    ensures \result == te_fc_compound.count; */
extern size_t te_compound_count(const te_string *comp, const char *key);

/* WP does not use contracts of variadic functions */
/*@ requires te_fc_string(comp);
    requires key == \null || te_fc_str(key);
    requires val_fmt == \null || te_fc_str(val_fmt);
    assigns comp->ptr, comp->size, comp->len;
    ensures te_fc_compound_kept(\old(comp->ptr), comp);
    ensures val_fmt != \null ==> te_fc_string_set(comp);
    ensures comp->ptr != \null ==>
      \valid_read(comp->ptr + (0 .. comp->len)); */
extern void te_fc_compound_set(te_string *comp, const char *key,
                               te_compound_mod_op mod_op,
                               const char *val_fmt);
#define te_compound_set(comp_, key_, mod_op_, val_fmt_, args_...) \
    te_fc_compound_set(comp_, key_, mod_op_, val_fmt_)

/*@ requires te_fc_string(comp);
    requires key == \null || te_fc_str(key);
    requires te_fc_str(value);
    assigns comp->ptr, comp->size, comp->len;
    ensures te_fc_string_set(comp); */
extern void te_fc_compound_append(te_string *comp, const char *key,
                                  const char *value);
#define te_compound_append_fast(comp_, key_, value_) \
    te_fc_compound_append(comp_, key_, value_)

/*@ requires te_fc_string(dst) && te_fc_string(src);
    requires \separated(dst, src);
    assigns dst->ptr, dst->size, dst->len;
    ensures te_fc_compound_kept(\old(dst->ptr), dst);
    ensures src->ptr != \null ==> te_fc_string_set(dst);
    ensures dst->ptr != \null ==>
      \valid_read(dst->ptr + (0 .. dst->len)); */
extern void te_compound_merge(te_string *dst, const te_string *src,
                              te_compound_mod_op mod_op);

/*@ requires te_fc_string(dst) && \valid_read(vec);
    requires vec->element_size == sizeof(char *);
    assigns dst->ptr, dst->size, dst->len;
    ensures te_fc_compound_kept(\old(dst->ptr), dst); */
extern void te_vec2compound(te_string *dst, const te_vec *vec);

/*@ requires te_fc_string(dst) && \valid_read(kv);
    assigns dst->ptr, dst->size, dst->len;
    ensures te_fc_compound_kept(\old(dst->ptr), dst);
    ensures dst->ptr != \null ==>
      \valid_read(dst->ptr + (0 .. dst->len)); */
extern void te_kvpair2compound(te_string *dst, const te_kvpair_h *kv);

/* How many elements there are is not promised */
/*@ requires \valid(dst) && te_fc_string(compound);
    requires dst->element_size == sizeof(char *);
    assigns dst->data.ptr, dst->data.size, dst->data.len; */
extern void te_compound2vec(te_vec *dst, const te_string *compound);

/*@ requires \valid(dst) && te_fc_string(compound);
    assigns *dst; */
extern void te_compound2kvpair(te_kvpair_h *dst, const te_string *compound);

/*@ requires te_fc_json_live(ctx) && te_fc_string(compound);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_add_compound(te_json_ctx_t *ctx,
                                 const te_string *compound);

/*@ requires \valid(dst) && te_fc_str(outer_key);
    requires inner_key == \null || te_fc_str(inner_key);
    requires val_fmt == \null || te_fc_str(val_fmt);
    assigns *dst; */
extern void te_fc_kvpair_set_compound(te_kvpair_h *dst,
                                      const char *outer_key,
                                      const char *inner_key,
                                      te_compound_mod_op mod_op,
                                      const char *val_fmt);
#define te_kvpair_set_compound(dst_, outer_, inner_, mod_op_, fmt_, args_...) \
    te_fc_kvpair_set_compound(dst_, outer_, inner_, mod_op_, fmt_)

/*@ requires te_fc_string(dst) && te_fc_str(stem);
    requires key == \null || te_fc_str(key);
    assigns dst->ptr, dst->size, dst->len;
    ensures te_fc_string_set(dst); */
extern void te_compound_build_name(te_string *dst, const char *stem,
                                   const char *key, size_t idx);

/* How many elements the function is called for, or a failure */
/*@ requires src == \null || te_fc_str(src);
    requires stem == \null || te_fc_str(stem);
    requires key == \null || te_fc_str(key);
    requires \valid(total);
    assigns *total;
    ensures 0 <= *total < INT_MAX; */
extern te_errno te_fc_compound_total(const char *src, const char *stem,
                                     const char *key, int *total);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *te_fc_compound_str(void);

/*@ assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_fc_compound_key(void);

/*@ assigns \nothing;
    ensures \result < SIZE_MAX; */
extern size_t te_fc_compound_idx(void);

/* The function is called here for every element, see tapi_cache_find() */
#define te_fc_compound_foreach(src_, stem_, key_, cb_func_, user_) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ =                                        \
            te_fc_compound_total(src_, stem_, key_, &te_fc_total_); \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_calls_++;                                         \
            te_fc_rc_ = cb_func_(te_fc_compound_key(),              \
                                 te_fc_compound_idx(),              \
                                 te_fc_compound_str(),              \
                                 te_fc_calls_ < te_fc_total_,       \
                                 user_);                            \
        }                                                           \
        te_fc_rc_;                                                  \
    })

#define te_compound_iterate(src_, cb_func_, user_) \
    te_fc_compound_foreach((src_)->ptr, NULL, NULL, cb_func_, user_)

#define te_compound_iterate_str(src_, cb_func_, user_) \
    te_fc_compound_foreach(src_, NULL, NULL, cb_func_, user_)

#define te_compound_dereference(src_, stem_, key_, cb_func_, user_) \
    te_fc_compound_foreach((src_)->ptr, stem_, key_, cb_func_, user_)

#define te_compound_dereference_str(src_, stem_, key_, cb_func_, user_) \
    te_fc_compound_foreach(src_, stem_, key_, cb_func_, user_)

#endif /* !__TE_FC_TE_COMPOUND_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: key-value pairs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_KVPAIR_H__
#define __TE_FC_TE_KVPAIR_H__

#include_next "te_kvpair.h"

#include <te_framac.h>
#include <te_string.h>
#include <te_vector.h>

/*
 * What is in the list is not modelled: a value from it may be any string
 * or NULL.
 */

/*@ requires \valid(head);
    assigns *head; */
extern void te_kvpair_init(te_kvpair_h *head);

/*@ requires \valid(head);
    assigns *head; */
extern void te_kvpair_fini(te_kvpair_h *head);

/*@ requires \valid(head);
    requires te_fc_str(key);
    requires fmt_not_null: te_fc_str(value_fmt);
    assigns *head; */
extern te_errno te_kvpair_add(te_kvpair_h *head, const char *key,
                              const char *value_fmt, ...);

/*@ requires \valid(head);
    requires te_fc_str(key);
    requires fmt_not_null: te_fc_str(value_fmt);
    assigns *head; */
extern void te_kvpair_push(te_kvpair_h *head, const char *key,
                           const char *value_fmt, ...);

/*@ requires \valid_read(head);
    requires te_fc_str(key);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *te_kvpairs_get(const te_kvpair_h *head, const char *key);

/*@ requires \valid_read(head);
    assigns \nothing; */
extern unsigned int te_kvpairs_count(const te_kvpair_h *head,
                                     const char *key);

/*@ requires initialised: te_fc_string_init(str);
    requires \valid_read(head);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string(str); */
extern void te_kvpair_to_uri_query(const te_kvpair_h *head, te_string *str);

/** What te_kvpairs_has_kv() returned last */
extern bool te_fc_kv_has;
/** What te_kvpairs_is_submap() returned last */
extern bool te_fc_kv_submap;

/*@ requires \valid(head);
    requires te_fc_str(key);
    assigns *head;
    ensures \result >= 0; */
extern te_errno te_kvpairs_del(te_kvpair_h *head, const char *key);

/*@ requires \valid(head);
    requires te_fc_str(key);
    assigns *head;
    ensures \result >= 0; */
extern te_errno te_kvpairs_del_all(te_kvpair_h *head, const char *key);

/* The callback is not called: give it a contract of its own */
/*@ requires \valid(head);
    requires te_fc_str(key);
    assigns *head; */
extern void te_kvpair_update(te_kvpair_h *head, const char *key,
                             te_kvpair_update_fn *callback, void *user);

/*@ requires \valid(dest) && \valid_read(src);
    assigns *dest; */
extern void te_kvpairs_copy(te_kvpair_h *dest, const te_kvpair_h *src);

/*@ requires \valid(dest) && \valid_read(src);
    requires te_fc_str(key);
    assigns *dest; */
extern void te_kvpairs_copy_key(te_kvpair_h *dest, const te_kvpair_h *src,
                                const char *key);

/*@ requires \valid_read(head);
    requires te_fc_str(key);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *te_kvpairs_get_nth(const te_kvpair_h *head,
                                      const char *key, unsigned int index);

/*@ requires \valid_read(head);
    requires te_fc_str(key);
    requires \valid(result);
    requires result->element_size == sizeof(char *);
    assigns result->data.ptr, result->data.size, result->data.len;
    ensures \result >= 0; */
extern te_errno te_kvpairs_get_all(const te_kvpair_h *head, const char *key,
                                   te_vec *result);

/*@ requires \valid_read(head);
    requires te_fc_str(key);
    requires value == \null || te_fc_str(value);
    assigns te_fc_kv_has;
    ensures \result == te_fc_kv_has; */
extern bool te_kvpairs_has_kv(const te_kvpair_h *head, const char *key,
                              const char *value);

/*@ requires \valid_read(submap) && \valid_read(supermap);
    assigns te_fc_kv_submap;
    ensures \result == te_fc_kv_submap; */
extern bool te_kvpairs_is_submap(const te_kvpair_h *submap,
                                 const te_kvpair_h *supermap);

/*@ requires \valid_read(head);
    requires initialised: te_fc_string_init(str);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string(str);
    ensures \result >= 0; */
extern te_errno te_kvpair_to_str(const te_kvpair_h *head, te_string *str);

/* How many pairs there are, or a failure */
/*@ requires \valid_read(head);
    requires key == \null || te_fc_str(key);
    requires \valid(total);
    assigns *total;
    ensures 0 <= *total < INT_MAX; */
extern te_errno te_fc_kvpairs_total(const te_kvpair_h *head, const char *key,
                                    int *total);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_fc_kv_str(void);

/* The function is called here for every pair, see tapi_cache_find() */
#define te_kvpairs_foreach(head_, cb_func_, key_, user_) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ =                                        \
            te_fc_kvpairs_total(head_, key_, &te_fc_total_);        \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = cb_func_(te_fc_kv_str(), te_fc_kv_str(),    \
                                 user_);                            \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_ == TE_EOK ? 0 : te_fc_rc_;                        \
    })

#endif /* !__TE_FC_TE_KVPAIR_H__ */

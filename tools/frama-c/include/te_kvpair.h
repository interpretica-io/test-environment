/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: key-value pairs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_KVPAIR_H__
#define __TE_FC_TE_KVPAIR_H__

#include_next "te_kvpair.h"

#include "te_framac.h"
#include "te_string.h"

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

#endif /* !__TE_FC_TE_KVPAIR_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: JSON
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_JSON_H__
#define __TE_FC_TE_JSON_H__

#include <te_framac.h>
#include <te_string.h>
#include <te_kvpair.h>
#include <te_enum.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>

/*
 * WP does not support unions. Only the field told by te_json_ctx_t::out_type
 * is ever used, so the union of outputs may be a structure.
 *
 * Variadic functions are given other names: WP does not use contracts of
 * them.
 */
#define union struct
#include_next "te_json.h"
#undef union

/*
 * It is said to be changed when JSON is not put into a string. So contracts
 * do without conditional ranges, which are too hard for provers.
 */
extern te_string te_fc_json_nowhere;

/** The string where JSON is put */
#define te_fc_json_dest(ctx_) \
    ((ctx_)->out_type == TE_JSON_OUT_STR ? \
     (ctx_)->out_loc.dest_str : &te_fc_json_nowhere)

/** A context which can be used */
#define te_fc_json_live(ctx_) \
    (\valid(ctx_) && \
     ((ctx_)->out_type == TE_JSON_OUT_STR ==> \
      te_fc_string((ctx_)->out_loc.dest_str)) && \
     \separated((ctx_), te_fc_json_dest(ctx_)))

/** Where JSON is put never changes, this is a hint for provers */
#define te_fc_json_same_dest(ctx_) \
    ((ctx_)->out_type == \old((ctx_)->out_type) && \
     (ctx_)->out_loc.dest_str == \old((ctx_)->out_loc.dest_str))

/** What is changed when something is put into a context */
#define te_fc_json_assigns(ctx_) \
    (ctx_)->nesting[0 .. TE_JSON_MAX_NEST - 1], (ctx_)->current_level, \
    te_fc_json_dest(ctx_)->ptr, te_fc_json_dest(ctx_)->size, \
    te_fc_json_dest(ctx_)->len

/**
 * The same for a loop. What a loop assigns is found out after it, so where
 * the string is has to be told for sure.
 */
#define te_fc_json_loop_assigns(ctx_) \
    (ctx_)->nesting[0 .. TE_JSON_MAX_NEST - 1], (ctx_)->current_level, \
    \at(te_fc_json_dest(ctx_), Pre)->ptr, \
    \at(te_fc_json_dest(ctx_), Pre)->size, \
    \at(te_fc_json_dest(ctx_), Pre)->len

/** Something was put into the string */
#define te_fc_json_set(ctx_) \
    ((ctx_)->out_type == TE_JSON_OUT_STR ==> \
     te_fc_string_set((ctx_)->out_loc.dest_str))

/*
 * That the level of nesting is right is not promised, since there is a test
 * of it. A string which is there is never thrown away.
 */

/*@ requires te_fc_json_live(ctx);
    requires te_fc_str(fmt);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_fc_json_add_string(te_json_ctx_t *ctx,
                                  const char *fmt);
#define te_json_add_string(ctx_, fmt_, args_...) \
    te_fc_json_add_string(ctx_, fmt_)

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_start_string(te_json_ctx_t *ctx);

/*@ requires te_fc_json_live(ctx);
    requires te_fc_str(fmt);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures \old(te_fc_json_set(ctx)) ==> te_fc_json_set(ctx); */
extern void te_fc_json_append_string(te_json_ctx_t *ctx,
                                     const char *fmt);
#define te_json_append_string(ctx_, fmt_, args_...) \
    te_fc_json_append_string(ctx_, fmt_)

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures \old(te_fc_json_set(ctx)) ==> te_fc_json_set(ctx); */
extern void te_json_start_raw(te_json_ctx_t *ctx);

/*@ requires te_fc_json_live(ctx);
    requires te_fc_str(value);
    requires len == 0 || \valid_read(value + (0 .. len - 1));
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures \old(te_fc_json_set(ctx)) ==> te_fc_json_set(ctx); */
extern void te_json_append_raw(te_json_ctx_t *ctx,
                               const char *value,
                               size_t len);

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_start_array(te_json_ctx_t *ctx);

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_start_object(te_json_ctx_t *ctx);

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures kept: \old(ctx->out_loc.dest_str->ptr) != \null ==>
      te_fc_json_set(ctx); */
extern void te_json_end(te_json_ctx_t *ctx);

/*@ requires te_fc_json_live(ctx);
    requires te_fc_str(key);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_add_key(te_json_ctx_t *ctx,
                            const char *key);

/* What is in the array is not checked */
/*@ requires te_fc_json_live(ctx);
    requires n_strs == 0 || strs != \null;
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_add_array_str(te_json_ctx_t *ctx,
                                  bool skip_null,
                                  size_t n_strs,
                                  const char *strs[n_strs]);

/*@ requires te_fc_json_live(ctx);
    requires \valid_read(head);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_json_add_kvpair(te_json_ctx_t *ctx,
                               const te_kvpair_h *head);

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_fc_json_add_integer(te_json_ctx_t *ctx,
                                   intmax_t val);
#define te_json_add_integer(args_...) te_fc_json_add_integer(args_)

/*@ requires te_fc_json_live(ctx);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures te_fc_json_set(ctx); */
extern void te_fc_json_add_float(te_json_ctx_t *ctx,
                                 double val,
                                 int precision);
#define te_json_add_float(args_...) te_fc_json_add_float(args_)

/*@ requires te_fc_json_live(ctx);
    requires te_fc_str(key);
    requires val == \null || te_fc_str(val);
    assigns te_fc_json_assigns(ctx);
    ensures te_fc_json_live(ctx);
    ensures te_fc_json_same_dest(ctx);
    ensures \old(te_fc_json_set(ctx)) ==> te_fc_json_set(ctx); */
extern void te_fc_json_add_key_str(te_json_ctx_t *ctx,
                                   const char *key,
                                   const char *val);
#define te_json_add_key_str(args_...) te_fc_json_add_key_str(args_)

#endif /* !__TE_FC_TE_JSON_H__ */

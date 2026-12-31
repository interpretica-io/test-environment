/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: trees
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_TREE_H__
#define __TE_FC_TE_TREE_H__

#include_next "te_tree.h"

#include "te_framac.h"
#include "te_kvpair.h"

/*
 * What is in a tree is not modelled: any attribute has any value, and there
 * is any number of nodes. So functions which change a tree change nothing
 * that a test could see here. It is not checked that trees are freed.
 */
struct te_tree {
    int te_fc_state;
};

/*@ assigns \nothing;
    ensures \valid(\result); */
extern te_tree *te_tree_alloc(void);

/*@ requires tree == \null || \valid(tree);
    assigns \nothing; */
extern void te_tree_free(te_tree *tree);

/*@ requires \valid(tree);
    requires \valid_read(attrs);
    assigns \nothing; */
extern te_errno te_tree_add_attrs(te_tree *tree, const te_kvpair_h *attrs);

/*@ requires \valid(tree);
    requires \valid_read(kvpair);
    assigns \nothing; */
extern void te_tree_add_kvpair_children(te_tree *tree,
                                        const te_kvpair_h *kvpair);

/*@ requires \valid_read(tree);
    requires te_fc_str(attr);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern const char *te_tree_get_attr(const te_tree *tree, const char *attr);

/*@ requires \valid_read(tree);
    assigns \nothing;
    ensures \result == \null || \valid_read(\result); */
extern const te_kvpair_h *te_tree_attrs(const te_tree *tree);

/*@ requires \valid_read(tree);
    assigns \nothing; */
extern unsigned int te_tree_level(const te_tree *tree);

/*@ requires \valid_read(tree);
    requires te_fc_str(attr);
    requires value == \null || te_fc_str(value);
    assigns \nothing;
    ensures \result == \null || \valid_read(\result); */
extern const te_tree *te_tree_child_by_attr(const te_tree *tree,
                                            const char *attr,
                                            const char *value);

/*@ requires \valid_read(tree);
    requires \valid_read(attrs);
    assigns \nothing;
    ensures \result == \null || \valid_read(\result); */
extern const te_tree *te_tree_child_by_attrs(const te_tree *tree,
                                             const te_kvpair_h *attrs);

/* How many nodes there are, or a failure */
/*@ requires \valid_read(tree);
    requires second_function_not_supported: only_first;
    requires \valid(total);
    assigns *total;
    ensures 0 <= *total < INT_MAX; */
extern te_errno te_fc_tree_total(const te_tree *tree, unsigned int minlevel,
                                 unsigned int maxlevel, bool only_first,
                                 int *total);

/*@ assigns \nothing;
    ensures \valid_read(\result); */
extern const te_tree *te_fc_tree_node(void);

/*
 * The function is called here for every node before its children, see
 * tapi_cache_find(). Only one function may be given, the second is NULL.
 */
#define te_tree_traverse(tree_, minlevel_, maxlevel_, pre_cb_, post_cb_, \
                         data_) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ = te_fc_tree_total(tree_, minlevel_,     \
                                              maxlevel_,            \
                                              (post_cb_) == NULL,   \
                                              &te_fc_total_);       \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = pre_cb_(te_fc_tree_node(), data_);          \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_ == TE_EOK ? 0 : te_fc_rc_;                        \
    })

/* It is NULL if arguments do not suit the type */
/*@ requires name == \null || te_fc_str(name);
    requires te_fc_str(type);
    assigns \nothing;
    ensures \result == \null || \valid(\result); */
extern te_tree *te_fc_tree_make_typed(const char *name, const char *type);

/*
 * WP does not see the contract of a function with variable arguments. They
 * are computed, but not checked against the type.
 */
#define te_tree_make_typed(name_, type_, ...) \
    ((void)(0, ## __VA_ARGS__), te_fc_tree_make_typed(name_, type_))

/*@ requires \valid(tree);
    requires te_fc_str(attr);
    requires fmt_not_null: te_fc_str(value_fmt);
    assigns \nothing; */
extern te_errno te_tree_add_attr(te_tree *tree, const char *attr,
                                 const char *value_fmt, ...);

/*@ requires \valid(tree) && \valid(child);
    assigns \nothing; */
extern void te_tree_add_child(te_tree *tree, te_tree *child);

/*@ requires \valid_read(tree);
    requires te_fc_str(attr);
    requires result == \null || \valid(result);
    assigns *result; */
extern te_errno te_tree_get_int_attr(const te_tree *tree, const char *attr,
                                   intmax_t *result);

/*@ requires \valid_read(tree);
    requires te_fc_str(attr);
    requires result == \null || \valid(result);
    assigns *result;
    ensures \result == 0 && result != \null ==> \is_finite(*result); */
extern te_errno te_tree_get_float_attr(const te_tree *tree, const char *attr,
                                   double *result);

/*@ requires \valid_read(tree);
    requires te_fc_str(attr);
    requires result == \null || \valid(result);
    assigns *result;
    ensures \result == 0 && result != \null ==>
      *result == 0 || *result == 1; */
extern te_errno te_tree_get_bool_attr(const te_tree *tree, const char *attr,
                                   bool *result);

/*@ requires \valid_read(tree);
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_tree_get_type(const te_tree *tree);

/*@ requires \valid_read(tree);
    assigns \nothing; */
extern unsigned int te_tree_count_children(const te_tree *tree);

/*@ requires \valid_read(tree);
    assigns \nothing;
    ensures \result == \null || \valid_read(\result); */
extern const te_tree *te_tree_first_child(const te_tree *tree);

/*@ requires \valid_read(tree);
    requires bad == \null || \valid(bad);
    assigns *bad;
    ensures \result == 0 || \result == 1;
    ensures \result != 0 && bad != \null ==> *bad == \old(*bad); */
extern bool te_tree_validate_types(const te_tree *tree, bool allow_unknown,
                                   const te_tree **bad);

#endif /* !__TE_FC_TE_TREE_H__ */

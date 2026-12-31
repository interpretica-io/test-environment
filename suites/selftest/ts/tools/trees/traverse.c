/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_tree.h build and traversal functions.
 *
 * Testing tree building and traversal routines.
 */

/** @page tools_trees_traverse te_tree.h test
 *
 * @objective Testing tree building and traversal correctness.
 *
 * Test the correctness of tree build and traversal functions.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/trees/traverse"

#include "te_config.h"

#include "tapi_test.h"
#include "te_tree.h"

#include "te_str.h"
#include "te_string.h"

#define SEQNO_ATTR "seqno"
#define LEAFNO_ATTR "leafno"
#define LEVEL_ATTR "level"
#define ISLEAF_ATTR "isleaf"
#define POSITION_ATTR "position"
#define N_CHILDREN_ATTR "n_children"

typedef struct build_tree_state {
    unsigned int n_nodes;
    unsigned int n_leaves;
} build_tree_state;

/* What functions called for nodes change, for proofs only */
#define TE_FC_CB_ASSIGNS te_fc_jump
#define TE_FC_CB_INVARIANT (0 == 0)

/*@ requires 0 < max_depth <= INT_MAX && 0 < max_branching <= INT_MAX;
    requires \valid(state);
    decreases max_depth;
    assigns *state, te_fc_jump;
    ensures \valid(\result); */
static te_tree *
build_random_tree(unsigned int level, unsigned int max_depth,
                  unsigned int max_branching, build_tree_state *state)
{
    te_tree *newt = te_tree_alloc();
    unsigned int new_depth;

    assert(max_depth > 0);
    assert(max_branching > 0);

    CHECK_RC(te_tree_add_attr(newt, LEVEL_ATTR, "%u", level));
    CHECK_RC(te_tree_add_attr(newt, SEQNO_ATTR, "%u", state->n_nodes++));

    new_depth = rand_range(0, max_depth - 1);
    if (new_depth == 0)
    {
        CHECK_RC(te_tree_add_attr(newt, ISLEAF_ATTR, "true"));
        CHECK_RC(te_tree_add_attr(newt, LEAFNO_ATTR, "%u", state->n_leaves++));
    }
    else
    {
        unsigned int n_branches = rand_range(1, max_branching);
        unsigned int pos;

        CHECK_RC(te_tree_add_attr(newt, N_CHILDREN_ATTR, "%u", n_branches));
        /*@ loop invariant 0 <= pos <= n_branches;
            loop assigns pos, *state, te_fc_jump;
            loop variant n_branches - pos; */
        for (pos = 0; pos < n_branches; pos++)
        {
            te_tree *child = build_random_tree(level + 1, new_depth,
                                               max_branching, state);

            CHECK_RC(te_tree_add_attr(child, POSITION_ATTR, "%u", pos));
            te_tree_add_child(newt, child);
        }
    }

    return newt;
}

/*@ requires \valid_read(tree) && \valid_read((te_tree *)data);
    assigns te_fc_jump;
    ensures \result == 0; */
static te_errno
check_tree_integrity(const te_tree *tree, void *data)
{
    const te_tree *root = data;
    unsigned int n_children;
    intmax_t stored_n_children;
    unsigned int level;
    intmax_t stored_level;
    unsigned int i;
    const te_tree *node;
    bool has;

    node = te_tree_root(tree);
    if (node != root)
    {
        /*@ assert defect: node != root; */
        TEST_VERDICT("Incorrect tree root");
    }
    if (tree == root)
    {
        node = te_tree_parent(tree);
        if (node != NULL)
        {
            /*@ assert defect: node != \null; */
            TEST_VERDICT("Root has parent");
        }
        has = te_tree_has_attr(tree, POSITION_ATTR, NULL);
        if (has)
        {
            /*@ assert defect: has; */
            TEST_VERDICT("Root has position attribute");
        }
    }
    else
    {
        unsigned int pos = te_tree_position(tree);
        intmax_t stored_pos;

        node = te_tree_parent(tree);
        if (node == NULL)
        {
            /*@ assert defect: node == \null; */
            TEST_VERDICT("Lower node has no parent");
        }

        CHECK_RC(te_tree_get_int_attr(tree, POSITION_ATTR, &stored_pos));
        if (stored_pos != (intmax_t)pos)
        {
            /*@ assert defect: stored_pos != (intmax_t)pos; */
            TEST_VERDICT("Stored and calculated positions differ: %jd vs %u",
                         stored_pos, pos);
        }
        /*@ assert objective_position: stored_pos == pos; */

        if (pos == 0)
        {
            node = te_tree_prev(tree);
            if (node != NULL)
            {
                /*@ assert defect: node != \null; */
                TEST_VERDICT("First child has previous sibling");
            }
        }
        else
        {
            node = te_tree_prev(tree);
            if (node == NULL)
            {
                /*@ assert defect: node == \null; */
                TEST_VERDICT("Non-first child has no previous sibling");
            }
        }
    }

    level = te_tree_level(tree);
    CHECK_RC(te_tree_get_int_attr(tree, LEVEL_ATTR, &stored_level));
    if (stored_level != (intmax_t)level)
    {
        /*@ assert defect: stored_level != (intmax_t)level; */
        TEST_VERDICT("Stored and calculated levels differ: %jd vs %u",
                     stored_level, level);
    }
    /*@ assert objective_level: stored_level == level; */

    n_children = te_tree_count_children(tree);

    if (n_children == 0)
    {
        has = te_tree_has_attr(tree, N_CHILDREN_ATTR, NULL);
        if (has)
        {
            /*@ assert defect: has; */
            TEST_VERDICT("Leaf has stored number of children");
        }
        has = te_tree_has_attr(tree, ISLEAF_ATTR, "true");
        if (!has)
        {
            /*@ assert defect: !has; */
            TEST_VERDICT("Leaf has no isleaf attribute");
        }
        node = te_tree_first_child(tree);
        if (node != NULL)
        {
            /*@ assert defect: node != \null; */
            TEST_VERDICT("Leaf has a child");
        }
        /*@ assert objective_leaf: has && node == \null; */
    }
    else
    {
        CHECK_NOT_NULL(te_tree_first_child(tree));
        CHECK_NOT_NULL(te_tree_last_child(tree));

        has = te_tree_has_attr(tree, ISLEAF_ATTR, NULL);
        if (has)
        {
            /*@ assert defect: has; */
            TEST_VERDICT("Non-leaf has isleaf attribute");
        }

        CHECK_RC(te_tree_get_int_attr(tree, N_CHILDREN_ATTR,
                                      &stored_n_children));

        if (stored_n_children != (intmax_t)n_children)
        {
            /*@ assert defect: stored_n_children != (intmax_t)n_children; */
            TEST_VERDICT("Stored and calculated number of children differ: "
                         "%jd vs %u", stored_n_children, n_children);
        }
        /*@ assert objective_children: stored_n_children == n_children; */

        /*@ loop invariant 0 <= i <= n_children;
            loop assigns i, te_fc_jump;
            loop variant n_children - i; */
        for (i = 0; i < n_children; i++)
        {
            char n[16];
            const te_tree *child, *child0;
            TE_SPRINTF(n, "%u", i);
            CHECK_NOT_NULL(child = te_tree_nth_child(tree, i));
            CHECK_NOT_NULL(child0 = te_tree_child_by_attr(tree,
                                                          POSITION_ATTR, n));

            if (child0 != child)
            {
                /*@ assert defect: child0 != child; */
                TEST_VERDICT("Inconsistency between index and "
                             "by-attribute lookup:");
            }
            /*@ assert objective_child: child0 == child; */
        }
        node = te_tree_nth_child(tree, n_children);
        if (node != NULL)
        {
            /*@ assert defect: node != \null; */
            TEST_VERDICT("Unexpected child returned by index lookup");
        }
    }

    return 0;
}

/*@ requires \valid_read(src) && \valid(dest);
    assigns *dest;
    ensures \result == 0; */
static te_errno
copy_seqno(const te_kvpair_h *src, te_kvpair_h *dest, void *data)
{
    UNUSED(data);
    te_kvpairs_copy_key(dest, src, SEQNO_ATTR);

    return 0;
}

/*@ requires \valid_read(tree) && \valid((intmax_t *)data);
    requires 0 <= *(intmax_t *)data <= INT_MAX;
    assigns *(intmax_t *)data, te_fc_jump;
    ensures \result == 0 &&
      *(intmax_t *)data == \old(*(intmax_t *)data) + 1; */
static te_errno
check_tree_copy(const te_tree *tree, void *data)
{
    intmax_t *exp_seqno = data;
    intmax_t stored_seqno;
    const te_kvpair_h *attrs;
    unsigned int n_attrs;

    CHECK_RC(te_tree_get_int_attr(tree, SEQNO_ATTR, &stored_seqno));

    if (stored_seqno != *exp_seqno)
    {
        /*@ assert defect: stored_seqno != *exp_seqno; */
        TEST_VERDICT("Sequence number improperly copied: %jd vs %jd",
                     *exp_seqno, stored_seqno);
    }

    CHECK_NOT_NULL(attrs = te_tree_attrs(tree));
    n_attrs = te_kvpairs_count(attrs, NULL);
    if (n_attrs != 1)
    {
        /*@ assert defect: n_attrs != 1; */
        TEST_VERDICT("Too many attributes copied");
    }
    /*@ assert objective_copy: stored_seqno == *exp_seqno && n_attrs == 1; */

    (*exp_seqno)++;

    return 0;
}

/*@ requires \valid_read(tree) && \valid_read((unsigned int *)data);
    assigns te_fc_jump;
    ensures \result == 0; */
static te_errno
check_max_depth(const te_tree *tree, void *data)
{
    unsigned int max_level = *(unsigned int *)data;
    unsigned int level = te_tree_level(tree);

    if (level > max_level)
    {
        /*@ assert defect: level > max_level; */
        TEST_VERDICT("Max level limitation was ignored");
    }
    /*@ assert objective_max: level <= max_level; */

    return 0;
}

/*@ requires \valid_read(tree) && \valid_read((unsigned int *)data);
    assigns te_fc_jump;
    ensures \result == 0; */
static te_errno
check_min_depth(const te_tree *tree, void *data)
{
    unsigned int min_level = *(unsigned int *)data;
    unsigned int level = te_tree_level(tree);

    if (level < min_level)
    {
        /*@ assert defect: level < min_level; */
        TEST_VERDICT("Min level limitation was ignored");
    }
    /*@ assert objective_min: level >= min_level; */

    return 0;
}

/*@ requires \valid_read(tree) && \valid_read((unsigned int *)data);
    assigns te_fc_jump;
    ensures \result == 0 || \result == TE_ESKIP; */
static te_errno
check_block_descend(const te_tree *tree, void *data)
{
    unsigned int max_level = *(unsigned int *)data;
    unsigned int level = te_tree_level(tree);

    if (level > max_level)
    {
        /*@ assert defect: level > max_level; */
        TEST_VERDICT("Descending was not blocked");
    }
    /*@ assert objective_block: level <= max_level; */

    return level == max_level ? TE_ESKIP : 0;
}

/*@ requires \valid_read(tree) && \valid((unsigned int *)data);
    assigns *(unsigned int *)data, te_fc_jump;
    ensures \result == 0; */
static te_errno
check_children_traverse(const te_tree *tree, void *data)
{
    unsigned int *count = data;
    unsigned int level = te_tree_level(tree);

    if (level != 1)
    {
        /*@ assert defect: level != 1; */
        TEST_VERDICT("Non-children traversed");
    }

    (*count)++;

    return 0;
}

/*@ requires \valid_read(tree) && \valid_read((unsigned int *)data);
    assigns te_fc_jump;
    ensures \result == 0 || \result == TE_EOK; */
static te_errno
check_stop(const te_tree *tree, void *data)
{
    unsigned int max_seqno = *(unsigned int *)data;
    intmax_t this_seqno;

    CHECK_RC(te_tree_get_int_attr(tree, SEQNO_ATTR, &this_seqno));

    if (this_seqno > (intmax_t)max_seqno)
    {
        /*@ assert defect: this_seqno > (intmax_t)max_seqno; */
        TEST_VERDICT("Traversal was not stopped");
    }
    /*@ assert objective_stop: this_seqno <= max_seqno; */

    return this_seqno == (intmax_t)max_seqno ? TE_EOK : 0;
}

/*@ requires \valid(tree);
    assigns te_fc_jump; */
static void
check_integrity(te_tree *tree)
{
    CHECK_RC(te_tree_traverse(tree, 0, UINT_MAX, check_tree_integrity, NULL,
                              tree));
}

/*@ requires \valid(tree) && 0 < max_depth <= INT_MAX;
    requires 0 < max_branching <= 1000;
    assigns te_fc_jump; */
static void
check_limits(te_tree *tree, unsigned int max_depth, unsigned int max_branching)
{
    unsigned int limit;

    limit = rand_range(0, max_depth);
    CHECK_RC(te_tree_traverse(tree, 0, limit,
                              check_max_depth, check_max_depth, &limit));
    limit = rand_range(0, max_depth);
    CHECK_RC(te_tree_traverse(tree, limit, UINT_MAX,
                              check_min_depth, check_min_depth, &limit));
    limit = rand_range(0, max_depth);
    CHECK_RC(te_tree_traverse(tree, 0, UINT_MAX,
                              check_block_descend, check_max_depth, &limit));
    limit = rand_range(0, max_branching * max_branching);
    CHECK_RC(te_tree_traverse(tree, 0, UINT_MAX, check_stop, NULL, &limit));
}

#undef TE_FC_CB_ASSIGNS
#define TE_FC_CB_ASSIGNS count, te_fc_jump

/*@ requires \valid(tree);
    assigns te_fc_jump; */
static void
check_children(te_tree *tree)
{
    unsigned int count = 0;
    unsigned int n_children = te_tree_count_children(tree);

    CHECK_RC(te_tree_traverse(tree, 1, 1, check_children_traverse,
                              check_children_traverse, &count));
    /*
     * Multiple by two because check_children_traverse was called both
     * as a pre-callback and as a post-callback.
     */
    if (count != n_children * 2)
    {
        /*@ assert defect: count != n_children * 2; */
        TEST_VERDICT("Not all children of the root have been traversed");
    }
    /*@ assert objective_all: count == (unsigned int)(n_children * 2); */
}

/*@ requires \valid(tree);
    assigns te_fc_tree_left, te_fc_jump; */
static void
check_order(const te_tree *tree)
{
    const te_tree *iter;
    const te_tree *prev_iter = NULL;
    const te_tree *node;
    intmax_t exp_no = 0;
    intmax_t actual_no;

    /*@ loop invariant iter == \null || \valid_read(iter);
        loop invariant 0 <= exp_no <= UINT_MAX + 1;
        loop invariant iter != \null ==>
          exp_no + te_fc_tree_left <= UINT_MAX;
        loop assigns iter, prev_iter, node, exp_no, actual_no,
                     te_fc_tree_left, te_fc_jump;
        loop variant iter == \null ? 0 : te_fc_tree_left + 1; */
    for (iter = tree; iter != NULL;
         prev_iter = iter, iter = te_tree_right(iter), exp_no++)
    {
        CHECK_RC(te_tree_get_int_attr(iter, SEQNO_ATTR, &actual_no));
        if (actual_no != exp_no)
        {
            /*@ assert defect: actual_no != exp_no; */
            TEST_VERDICT("Unexpected sequence number: %jd != %jd",
                         exp_no, actual_no);
        }
        node = te_tree_left(iter);
        if (node != prev_iter)
        {
            /*@ assert defect: node != prev_iter; */
            TEST_VERDICT("Invalid left neighbour");
        }
        /*@ assert objective_order: actual_no == exp_no && node == prev_iter; */
    }
    node = te_tree_rightmost_leaf(tree);
    if (node != prev_iter)
    {
        /*@ assert defect: node != prev_iter; */
        TEST_VERDICT("Invalid rightmost node");
    }
}

/*@ requires \valid(tree);
    assigns te_fc_tree_left, te_fc_jump; */
static void
check_leaves(const te_tree *tree)
{
    const te_tree *iter;
    const te_tree *prev_iter = NULL;
    const te_tree *node;
    intmax_t exp_no = 0;
    intmax_t actual_no;
    bool is_leaf;

    /*@ loop invariant iter == \null || \valid_read(iter);
        loop invariant 0 <= exp_no <= UINT_MAX + 1;
        loop invariant iter != \null ==>
          exp_no + te_fc_tree_left <= UINT_MAX;
        loop assigns iter, prev_iter, node, exp_no, actual_no,
                     te_fc_tree_left, te_fc_jump, is_leaf;
        loop variant iter == \null ? 0 : te_fc_tree_left + 1; */
    for (iter = te_tree_leftmost_leaf(tree); iter != NULL;
         prev_iter = iter, iter = te_tree_right_leaf(iter), exp_no++)
    {
        CHECK_RC(te_tree_get_int_attr(iter, LEAFNO_ATTR, &actual_no));
        if (actual_no != exp_no)
        {
            /*@ assert defect: actual_no != exp_no; */
            TEST_VERDICT("Unexpected leaf sequence number: %jd != %jd",
                         exp_no, actual_no);
        }
        node = te_tree_left_leaf(iter);
        if (node != prev_iter)
        {
            /*@ assert defect: node != prev_iter; */
            TEST_VERDICT("Invalid left leaf");
        }
        is_leaf = te_tree_has_attr(iter, ISLEAF_ATTR, "true");
        if (!is_leaf)
        {
            /*@ assert defect: !is_leaf; */
            TEST_VERDICT("Leaf is not leaf");
        }
        /*@ assert objective_leaves: actual_no == exp_no &&
              node == prev_iter && is_leaf; */
    }
    node = te_tree_rightmost_leaf(tree);
    if (node != prev_iter)
    {
        /*@ assert defect: node != prev_iter; */
        TEST_VERDICT("Invalid rightmost node");
    }
}

#undef TE_FC_CB_ASSIGNS
#undef TE_FC_CB_INVARIANT
#define TE_FC_CB_ASSIGNS exp_no, te_fc_jump
#define TE_FC_CB_INVARIANT (0 <= exp_no <= te_fc_calls_)

/*@ requires \valid(tree);
    assigns te_fc_jump; */
static void
check_mapping(const te_tree *tree)
{
    te_tree *mapped;
    intmax_t exp_no = 0;

    CHECK_NOT_NULL(mapped = te_tree_map(tree, copy_seqno, NULL));
    CHECK_RC(te_tree_traverse(mapped, 0, UINT_MAX, check_tree_copy, NULL,
                              &exp_no));
    te_tree_free(mapped);
}

int
main(int argc, char **argv)
{
    unsigned int n_iterations;
    unsigned int max_depth;
    unsigned int max_branching;
    unsigned int i;

    TEST_START;
    TEST_GET_UINT_PARAM(n_iterations);
    TEST_GET_UINT_PARAM(max_depth);
    TEST_GET_UINT_PARAM(max_branching);

    /*@ admit params: 0 < max_depth <= INT_MAX &&
          0 < max_branching <= 1000; */

    TEST_STEP("Testing random trees");
    /*@ loop invariant 0 <= i <= n_iterations;
        loop assigns i, te_fc_tree_left, te_fc_jump;
        loop variant n_iterations - i; */
    for (i = 0; i < n_iterations; i++)
    {
        build_tree_state state = {0, 0};
        te_tree *tree = build_random_tree(0, max_depth, max_branching, &state);

        TEST_SUBSTEP("Check tree integrity");
        check_integrity(tree);

        TEST_SUBSTEP("Check limited traversal");
        check_limits(tree, max_depth, max_branching);
        check_children(tree);

        TEST_SUBSTEP("Check tree linear ordering");
        check_order(tree);

        TEST_SUBSTEP("Check tree leaf ordering");
        check_leaves(tree);

        TEST_SUBSTEP("Check tree mapping");
        check_mapping(tree);

        te_tree_free(tree);
    }

    /*@ assert objective: i == n_iterations; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

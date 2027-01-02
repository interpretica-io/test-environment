/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_tree.h typed values.
 *
 * Testing the typed values of trees.
 */

/** @page tools_trees_typed te_tree.h test
 *
 * @objective Testing the correctness of typed value handling.
 *
 * Test the correctness of typed value handlong
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/trees/typed"

#include "te_config.h"

#include "tapi_test.h"
#include "te_tree.h"

#include "te_bufs.h"

/* How many checks have been made, for proofs only */
//@ ghost int te_fc_checked;

/*@ requires te_fc_str(expected);
    requires actual == \null || te_fc_str(actual);
    requires te_fc_checked < 1000;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_string(const char *expected, const char *actual)
{
    if (actual == NULL)
    {
        /*@ assert defect: actual == \null; */
        TEST_VERDICT("Expected '%s', got NULL", expected);
    }

    if (strcmp(expected, actual) != 0)
    {
        /*@ assert defect: !te_fc_same_str(expected, actual); */
        TEST_VERDICT("Expected '%s', got '%s'", expected, actual);
    }
    /*@ assert objective_string: te_fc_same_str(expected, actual); */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid_read(tree);
    requires te_fc_checked < 1000;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_validate(const te_tree *tree)
{
    bool valid = te_tree_validate_types(tree, false, NULL);

    if (!valid)
    {
        /*@ assert defect: !valid; */
        TEST_VERDICT("The tree is expected to be valid, but it is not");
    }
    /*@ assert objective_valid: valid; */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid_read(tree) && exp_invalid != \null;
    requires te_fc_checked < 1000;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_invalid(const te_tree *tree, const te_tree *exp_invalid)
{
    const te_tree *invalid = NULL;
    bool valid = te_tree_validate_types(tree, false, &invalid);

    if (valid)
    {
        /*@ assert defect: valid; */
        TEST_VERDICT("The tree is expected to be invalid, but it validates");
    }

    if (invalid != exp_invalid)
    {
        /*@ assert defect: invalid != exp_invalid; */
        TEST_VERDICT("Unexpected invalid node found");
    }
    /*@ assert objective_invalid: !valid && invalid == exp_invalid; */
    //@ ghost te_fc_checked++;
}

/** Create a node with a string, the test fails if it cannot be done */
/*@ requires name == \null || te_fc_str(name);
    requires te_fc_str(value);
    assigns te_fc_jump;
    ensures \valid(\result); */
static te_tree *
make_string(const char *name, const char *value)
{
    te_tree *tree;

    CHECK_NOT_NULL(tree = te_tree_make_typed(name, TE_TREE_ATTR_TYPE_STRING,
                                             value));
    return tree;
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 11; */
static void
test_scalars_1(void)
{
    te_tree *tree;
    intmax_t intval;
    bool bval;

    TEST_SUBSTEP("Testing explicitly typed string");
    CHECK_NOT_NULL(tree = te_tree_make_typed("node", TE_TREE_ATTR_TYPE_STRING,
                                             "string"));
    check_string(TE_TREE_ATTR_TYPE_STRING, te_tree_get_type(tree));
    check_string("string", te_tree_get_attr(tree, TE_TREE_ATTR_VALUE));
    check_validate(tree);
    te_tree_free(tree);

    TEST_SUBSTEP("Testing integer");
    CHECK_NOT_NULL(tree = te_tree_make_typed("node", TE_TREE_ATTR_TYPE_INT,
                                             42));
    check_string(TE_TREE_ATTR_TYPE_INT, te_tree_get_type(tree));
    check_string("42", te_tree_get_attr(tree, TE_TREE_ATTR_VALUE));
    CHECK_RC(te_tree_get_int_attr(tree, TE_TREE_ATTR_VALUE, &intval));
    if (intval != 42)
    {
        /*@ assert defect: intval != 42; */
        TEST_VERDICT("Unexpected integral value: %jd", intval);
    }
    //@ ghost te_fc_checked++;
    check_validate(tree);
    te_tree_free(tree);

    TEST_SUBSTEP("Testing booleans");
    CHECK_NOT_NULL(tree = te_tree_make_typed("node", TE_TREE_ATTR_TYPE_BOOL,
                                             true));
    check_string(TE_TREE_ATTR_TYPE_BOOL, te_tree_get_type(tree));
    check_string("true", te_tree_get_attr(tree, TE_TREE_ATTR_VALUE));
    CHECK_RC(te_tree_get_bool_attr(tree, TE_TREE_ATTR_VALUE, &bval));
    if (!bval)
    {
        /*@ assert defect: !bval; */
        TEST_VERDICT("Boolean value is false but true is expected");
    }
    //@ ghost te_fc_checked++;
    check_validate(tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 8; */
static void
test_scalars_2(void)
{
    te_tree *tree;
    double fval;

    TEST_SUBSTEP("Testing floating-point values");
    CHECK_NOT_NULL(tree = te_tree_make_typed("node", TE_TREE_ATTR_TYPE_FLOAT,
                                             42.0));
    check_string(TE_TREE_ATTR_TYPE_FLOAT, te_tree_get_type(tree));
    check_string("42", te_tree_get_attr(tree, TE_TREE_ATTR_VALUE));
    CHECK_RC(te_tree_get_float_attr(tree, TE_TREE_ATTR_VALUE, &fval));
    if (fval != 42.0)
    {
        /*@ assert defect: fval != 42.0; */
        TEST_VERDICT("Unexpected integral value: %g", fval);
    }
    //@ ghost te_fc_checked++;
    check_validate(tree);
    te_tree_free(tree);

    TEST_SUBSTEP("Auto-detecting string nodes");
    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_VALUE, "string");
    check_string(TE_TREE_ATTR_TYPE_STRING, te_tree_get_type(tree));
    check_validate(tree);

    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_AUTO);
    check_string(TE_TREE_ATTR_TYPE_STRING, te_tree_get_type(tree));
    check_validate(tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
test_arrays_1(void)
{
    te_tree *tree;
    unsigned int count;

    TEST_SUBSTEP("Testing explicitly typed arrays");
    CHECK_NOT_NULL(tree = te_tree_make_typed("node", TE_TREE_ATTR_TYPE_ARRAY,
                                             make_string(NULL, "string1"),
                                             make_string(NULL, "string2"),
                                             NULL));
    check_string(TE_TREE_ATTR_TYPE_ARRAY, te_tree_get_type(tree));
    count = te_tree_count_children(tree);
    if (count != 2)
    {
        /*@ assert defect: count != 2; */
        TEST_VERDICT("Unexpected number of elements in an array");
    }
    //@ ghost te_fc_checked++;
    check_validate(tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 6; */
static void
test_arrays_2(void)
{
    te_tree *tree;

    TEST_SUBSTEP("Testing implicitly typed arrays");
    tree = te_tree_alloc();
    te_tree_add_child(tree, make_string(NULL, "string1"));
    check_string(TE_TREE_ATTR_TYPE_ARRAY, te_tree_get_type(tree));
    check_validate(tree);

    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_AUTO);
    check_string(TE_TREE_ATTR_TYPE_ARRAY, te_tree_get_type(tree));
    check_validate(tree);

    te_tree_free(tree);

    tree = te_tree_alloc();
    check_string(TE_TREE_ATTR_TYPE_ARRAY, te_tree_get_type(tree));
    check_validate(tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 4; */
static void
test_arrays_3(void)
{
    te_tree *tree;
    te_tree *annot;

    annot = te_tree_alloc();
    te_tree_add_attr(annot, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_ANNOTATION);
    te_tree_add_attr(annot, TE_TREE_ATTR_NAME, "annot1");
    tree = te_tree_alloc();
    te_tree_add_child(tree, annot);
    check_string(TE_TREE_ATTR_TYPE_ARRAY, te_tree_get_type(tree));
    check_validate(tree);
    te_tree_add_child(tree, make_string(NULL, "string1"));
    check_string(TE_TREE_ATTR_TYPE_ARRAY, te_tree_get_type(tree));
    check_validate(tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 8; */
static void
test_dicts(void)
{
    te_tree *tree;
    te_tree *annot;
    unsigned int count;
    const te_tree *child;
    bool found;

    TEST_SUBSTEP("Testing explicitly typed dictionaries");
    CHECK_NOT_NULL(tree = te_tree_make_typed("node", TE_TREE_ATTR_TYPE_DICT,
                                             "name1",
                                             make_string(NULL, "string1"),
                                             "name2",
                                             make_string(NULL, "string2"),
                                             NULL));
    check_string(TE_TREE_ATTR_TYPE_DICT, te_tree_get_type(tree));
    count = te_tree_count_children(tree);
    if (count != 2)
    {
        /*@ assert defect: count != 2; */
        TEST_VERDICT("Unexpected number of elements in an array");
    }
    //@ ghost te_fc_checked++;
    child = te_tree_child_by_attr(tree, TE_TREE_ATTR_NAME, "name1");
    found = child != NULL && child == te_tree_first_child(tree);
    if (!found)
    {
        /*@ assert defect: !found; */
        TEST_VERDICT("Unexpected child found by name");
    }
    //@ ghost te_fc_checked++;
    check_validate(tree);
    te_tree_free(tree);

    TEST_SUBSTEP("Testing implicitly typed dictionaries");
    tree = te_tree_alloc();
    te_tree_add_child(tree, make_string("name1", "string1"));
    check_string(TE_TREE_ATTR_TYPE_DICT, te_tree_get_type(tree));
    check_validate(tree);
    te_tree_free(tree);

    annot = te_tree_alloc();
    te_tree_add_attr(annot, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_ANNOTATION);
    tree = te_tree_alloc();
    te_tree_add_child(tree, annot);
    te_tree_add_child(tree, make_string("name1", "string1"));
    check_string(TE_TREE_ATTR_TYPE_DICT, te_tree_get_type(tree));
    check_validate(tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
test_unknown(void)
{
    te_tree *tree;
    bool found;

    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, "unsupported");
    check_string("unsupported", te_tree_get_type(tree));
    found = te_tree_validate_types(tree, false, NULL);
    if (found)
    {
        /*@ assert defect: found; */
        TEST_VERDICT("The tree with an unknown type should not validate");
    }
    //@ ghost te_fc_checked++;
    found = te_tree_validate_types(tree, true, NULL);
    if (!found)
    {
        /*@ assert defect: !found; */
        TEST_VERDICT("The tree with an unknown type should validate");
    }
    //@ ghost te_fc_checked++;
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
test_invalid_1(void)
{
    te_tree *tree;

    TEST_SUBSTEP("Null node with value");
    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_NULL);
    te_tree_add_attr(tree, TE_TREE_ATTR_VALUE, "value");
    check_invalid(tree, tree);
    te_tree_free(tree);

    TEST_SUBSTEP("String node with no value");
    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_STRING);
    check_invalid(tree, tree);
    te_tree_free(tree);

    TEST_SUBSTEP("Invalid integer node");
    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_INT);
    te_tree_add_attr(tree, TE_TREE_ATTR_VALUE, "value");
    check_invalid(tree, tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 3; */
static void
test_invalid_2(void)
{
    te_tree *tree;

    TEST_SUBSTEP("Invalid float node");
    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_FLOAT);
    te_tree_add_attr(tree, TE_TREE_ATTR_VALUE, "value");
    check_invalid(tree, tree);
    te_tree_free(tree);

    TEST_SUBSTEP("Invalid boolean node");
    tree = te_tree_alloc();
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_BOOL);
    te_tree_add_attr(tree, TE_TREE_ATTR_VALUE, "value");
    check_invalid(tree, tree);
    te_tree_free(tree);

    TEST_SUBSTEP("A mixture of named and unnamed nodes");
    tree = te_tree_alloc();
    te_tree_add_child(tree, make_string("name1", "value1"));
    te_tree_add_child(tree, make_string(NULL, "value2"));
    te_tree_add_attr(tree, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_ARRAY);
    check_invalid(tree, tree);
    te_tree_free(tree);
}

/*@ requires te_fc_checked < 500;
    assigns te_fc_checked, te_fc_jump;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 2; */
static void
test_invalid_3(void)
{
    te_tree *tree;
    te_tree *annot;
    te_tree *invalid;
    te_tree *valid;

    TEST_SUBSTEP("Invalid subnode");
    tree = te_tree_alloc();
    invalid = te_tree_alloc();
    te_tree_add_attr(invalid, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_INT);
    te_tree_add_attr(invalid, TE_TREE_ATTR_VALUE, "value");
    CHECK_NOT_NULL(valid = te_tree_make_typed(NULL, TE_TREE_ATTR_TYPE_INT,
                                              42));
    te_tree_add_child(tree, valid);
    te_tree_add_child(tree, invalid);
    check_invalid(tree, invalid);
    te_tree_free(tree);

    TEST_SUBSTEP("Invalid subnode in annotation");
    tree = te_tree_alloc();
    annot = te_tree_alloc();
    te_tree_add_attr(annot, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_ANNOTATION);
    invalid = te_tree_alloc();
    te_tree_add_attr(invalid, TE_TREE_ATTR_TYPE, TE_TREE_ATTR_TYPE_INT);
    te_tree_add_attr(invalid, TE_TREE_ATTR_VALUE, "value");
    te_tree_add_child(annot, invalid);
    te_tree_add_child(tree, annot);
    check_validate(tree);
    te_tree_free(tree);
}

int
main(int argc, char **argv)
{
    TEST_START;
    //@ ghost te_fc_checked = 0;

    TEST_STEP("Testing scalar values");
    test_scalars_1();
    test_scalars_2();

    TEST_STEP("Testing arrays");
    test_arrays_1();
    test_arrays_2();
    test_arrays_3();

    TEST_STEP("Testing dictionaries");
    test_dicts();

    TEST_STEP("Testing unknown types");
    test_unknown();

    TEST_STEP("Testing invalid values");
    test_invalid_1();
    test_invalid_2();
    test_invalid_3();

    /*@ assert objective: te_fc_checked == 51; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

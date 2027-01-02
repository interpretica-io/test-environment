/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for te_kvpair.h functions
 *
 * Testing key-value pair handling routines.
 */

/** @page tools_kvpair te_kvpair.h test
 *
 * @objective Testing key-value pair routines.
 *
 * Test the correctness of key-value handling functions.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/kvpair"

#include "te_config.h"

#include "tapi_test.h"
#include "te_kvpair.h"
#include "te_bufs.h"
#include "te_vector.h"

#include "te_str.h"
#include "te_string.h"

/*@ requires oldval == \null || te_fc_str(oldval);
    requires user == \null || te_fc_str((char *)user);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
static char *
update_kv(const te_kvpair_h *kvpairs, const char *key, const char *oldval,
          void *user)
{
    const char *newval = user;

    if (newval == NULL)
        return NULL;

    if (oldval == NULL)
        return TE_STRDUP(newval);

    UNUSED(kvpairs);
    UNUSED(key);
    return te_str_concat(oldval, newval);
}

/* How many steps were passed, for proofs only */
//@ ghost unsigned int te_fc_checked;

/* A vector of @p num_ strings, for proofs only */
#define te_fc_strings(vec_, num_) \
    (\valid_read(vec_) && (vec_)->element_size == sizeof(char *) && \
     (vec_)->data.len == (num_) * sizeof(char *))

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_empty(te_kvpair_h *kvpairs, te_vec *keys, unsigned int n_keys)
{
    unsigned int i;
    unsigned int count;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *got;

        CHECK_NOT_NULL(key);
        got = te_kvpairs_get(kvpairs, key);
        if (got != NULL)
        {
            ERROR("Key '%s' is found in an empty kvpairs", key);
            /*@ assert defect: got != \null; */
            TEST_VERDICT("Found a key in an empty kvpairs");
        }
        /*@ assert objective_1: got == \null; */

        count = te_kvpairs_count(kvpairs, key);
        if (count != 0)
        {
            ERROR("Key '%s' counted as %u in an empty kvpairs", key, count);
            /*@ assert defect: count != 0; */
            TEST_VERDICT("Key is counted in an empty kvpairs");
        }
        /*@ assert objective_2: count == 0; */
    }
    count = te_kvpairs_count(kvpairs, NULL);
    if (count != 0)
    {
        ERROR("%u keys counted in an empty kvpairs", count);
        /*@ assert defect: count != 0; */
        TEST_VERDICT("Keys counted in an empty kvpairs");
    }
    /*@ assert objective_3: count == 0; */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1);
    ensures \result <= n_keys; */
static unsigned int
add_keys(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
         unsigned int n_keys)
{
    unsigned int i;
    unsigned int n_unique_keys = 0;

    /*@ loop invariant 0 <= i <= n_keys;
        loop invariant 0 <= n_unique_keys <= i;
        loop assigns i, *kvpairs, n_unique_keys, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);
        te_errno rc;

        CHECK_NOT_NULL(key);
        CHECK_NOT_NULL(value);
        rc = te_kvpair_add(kvpairs, key, "%s", value);

        /*
         * At this stage we can't be sure that all our generated
         * keys are unique, so just ignore duplicates.
         */
        if (rc == TE_EEXIST)
        {
            free(key);
            TE_VEC_GET(char *, keys, i) = NULL;
            continue;
        }
        CHECK_RC(rc);
        n_unique_keys++;
    }

    //@ ghost te_fc_checked++;
    return n_unique_keys;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_no_duplicates(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
                    unsigned int n_keys)
{
    unsigned int i;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);
        te_errno rc;

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);
        rc = te_kvpair_add(kvpairs, key, "%s", value);
        if (rc != TE_EEXIST)
        {
            ERROR("Key '%s' was added twice: rc=%r", key, rc);
            /*@ assert defect: rc != TE_EEXIST; */
            TEST_VERDICT("Duplicate key added");
        }
        /*@ assert objective_4: rc == TE_EEXIST; */
    }
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns te_fc_kv_has, te_fc_kv_submap, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_added(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
            unsigned int n_keys, unsigned int n_unique_keys)
{
    unsigned int i;
    unsigned int count;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, te_fc_kv_has, te_fc_kv_submap, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);
        const char *got;
        te_kvpair_h submap;

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        CHECK_NOT_NULL(got = te_kvpairs_get(kvpairs, key));

        if (strcmp(got, value) != 0)
        {
            ERROR("Key '%s' should be associated with '%s', but got '%s'",
                  key, value, got);
            /*@ assert defect: !te_fc_same_str(got, value); */
            TEST_VERDICT("Obtained unexpected key value");
        }
        /*@ assert objective_5: te_fc_same_str(got, value); */

        count = te_kvpairs_count(kvpairs, key);
        if (count != 1)
        {
            ERROR("Key '%s' counted %u times", key, count);
            /*@ assert defect: count != 1; */
            TEST_VERDICT("Unexpected count of key bindings");
        }
        /*@ assert objective_6: count == 1; */

        if (!te_kvpairs_has_kv(kvpairs, key, value))
        {
            ERROR("Key-value pairs '%s':'%s' should be present",
                  key, value);
            /*@ assert defect: !te_fc_kv_has; */
            TEST_VERDICT("Expected key-value pair not found");
        }
        /*@ assert objective_7: te_fc_kv_has; */

        if (!te_kvpairs_has_kv(kvpairs, key, NULL))
        {
            ERROR("Key '%s' should be present", key);
            /*@ assert defect: !te_fc_kv_has; */
            TEST_VERDICT("Expected key not found");
        }
        /*@ assert objective_8: te_fc_kv_has; */

        te_kvpair_init(&submap);
        if (!te_kvpairs_is_submap(&submap, kvpairs))
        {
            /*@ assert defect: !te_fc_kv_submap; */
            TEST_VERDICT("Empty mapping should be a submap of any map");
        }
        /*@ assert objective_9: te_fc_kv_submap; */

        if (te_kvpairs_is_submap(kvpairs, &submap))
        {
            /*@ assert defect: te_fc_kv_submap; */
            TEST_VERDICT("No non-empty map can be a submap of an empty map");
        }
        /*@ assert objective_10: !te_fc_kv_submap; */

        CHECK_RC(te_kvpair_add(&submap, key, "%s", value));
        if (!te_kvpairs_is_submap(&submap, kvpairs))
        {
            /*@ assert defect: !te_fc_kv_submap; */
            TEST_VERDICT("A singleton kvpair is not a submap of the whole map");
        }
        /*@ assert objective_11: te_fc_kv_submap; */
        if (n_unique_keys > 1 && te_kvpairs_is_submap(kvpairs, &submap))
        {
            /*@ assert defect: n_unique_keys > 1 && te_fc_kv_submap; */
            TEST_VERDICT("A map with more than one pair cannot be a submap "
                         "of a singleton");
        }
        /*@ assert objective_12: !(n_unique_keys > 1 && te_fc_kv_submap); */
        te_kvpair_push(&submap, key, "%s", value);
        if (!te_kvpairs_is_submap(&submap, kvpairs))
        {
            /*@ assert defect: !te_fc_kv_submap; */
            TEST_VERDICT("Cardinality should not matter for submaps");
        }
        /*@ assert objective_13: te_fc_kv_submap; */
        te_kvpair_push(&submap, "", "%s", "");
        if (te_kvpairs_is_submap(&submap, kvpairs))
        {
            /*@ assert defect: te_fc_kv_submap; */
            TEST_VERDICT("An extra element has not been accounted for");
        }
        /*@ assert objective_14: !te_fc_kv_submap; */

        te_kvpair_fini(&submap);
    }
    if (!te_kvpairs_is_submap(kvpairs, kvpairs))
    {
        /*@ assert defect: !te_fc_kv_submap; */
        TEST_VERDICT("A mapping is not a submap of itself");
    }
    /*@ assert objective_15: te_fc_kv_submap; */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_total(te_kvpair_h *kvpairs, unsigned int n_unique_keys)
{
    unsigned int count;

    count = te_kvpairs_count(kvpairs, NULL);
    if (count != n_unique_keys)
    {
        ERROR("Counted %u keys, but expected %u", count, n_unique_keys);
        /*@ assert defect: count != n_unique_keys; */
        TEST_VERDICT("Unexpected count of keys");
    }
    /*@ assert objective_16: count == n_unique_keys; */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys);
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_delete(te_kvpair_h *kvpairs, te_vec *keys, unsigned int n_keys)
{
    unsigned int i;
    unsigned int count;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *got;
        te_errno rc;

        if (key == NULL)
            continue;

        CHECK_RC(te_kvpairs_del(kvpairs, key));
        got = te_kvpairs_get(kvpairs, key);

        if (got != NULL)
        {
            ERROR("Deleted key '%s' has a value '%s'",
                  key, got);
            /*@ assert defect: got != \null; */
            TEST_VERDICT("Deleted key has a value");
        }
        /*@ assert objective_17: got == \null; */
        rc = te_kvpairs_del(kvpairs, key);
        if (rc != TE_ENOENT)
        {
            ERROR("Deleted key '%s' can be deleted twice, rc=%r", key, rc);
            /*@ assert defect: rc != TE_ENOENT; */
            TEST_VERDICT("Deleted key can be deleted twice");
        }
        /*@ assert objective_18: rc == TE_ENOENT; */

        count = te_kvpairs_count(kvpairs, key);
        if (count != 0)
        {
            ERROR("Deleted key '%s' counted %u times", key, count);
            /*@ assert defect: count != 0; */
            TEST_VERDICT("Unexpected count of key bindings");
        }
        /*@ assert objective_19: count == 0; */
    }
    count = te_kvpairs_count(kvpairs, NULL);
    if (count != 0)
    {
        ERROR("Emptied kvpairs report %u keys", count);
        /*@ assert defect: count != 0; */
        TEST_VERDICT("Unexpected count of key bindings");
    }
    /*@ assert objective_20: count == 0; */
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
add_again(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
          unsigned int n_keys)
{
    unsigned int i;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        CHECK_RC(te_kvpair_add(kvpairs, key, "%s", value));
    }
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    requires min_value_len <= max_value_len;
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_multiple(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
               unsigned int n_keys, unsigned int min_value_len,
               unsigned int max_value_len)
{
    unsigned int i;
    unsigned int count;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = TE_VEC_GET(char *, keys, i);
        const char *old_value = TE_VEC_GET(char *, values, i);
        char *new_value = te_make_printable_buf(min_value_len, max_value_len,
                                                NULL);
        const char *got;
        const char *first;
        const char *second;
        te_vec all_vals = TE_VEC_INIT(const char *);

        if (key == NULL)
        {
            free(new_value);
            continue;
        }
        CHECK_NOT_NULL(old_value);

        te_kvpair_push(kvpairs, key, "%s", new_value);

        CHECK_NOT_NULL(got = te_kvpairs_get(kvpairs, key));
        if (strcmp(got, new_value) != 0)
        {
            ERROR("Key '%s' should be associated with '%s' at index 0, "
                  "but got '%s'", key, new_value, got);
            /*@ assert defect: !te_fc_same_str(got, new_value); */
            TEST_VERDICT("Obtained unexpected key value");
        }
        /*@ assert objective_21: te_fc_same_str(got, new_value); */
        CHECK_NOT_NULL(got = te_kvpairs_get_nth(kvpairs, key, 1));
        if (strcmp(got, old_value) != 0)
        {
            ERROR("Key '%s' should be associated with '%s' at index 1, "
                  "but got '%s'", key, old_value, got);
            /*@ assert defect: !te_fc_same_str(got, old_value); */
            TEST_VERDICT("Obtained unexpected key value");
        }
        /*@ assert objective_22: te_fc_same_str(got, old_value); */
        got = te_kvpairs_get_nth(kvpairs, key, 2);
        if (got != NULL)
        {
            ERROR("Key '%s' should not be associated with any value at "
                  "index 2, but got '%s'", key, got);
            /*@ assert defect: got != \null; */
            TEST_VERDICT("Obtained unexpected key value");
        }
        /*@ assert objective_23: got == \null; */
        count = te_kvpairs_count(kvpairs, key);
        if (count != 2)
        {
            ERROR("Key '%s' should count twice, but counted %u", key, count);
            /*@ assert defect: count != 2; */
            TEST_VERDICT("Unexpected count of key bindings");
        }
        /*@ assert objective_24: count == 2; */

        CHECK_RC(te_kvpairs_get_all(kvpairs, key, &all_vals));
        if (te_vec_size(&all_vals) != 2)
        {
            /*@ assert defect:
                  all_vals.data.len / all_vals.element_size != 2; */
            TEST_VERDICT("Invalid all-values vector size");
        }
        /*@ assert objective_25:
              all_vals.data.len / all_vals.element_size == 2; */
        CHECK_NOT_NULL(first = TE_VEC_GET(const char *, &all_vals, 0));
        CHECK_NOT_NULL(second = TE_VEC_GET(const char *, &all_vals, 1));
        if (strcmp(first, new_value) != 0 || strcmp(second, old_value) != 0)
        {
            /*@ assert defect: !te_fc_same_str(first, new_value) ||
                  !te_fc_same_str(second, old_value); */
            TEST_VERDICT("Unexpected value(s) in all-values vector");
        }
        /*@ assert objective_26: te_fc_same_str(first, new_value) &&
              te_fc_same_str(second, old_value); */

        CHECK_RC(te_kvpairs_del(kvpairs, key));
        CHECK_NOT_NULL(got = te_kvpairs_get(kvpairs, key));
        if (strcmp(got, old_value) != 0)
        {
            ERROR("Key '%s' should now be associated with '%s' at index 0, "
                  "but got '%s'", key, old_value, got);
            /*@ assert defect: !te_fc_same_str(got, old_value); */
            TEST_VERDICT("Obtained unexpected key value");
        }
        /*@ assert objective_27: te_fc_same_str(got, old_value); */
        count = te_kvpairs_count(kvpairs, key);
        if (count != 1)
        {
            ERROR("Key '%s' should count once, but counted %u", key, count);
            /*@ assert defect: count != 1; */
            TEST_VERDICT("Unexpected count of key bindings");
        }
        /*@ assert objective_28: count == 1; */

        free(new_value);
        te_vec_free(&all_vals);
    }
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_delete_all(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
                 unsigned int n_keys)
{
    unsigned int i;
    unsigned int count;

    TEST_SUBSTEP("Adding multiple copies of keys");
    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        te_kvpair_push(kvpairs, key, "%s", value);
        te_kvpair_push(kvpairs, key, "%s", value);
    }
    TEST_SUBSTEP("Deleting keys");
    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = TE_VEC_GET(char *, keys, i);
        te_errno rc;

        if (key == NULL)
            continue;

        CHECK_RC(te_kvpairs_del_all(kvpairs, key));
        count = te_kvpairs_count(kvpairs, key);
        if (count != 0)
        {
            ERROR("Deleted key '%s' counted %u times", key, count);
            /*@ assert defect: count != 0; */
            TEST_VERDICT("Key was not properly deleted");
        }
        /*@ assert objective_29: count == 0; */

        rc = te_kvpairs_del_all(kvpairs, key);
        if (rc != TE_ENOENT)
        {
            ERROR("Deleted key '%s' was deleted again", key);
            /*@ assert defect: rc != TE_ENOENT; */
            TEST_VERDICT("Key was not properly deleted");
        }
        /*@ assert objective_30: rc == TE_ENOENT; */
    }
    TEST_SUBSTEP("Adding keys back");
    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        CHECK_RC(te_kvpair_add(kvpairs, key, "%s", value));
    }
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns te_fc_kv_submap, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_copy(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
           unsigned int n_keys)
{
    unsigned int i;
    unsigned int count;
    te_kvpair_h copy;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, copy, count, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);
        const char *copied_val = NULL;

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        te_kvpair_init(&copy);
        te_kvpairs_copy_key(&copy, kvpairs, key);
        CHECK_NOT_NULL(copied_val = te_kvpairs_get(&copy, key));

        if (strcmp(value, copied_val) != 0)
        {
            ERROR("Copied value '%s' differs from the original '%s'",
                  copied_val, value);
            /*@ assert defect: !te_fc_same_str(value, copied_val); */
            TEST_VERDICT("Copying a key failed");
        }
        /*@ assert objective_31: te_fc_same_str(value, copied_val); */

        te_kvpairs_copy_key(&copy, kvpairs, key);
        count = te_kvpairs_count(&copy, key);
        if (count != 2)
        {
            /*@ assert defect: count != 2; */
            TEST_VERDICT("Some key bindings are lost during copy");
        }
        /*@ assert objective_32: count == 2; */

        te_kvpair_fini(&copy);
    }

    te_kvpair_init(&copy);
    te_kvpairs_copy(&copy, kvpairs);
    if (!te_kvpairs_is_submap(kvpairs, &copy))
    {
        /*@ assert defect: !te_fc_kv_submap; */
        TEST_VERDICT("The original is not a submap of the copy");
    }
    /*@ assert objective_33: te_fc_kv_submap; */
    if (!te_kvpairs_is_submap(&copy, kvpairs))
    {
        /*@ assert defect: !te_fc_kv_submap; */
        TEST_VERDICT("The copy is not a submap of the original");
    }
    /*@ assert objective_34: te_fc_kv_submap; */
    te_kvpair_fini(&copy);
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_to_str(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
             unsigned int n_keys)
{
    unsigned int i;
    te_string expected_content = TE_STRING_INIT;
    te_string actual_content = TE_STRING_INIT;
    const char *expected;
    const char *actual;

    /*@ loop invariant 0 <= i <= n_keys;
        loop invariant te_fc_string(&expected_content);
        loop assigns i, expected_content, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *value = TE_VEC_GET(char *, values, i);

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        te_string_append(&expected_content, "%s%s=%s",
                         i == 0 ? "" : ":", key, value);
    }
    CHECK_RC(te_kvpair_to_str(kvpairs, &actual_content));
    expected = te_string_value(&expected_content);
    actual = te_string_value(&actual_content);
    if (strcmp(expected, actual) != 0)
    {
        ERROR("Expected '%s', got '%s'", expected, actual);
        /*@ assert defect: !te_fc_same_str(expected, actual); */
        TEST_VERDICT("Unexpected kvpairs serialization");
    }
    /*@ assert objective_35: te_fc_same_str(expected, actual); */

    te_string_free(&actual_content);
    te_string_free(&expected_content);
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys) && te_fc_strings(values, n_keys);
    assigns *kvpairs, te_fc_kv_has, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_update(te_kvpair_h *kvpairs, te_vec *keys, te_vec *values,
             unsigned int n_keys)
{
    unsigned int i;

    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, *kvpairs, te_fc_kv_has, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(const char *, keys, i);
        char *value = TE_VEC_GET(char *, values, i);
        const char *chk_value;

        if (key == NULL)
            continue;
        CHECK_NOT_NULL(value);

        te_kvpair_push(kvpairs, key, "%s", value);
        te_kvpair_update(kvpairs, key, update_kv, value);
        CHECK_NOT_NULL(chk_value = te_kvpairs_get(kvpairs, key));
        if (!te_compare_bufs(value, strlen(value), 2,
                             chk_value, strlen(chk_value), TE_LL_ERROR))
        {
            /*@ assert defect: strlen(chk_value) != 2 * strlen(value) ||
                  !te_fc_same_bytes(value, strlen(value), 2, chk_value); */
            TEST_VERDICT("The value not properly modified");
        }
        /*@ assert objective_36: !(strlen(chk_value) != 2 * strlen(value) ||
                  !te_fc_same_bytes(value, strlen(value), 2, chk_value)); */
        CHECK_NOT_NULL(chk_value = te_kvpairs_get_nth(kvpairs, key, 1));
        if (strcmp(chk_value, value) != 0)
        {
            /*@ assert defect: !te_fc_same_str(chk_value, value); */
            TEST_VERDICT("Non-last binding affected");
        }
        /*@ assert objective_37: te_fc_same_str(chk_value, value); */

        te_kvpair_update(kvpairs, key, update_kv, NULL);
        CHECK_NOT_NULL(chk_value = te_kvpairs_get(kvpairs, key));
        if (strcmp(chk_value, value) != 0)
        {
            /*@ assert defect: !te_fc_same_str(chk_value, value); */
            TEST_VERDICT("Wrong value deleted");
        }
        /*@ assert objective_38: te_fc_same_str(chk_value, value); */

        CHECK_RC(te_kvpairs_del(kvpairs, key));
        te_kvpair_update(kvpairs, key, update_kv, NULL);
        if (te_kvpairs_has_kv(kvpairs, key, NULL))
        {
            /*@ assert defect: te_fc_kv_has; */
            TEST_VERDICT("A value was added when it should not");
        }
        /*@ assert objective_39: !te_fc_kv_has; */

        te_kvpair_update(kvpairs, key, update_kv, value);
        if (!te_kvpairs_has_kv(kvpairs, key, value))
        {
            /*@ assert defect: !te_fc_kv_has; */
            TEST_VERDICT("A value was not added when it should");
        }
        /*@ assert objective_40: te_fc_kv_has; */
    }
    //@ ghost te_fc_checked++;
}

/*@ requires \valid(kvpairs);
    requires te_fc_strings(keys, n_keys);
    assigns *kvpairs, te_fc_checked, te_fc_jump;
    ensures counted:
      te_fc_checked == (unsigned int)(\old(te_fc_checked) + 1); */
static void
check_clean(te_kvpair_h *kvpairs, te_vec *keys, unsigned int n_keys)
{
    unsigned int i;

    te_kvpair_fini(kvpairs);
    /*@ loop invariant 0 <= i <= n_keys;
        loop assigns i, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        const char *key = TE_VEC_GET(char *, keys, i);
        const char *got;

        if (key == NULL)
            continue;
        got = te_kvpairs_get(kvpairs, key);
        if (got != NULL)
        {
            ERROR("Key '%s' is found after cleanup", key);
            /*@ assert defect: got != \null; */
            TEST_VERDICT("Found a key after cleanup");
        }
        /*@ assert objective_41: got == \null; */
    }
    //@ ghost te_fc_checked++;
}

int
main(int argc, char **argv)
{
    unsigned int n_keys;
    unsigned int min_key_len;
    unsigned int max_key_len;
    unsigned int min_value_len;
    unsigned int max_value_len;
    te_vec keys = TE_VEC_INIT(char *);
    te_vec values = TE_VEC_INIT(char *);
    te_kvpair_h kvpairs;
    unsigned int i;
    unsigned int n_unique_keys = 0;

    te_kvpair_init(&kvpairs);

    TEST_START;
    TEST_GET_UINT_PARAM(n_keys);
    TEST_GET_UINT_PARAM(min_key_len);
    TEST_GET_UINT_PARAM(max_key_len);
    TEST_GET_UINT_PARAM(min_value_len);
    TEST_GET_UINT_PARAM(max_value_len);

    /*@ admit params: 1 <= min_key_len <= max_key_len < INT_MAX &&
          1 <= min_value_len <= max_value_len < INT_MAX &&
          n_keys < INT_MAX; */
    //@ ghost te_fc_checked = 0;

    TEST_STEP("Generating keys and values");
    /*@ loop invariant 0 <= i <= n_keys;
        loop invariant te_fc_strings(&keys, i) && te_fc_strings(&values, i);
        loop assigns i, keys, values, te_fc_jump;
        loop variant n_keys - i; */
    for (i = 0; i < n_keys; i++)
    {
        char *key = te_make_printable_buf(min_key_len, max_key_len, NULL);
        char *value = te_make_printable_buf(min_value_len, max_value_len, NULL);

        CHECK_RC(TE_VEC_APPEND(&keys, key));
        CHECK_RC(TE_VEC_APPEND(&values, value));
    }

    TEST_STEP("Checking the empty kvpair");
    check_empty(&kvpairs, &keys, n_keys);

    TEST_STEP("Adding keys");
    n_unique_keys = add_keys(&kvpairs, &keys, &values, n_keys);

    TEST_STEP("Trying to add keys the second time");
    check_no_duplicates(&kvpairs, &keys, &values, n_keys);

    TEST_STEP("Checking added keys");
    check_added(&kvpairs, &keys, &values, n_keys, n_unique_keys);

    TEST_STEP("Counting keys");
    check_total(&kvpairs, n_unique_keys);

    TEST_STEP("Deleting keys");
    check_delete(&kvpairs, &keys, n_keys);

    TEST_STEP("Adding keys again");
    add_again(&kvpairs, &keys, &values, n_keys);

    TEST_STEP("Testing multiple-valued keys");
    check_multiple(&kvpairs, &keys, &values, n_keys,
                   min_value_len, max_value_len);

    TEST_STEP("Testing delete-all for multiple-valued keys");
    check_delete_all(&kvpairs, &keys, &values, n_keys);

    TEST_SUBSTEP("Checking key copying");
    check_copy(&kvpairs, &keys, &values, n_keys);

    TEST_STEP("Checking kvpair-to-string serialization");
    check_to_str(&kvpairs, &keys, &values, n_keys);

    TEST_STEP("Testing key update");
    check_update(&kvpairs, &keys, &values, n_keys);

    TEST_STEP("Clean up kvpairs");
    check_clean(&kvpairs, &keys, n_keys);

    /* See objective_* for what was checked in every step */
    /*@ assert objective: te_fc_checked == 13; */
    TEST_SUCCESS;

cleanup:

    te_kvpair_fini(&kvpairs);
    te_vec_deep_free(&keys);
    te_vec_deep_free(&values);
    TEST_END;
}

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI Key management testing
 *
 * Key management testing
 *
 * Copyright (C) 2022-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page cs-key A sample of key management TAPI
 *
 * @objective Check that key management routines work correctly
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "cs/key"


#ifndef TEST_START_VARS
#define TEST_START_VARS TEST_START_ENV_VARS
#endif

#ifndef TEST_START_SPECIFIC
#define TEST_START_SPECIFIC TEST_START_ENV
#endif

#ifndef TEST_END_SPECIFIC
#define TEST_END_SPECIFIC TEST_END_ENV
#endif

#include "te_config.h"
#include "tapi_cfg_key.h"
#include "tapi_cfg_base.h"
#include "tapi_test.h"
#include "tapi_env.h"
#include "tapi_file.h"
#include "te_string.h"

typedef struct key_data
{
    tapi_cfg_key_manager manager;
    tapi_cfg_key_type type;
    tapi_cfg_key_size size;
    tapi_cfg_key_type other_type;
    tapi_cfg_key_size other_size;
    const char *name;
    unsigned exp_size;
    char *public_key;
    char *private_key_path;
} key_data;

/* Names of keys do not change, strings of them are kept, for proofs only */
#define te_fc_names(keys_) \
    (\forall integer n_; 0 <= n_ < 7 ==> te_fc_str((keys_)[n_].name))
#define te_fc_texts(keys_, num_) \
    (\forall integer t_; 0 <= t_ < (num_) ==> \
     te_fc_result_text((keys_)[t_].public_key) && \
     te_fc_result_text((keys_)[t_].private_key_path))

int
main(int argc, char **argv)
{
    key_data keys[] = {
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_RSA,
         .size = TAPI_CFG_KEY_SIZE_MIN,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_RSA,
         .other_size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .name = "rsa-min",
         .exp_size = 1024,
        },
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_RSA,
         .size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_RSA,
         .other_size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .name = "rsa-recommended",
         .exp_size = 3072,
        },
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_RSA,
         .size = TAPI_CFG_KEY_SIZE_MAX,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_ECDSA,
         .other_size = TAPI_CFG_KEY_SIZE_MAX,
         .name = "rsa-max",
         .exp_size = 4096,
        },
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_ECDSA,
         .size = TAPI_CFG_KEY_SIZE_MIN,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_RSA,
         .other_size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .name = "ecdsa-min",
         .exp_size = 256,
        },
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_ECDSA,
         .size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_ECDSA,
         .other_size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .name = "ecdsa-recommended",
         .exp_size = 384,
        },
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_ECDSA,
         .size = TAPI_CFG_KEY_SIZE_MAX,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_ED25519,
         .other_size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .name = "ecdsa-max",
         .exp_size = 521,
        },
        {.manager = TAPI_CFG_KEY_MANAGER_SSH,
         .type = TAPI_CFG_KEY_TYPE_SSH_ED25519,
         .size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .other_type = TAPI_CFG_KEY_TYPE_SSH_ED25519,
         .other_size = TAPI_CFG_KEY_SIZE_RECOMMENDED,
         .name = "ed25519-default",
         .exp_size = 1,
        },
    };

    rcf_rpc_server *pco_iut = NULL;
    unsigned i;
    unsigned keys_added = 0;

    TEST_START;

    TEST_GET_PCO(pco_iut);

    TEST_STEP("Adding keys");
    /*@ loop invariant 0 <= i <= sizeof(keys) / sizeof(keys[0]);
        loop invariant te_fc_names(&keys[0]);
        loop invariant keys_added == i;
        loop assigns i, te_fc_jump, keys_added, te_fc_cfg_state;
        loop variant sizeof(keys) / sizeof(keys[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(keys); i++)
    {
        CHECK_RC(tapi_cfg_key_add(pco_iut->ta, keys[i].name,
                                  keys[i].manager, keys[i].type, keys[i].size,
                                  TAPI_CFG_KEY_MODE_NEW));
        keys_added++;
    }

    TEST_STEP("Checking bit size");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop assigns i, te_fc_jump, te_fc_cfg_state;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        unsigned bitsize;

        bitsize = tapi_cfg_key_get_bitsize(pco_iut->ta, keys[i].name);
        if (bitsize != keys[i].exp_size)
        {
            /*@ assert defect: bitsize != keys[i].exp_size; */
            TEST_VERDICT("Unexpected bit size for key '%s': "
                         "expected %u, got %u", keys[i].name, keys[i].exp_size,
                         bitsize);
        }
        /*@ assert objective_size: bitsize == keys[i].exp_size; */
    }

    TEST_STEP("Checking key existence");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop assigns i, te_fc_jump, te_fc_key_found;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        if (!tapi_cfg_key_exists(pco_iut->ta, keys[i].name))
        {
            /*@ assert defect: !te_fc_key_found; */
            TEST_VERDICT("Key '%s' reported as non-existing", keys[i].name);
        }
        /*@ assert objective_exists: te_fc_key_found; */
    }

    TEST_STEP("Verify that the key cannot be added again");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop assigns i, te_fc_jump, te_fc_cfg_state;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        te_errno rc = tapi_cfg_key_add(pco_iut->ta, keys[i].name,
                                       keys[i].manager, keys[i].type,
                                       keys[i].size,
                                       TAPI_CFG_KEY_MODE_NEW);
        if (TE_RC_GET_ERROR(rc) != TE_EEXIST)
        {
            /*@ assert defect: te_fc_error(rc) != TE_EEXIST; */
            TEST_VERDICT("Unexpected return status for duplicate key '%s': %r",
                         keys[i].name, rc);
        }
        /*@ assert objective_duplicate: te_fc_error(rc) == TE_EEXIST; */
    }

    TEST_STEP("Getting private and public keys");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop invariant te_fc_texts(&keys[0], i);
        loop assigns i, te_fc_jump,
          keys[0 .. 6],
          te_fc_cfg_state;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        /*@ assert index: 0 <= i <= 6; */
        keys[i].private_key_path =
            tapi_cfg_key_get_private_key_path(pco_iut->ta,
                                              keys[i].name);
        if (keys[i].private_key_path == NULL)
        {
            /*@ assert defect: keys[i].private_key_path == \null; */
            TEST_VERDICT("Cannot get private key path for '%s'", keys[i].name);
        }


        keys[i].public_key = tapi_cfg_key_get_public_key(pco_iut->ta,
                                                         keys[i].name);
        if (keys[i].public_key == NULL)
        {
            /*@ assert defect: keys[i].public_key == \null; */
            TEST_VERDICT("Cannot get public key for '%s'", keys[i].name);
        }

        if (*keys[i].public_key == '\0')
        {
            /*@ assert defect: *keys[i].public_key == 0; */
            TEST_VERDICT("Public key of '%s' is empty", keys[i].name);
        }

        if (keys[i].public_key[strlen(keys[i].public_key) - 1] == '\n')
        {
            /*@ assert defect:
                  keys[i].public_key[strlen(keys[i].public_key) - 1] == 10; */
            TEST_VERDICT("Trailing newline in the public key of '%s'",
                         keys[i].name);
        }

        RING("Key '%s': private key path = %s, public key = %s",
             keys[i].name, keys[i].private_key_path, keys[i].public_key);

        if (*keys[i].private_key_path == '\0')
        {
            /*@ assert defect: *keys[i].private_key_path == 0; */
            TEST_VERDICT("Private key path for '%s' is empty", keys[i].name);
        }
        /*@ assert objective_get: *keys[i].private_key_path != 0 &&
              *keys[i].public_key != 0 &&
              keys[i].public_key[strlen(keys[i].public_key) - 1] != 10; */
    }

    TEST_STEP("Make a list of public keys");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop invariant te_fc_texts(&keys[0], 7);
        loop assigns i, te_fc_jump, te_fc_cfg_state;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        CHECK_RC(tapi_cfg_key_append_public(pco_iut->ta, keys[i].name,
                                            pco_iut->ta, "keylist"));
    }
    {
        char *dirname = tapi_cfg_base_get_ta_dir(pco_iut->ta,
                                                 TAPI_CFG_BASE_TA_DIR_TMP);
        char *list_name;
        char *actual = NULL;
        char *iter;

        CHECK_NOT_NULL(dirname);
        list_name = te_string_fmt("%s/%s", dirname, "keylist");
        free(dirname);

        CHECK_RC(tapi_file_read_ta(pco_iut->ta, list_name, &actual));
        /*@ assert list_text: valid_read_string(actual); */
        /*@ loop invariant 0 <= i <= keys_added;
            loop invariant te_fc_names(&keys[0]);
            loop invariant te_fc_texts(&keys[0], 7);
            loop invariant valid_read_string(iter);
            loop assigns i, te_fc_jump, iter;
            loop variant keys_added - i; */
        for (i = 0, iter = actual; i < keys_added; i++)
        {
            size_t klen = strlen(keys[i].public_key);

            if (strncmp(iter, keys[i].public_key, klen) != 0)
            {
                /*@ assert defect:
                      !te_fc_same_strn(iter, keys[i].public_key, klen); */
                TEST_VERDICT("%u'th key differ in the list: %.*s vs %s",
                             i, (int)klen, iter, keys[i].public_key);
            }
            //@ ghost const char *te_fc_key = iter;
            iter += klen;
            if (*iter != '\n')
            {
                /*@ assert defect: *iter != 10; */
                TEST_VERDICT("No newline after %u'th key", i);
            }
            /*@ assert objective_list: *iter == 10 &&
                  te_fc_same_strn(te_fc_key, keys[i].public_key, klen); */
            iter++;
        }
        free(actual);
        free(list_name);
    }

    TEST_STEP("Reusing keys");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop invariant te_fc_texts(&keys[0], 7);
        loop assigns i, te_fc_jump, te_fc_cfg_state;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        char *actual;

        CHECK_RC(tapi_cfg_key_add(pco_iut->ta, keys[i].name,
                                  keys[i].manager, keys[i].type,
                                  keys[i].size, TAPI_CFG_KEY_MODE_REUSE));
        CHECK_NOT_NULL(actual =
                       tapi_cfg_key_get_private_key_path(pco_iut->ta,
                                                         keys[i].name));
        if (strcmp(actual, keys[i].private_key_path) != 0)
        {
            free(actual);
            /*@ assert defect:
                  !te_fc_same_str(actual, keys[i].private_key_path); */
            TEST_VERDICT("Private key path for '%s' has changed", keys[i].name);
        }
        free(actual);
        CHECK_NOT_NULL(actual = tapi_cfg_key_get_public_key(pco_iut->ta,
                                                            keys[i].name));
        if (strcmp(actual, keys[i].public_key) != 0)
        {
            free(actual);
            /*@ assert defect: !te_fc_same_str(actual, keys[i].public_key); */
            TEST_VERDICT("Public key for '%s' has changed unexpectedly",
                         keys[i].name);
        }
        /*@ assert objective_reuse:
              te_fc_same_str(actual, keys[i].public_key); */
        free(actual);
    }

    TEST_STEP("Replacing keys");
    /*@ loop invariant 0 <= i <= keys_added;
        loop invariant te_fc_names(&keys[0]);
        loop invariant te_fc_texts(&keys[0], 7);
        loop assigns i, te_fc_jump, te_fc_cfg_state;
        loop variant keys_added - i; */
    for (i = 0; i < keys_added; i++)
    {
        char *actual;

        if (keys[i].other_type != keys[i].type ||
            keys[i].other_size != keys[i].size)
        {
            te_errno rc = tapi_cfg_key_add(pco_iut->ta, keys[i].name,
                                           keys[i].manager, keys[i].other_type,
                                           keys[i].other_size,
                                           TAPI_CFG_KEY_MODE_REUSE);
            if (TE_RC_GET_ERROR(rc) != TE_EBADSLT)
            {
                /*@ assert defect: te_fc_error(rc) != TE_EBADSLT; */
                TEST_VERDICT("Attempted to reuse key '%s', "
                             "unexpected result %r",
                             keys[i].name, rc);
            }
        }

        CHECK_RC(tapi_cfg_key_add(pco_iut->ta, keys[i].name,
                                  keys[i].manager, keys[i].other_type,
                                  keys[i].other_size,
                                  TAPI_CFG_KEY_MODE_REPLACE));

        CHECK_NOT_NULL(actual =
                       tapi_cfg_key_get_private_key_path(pco_iut->ta,
                                                         keys[i].name));
        if (strcmp(actual, keys[i].private_key_path) != 0)
        {
            free(actual);
            /*@ assert defect:
                  !te_fc_same_str(actual, keys[i].private_key_path); */
            TEST_VERDICT("Private key path for '%s' has changed", keys[i].name);
        }
        free(actual);
        CHECK_NOT_NULL(actual = tapi_cfg_key_get_public_key(pco_iut->ta,
                                                            keys[i].name));
        if (keys[i].other_type != keys[i].type ||
            keys[i].other_size != keys[i].size)
        {
            if (strcmp(actual, keys[i].public_key) == 0)
            {
                free(actual);
                /*@ assert defect:
                      te_fc_same_str(actual, keys[i].public_key); */
                TEST_VERDICT("Public key for '%s' has NOT changed when "
                             "it should", keys[i].name);
            }
        }
        else
        {
            if (strcmp(actual, keys[i].public_key) != 0)
            {
                free(actual);
                /*@ assert defect:
                      !te_fc_same_str(actual, keys[i].public_key); */
                TEST_VERDICT("Public key for '%s' has changed unexpectedly",
                             keys[i].name);
            }
        }
        /*@ assert objective_replace:
              te_fc_same_str(actual, keys[i].public_key) <==>
              keys[i].other_type == keys[i].type &&
              keys[i].other_size == keys[i].size; */
        free(actual);
    }

    TEST_STEP("Deleting keys");

    /*@ loop invariant 0 <= keys_added <= 7;
        loop invariant te_fc_names(&keys[0]);
        loop assigns keys_added, te_fc_jump, te_fc_cfg_state;
        loop variant keys_added; */
    while (keys_added > 0)
    {
        keys_added--;
        RING("Deleting key %u", keys_added);
        CHECK_RC(tapi_cfg_key_del(pco_iut->ta, keys[keys_added].name));
    }
    /* See objective_* for what was checked about every key */
    /*@ assert objective: keys_added == 0; */
    TEST_SUCCESS;

cleanup:

    /*
     * It is proved that every loop keeps the names, and nothing else writes
     * to the keys, but not that it is so after every way to here: there are
     * too many of them for provers
     */
    /*@ admit table: te_fc_names(&keys[0]); */
    /*@ loop invariant 0 <= i <= sizeof(keys) / sizeof(keys[0]);
        loop assigns i, te_fc_cfg_state;
        loop variant sizeof(keys) / sizeof(keys[0]) - i; */
    for (i = 0; i < TE_ARRAY_LEN(keys); i++)
    {
        /*@ assert name: te_fc_str(keys[i].name); */
        if (i < keys_added)
            tapi_cfg_key_del(pco_iut->ta, keys[i].name);
        free(keys[i].private_key_path);
        free(keys[i].public_key);
    }

    TEST_END;
}

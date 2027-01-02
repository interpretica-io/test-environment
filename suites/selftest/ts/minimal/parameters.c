/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2022 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Sample of parameters.
 *
 * Sample of parameters.
 *
*/

/** @page minimal_parameters Test parameters
 *
 * @objective Test that various types of parameters are properly handled.
 *
 * @par Test sequence:
 *
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "minimal/parameters"

#include "te_config.h"
#include "tapi_test.h"

static const te_enum_map opt_bool_map[] = {
    {.name = "TE_BOOL3_FALSE", .value = TE_BOOL3_FALSE},
    {.name = "TE_BOOL3_UNKNOWN", .value = TE_BOOL3_UNKNOWN},
    {.name = "TE_BOOL3_TRUE", .value = TE_BOOL3_TRUE},
    TE_ENUM_MAP_END};

/* How many checks are passed */
//@ ghost int te_fc_checked;

/**
 * Give a verdict if a check is not passed.
 *
 * @param ok        Is the check passed?
 * @param name      What is checked.
 */
/*@ requires te_fc_str(name);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 1000;
    assigns te_fc_jump, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures checked: ok;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check(bool ok, const char *name)
{
    if (!ok)
    {
        /*@ assert defect: !ok; */
        TEST_VERDICT("'%s' is not as expected", name);
    }
    //@ ghost te_fc_checked++;
}

/** Check the value of a number */
#define CHECK_NUMBER(name_, value_, expected_, fmt_) \
    do {                                                            \
        if ((value_) != (expected_))                                \
            ERROR("'%s' has unexpected value: " fmt_, name_, value_);\
        check((value_) == (expected_), name_);                      \
    } while (0)

/** Check parameters which are always there. */
/*@ requires te_fc_jump == 0 && te_fc_checked == 0;
    assigns te_fc_jump, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == 9; */
static void
check_required(int argc, char **argv)
{
    /*
     * Variables are intentionally initialized to values that are not equal
     * to provided parameter values.
     */
    const char *str_param = NULL;
    int int_param = 0;
    unsigned int uint_param = 0;
    uint64_t uint64_param = 0ull;
    double dbl_param = 0.0;
    double unit_param = 0.0;
    uintmax_t bin_unit_param = 0;
    bool true_param = false;
    bool false_param = true;

    TEST_GET_STRING_PARAM(str_param);
    TEST_GET_INT_PARAM(int_param);
    TEST_GET_UINT_PARAM(uint_param);
    TEST_GET_UINT64_PARAM(uint64_param);
    TEST_GET_DOUBLE_PARAM(dbl_param);
    TEST_PARAM_DOC(unit_param,
        "Value with a decimal unit prefix:",
        "- a plain number (no prefix)",
        "- k, M, G, T suffixes (powers of 1000)");
    TEST_GET_VALUE_UNIT_PARAM(unit_param);
    TEST_PARAM_DOC(bin_unit_param,
        "Value with a binary unit prefix:",
        "- a plain number (no prefix)",
        "- k, M, G, T suffixes (powers of 1024)");
    TEST_GET_VALUE_BIN_UNIT_PARAM(bin_unit_param);
    TEST_GET_BOOL_PARAM(true_param);
    TEST_GET_BOOL_PARAM(false_param);

    check(strcmp(str_param, "value") == 0, "str_param");

    CHECK_NUMBER("int_param", int_param, 42, "%d");
    CHECK_NUMBER("uint_param", uint_param, 42u, "%u");
    CHECK_NUMBER("uint64_param", uint64_param, 42ull, "%" PRIu64);
    CHECK_NUMBER("dbl_param", dbl_param, 42.0, "%g");
    CHECK_NUMBER("unit_param", unit_param, 1e6, "%g");
    CHECK_NUMBER("bin_unit_param", bin_unit_param, 1ull << 20, "%ju");

    check(true_param, "true_param");
    check(!false_param, "false_param");
}

/** Check parameters which may have no value. */
/*@ requires te_fc_jump == 0 && te_fc_checked == 9;
    assigns te_fc_jump, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == 29; */
static void
check_optional(int argc, char **argv)
{
    /*
     * Variables are intentionally initialized to values that are not equal
     * to provided parameter values.
     */
    const char *opt_str_none_param = "";
    const char *opt_str_val_param = NULL;
    te_optional_uint_t opt_uint_none_param = TE_OPTIONAL_UINT_VAL(0);
    te_optional_uint_t opt_uint_val_param = TE_OPTIONAL_UINT_UNDEF;
    te_optional_uintmax_t opt_uint64_none_param = TE_OPTIONAL_UINTMAX_VAL(0);
    te_optional_uintmax_t opt_uint64_val_param = TE_OPTIONAL_UINTMAX_UNDEF;
    te_optional_double_t opt_dbl_none_param = TE_OPTIONAL_DOUBLE_VAL(0.0);
    te_optional_double_t opt_dbl_val_param = TE_OPTIONAL_DOUBLE_UNDEF;
    te_optional_double_t opt_unit_none_param = TE_OPTIONAL_DOUBLE_VAL(0.0);
    te_optional_double_t opt_unit_val_param = TE_OPTIONAL_DOUBLE_UNDEF;
    te_optional_uintmax_t opt_bin_unit_none_param = TE_OPTIONAL_UINTMAX_VAL(0);
    te_optional_uintmax_t opt_bin_unit_val_param = TE_OPTIONAL_UINTMAX_UNDEF;
    te_bool3 opt_bool_none_param = TE_BOOL3_FALSE;
    te_bool3 opt_bool_false_param = TE_BOOL3_UNKNOWN;
    te_bool3 opt_bool_true_param = TE_BOOL3_UNKNOWN;

    TEST_GET_OPT_STRING_PARAM(opt_str_none_param);
    TEST_GET_OPT_STRING_PARAM(opt_str_val_param);
    TEST_GET_OPT_UINT_PARAM(opt_uint_none_param);
    TEST_GET_OPT_UINT_PARAM(opt_uint_val_param);
    TEST_GET_OPT_UINT64_PARAM(opt_uint64_none_param);
    TEST_GET_OPT_UINT64_PARAM(opt_uint64_val_param);
    TEST_GET_OPT_DOUBLE_PARAM(opt_dbl_none_param);
    TEST_GET_OPT_DOUBLE_PARAM(opt_dbl_val_param);
    TEST_GET_OPT_VALUE_UNIT_PARAM(opt_unit_none_param);
    TEST_GET_OPT_VALUE_UNIT_PARAM(opt_unit_val_param);
    TEST_GET_OPT_VALUE_BIN_UNIT_PARAM(opt_bin_unit_none_param);
    TEST_GET_OPT_VALUE_BIN_UNIT_PARAM(opt_bin_unit_val_param);
    TEST_GET_OPT_BOOL3_PARAM(opt_bool_none_param);
    TEST_GET_OPT_BOOL3_PARAM(opt_bool_false_param);
    TEST_GET_OPT_BOOL3_PARAM(opt_bool_true_param);

    check(opt_str_none_param == NULL, "opt_str_none_param");
    CHECK_NOT_NULL(opt_str_val_param);
    check(strcmp(opt_str_val_param, "value") == 0, "opt_str_val_param");

    check(!opt_uint_none_param.defined, "opt_uint_none_param");
    check(opt_uint_val_param.defined, "opt_uint_val_param");
    CHECK_NUMBER("opt_uint_val_param", opt_uint_val_param.value, 42, "%u");

    check(!opt_uint64_none_param.defined, "opt_uint64_none_param");
    check(opt_uint64_val_param.defined, "opt_uint64_val_param");
    CHECK_NUMBER("opt_uint64_val_param", opt_uint64_val_param.value,
                 42ull, "%" PRIu64);

    check(!opt_dbl_none_param.defined, "opt_dbl_none_param");
    check(opt_dbl_val_param.defined, "opt_dbl_val_param");
    CHECK_NUMBER("opt_dbl_val_param", opt_dbl_val_param.value, 42.0, "%g");

    check(!opt_unit_none_param.defined, "opt_unit_none_param");
    check(opt_unit_val_param.defined, "opt_unit_val_param");
    CHECK_NUMBER("opt_unit_val_param", opt_unit_val_param.value, 1e6, "%g");

    check(!opt_bin_unit_none_param.defined, "opt_bin_unit_none_param");
    check(opt_bin_unit_val_param.defined, "opt_bin_unit_val_param");
    CHECK_NUMBER("opt_bin_unit_val_param", opt_bin_unit_val_param.value,
                 1ull << 20, "%ju");

    INFO("Optional flags: %s, %s, %s",
         te_enum_map_from_any_value(opt_bool_map, opt_bool_none_param,
                                    "INVALID"),
         te_enum_map_from_any_value(opt_bool_map, opt_bool_false_param,
                                    "INVALID"),
         te_enum_map_from_any_value(opt_bool_map, opt_bool_true_param,
                                    "INVALID"));
    check(opt_bool_none_param == TE_BOOL3_UNKNOWN, "opt_bool_none_param");
    check(opt_bool_false_param == TE_BOOL3_FALSE, "opt_bool_false_param");
    check(opt_bool_true_param == TE_BOOL3_TRUE, "opt_bool_true_param");
}

/* Check if a result is recognized as expected or not */
#define CHECK_EXPECTED(var_, rc_, value_) \
    check(tapi_test_check_expected_result(&(var_), rc_, value_), #var_)
#define CHECK_UNEXPECTED(var_, rc_, value_) \
    check(!tapi_test_check_expected_result(&(var_), rc_, value_), #var_)
#define CHECK_EXPECTED_INT(var_, rc_, value_) \
    check(tapi_test_check_expected_int_result(&(var_), rc_, value_), #var_)
#define CHECK_UNEXPECTED_INT(var_, rc_, value_) \
    check(!tapi_test_check_expected_int_result(&(var_), rc_, value_), #var_)

/** Check parameters with expected results. */
/*@ requires te_fc_jump == 0 && te_fc_checked == 29;
    assigns te_fc_jump, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == 48; */
static void
check_results(int argc, char **argv)
{
    tapi_test_expected_result good_result;
    tapi_test_expected_result good_result_noprefix;
    tapi_test_expected_result good_int_result;
    tapi_test_expected_result bad_result;
    tapi_test_expected_result bad_result_nomodule;
    tapi_test_expected_result bad_result_output;
    tapi_test_expected_result bad_int_result;

    TEST_GET_EXPECTED_RESULT_PARAM(good_result);
    TEST_GET_EXPECTED_RESULT_PARAM(good_result_noprefix);
    TEST_GET_EXPECTED_RESULT_PARAM(good_int_result);
    TEST_GET_EXPECTED_RESULT_PARAM(bad_result);
    TEST_GET_EXPECTED_RESULT_PARAM(bad_result_nomodule);
    TEST_GET_EXPECTED_RESULT_PARAM(bad_result_output);
    TEST_GET_EXPECTED_RESULT_PARAM(bad_int_result);

    CHECK_EXPECTED(good_result, 0, "value");
    CHECK_EXPECTED(good_result_noprefix, 0, "value");
    CHECK_UNEXPECTED(good_result, 0, "mismatched value");
    CHECK_UNEXPECTED(good_result, TE_ENOENT, NULL);

    CHECK_EXPECTED_INT(good_int_result, 0, 42);
    CHECK_UNEXPECTED_INT(good_int_result, 0, 43);

    CHECK_EXPECTED(bad_result, TE_RC(TE_TAPI, TE_ENOENT), NULL);
    CHECK_UNEXPECTED(bad_result, 0, NULL);
    CHECK_UNEXPECTED(bad_result, TE_RC(TE_TA_UNIX, TE_ENOENT), NULL);
    CHECK_UNEXPECTED(bad_result, TE_RC(TE_TAPI, TE_ENOENT), "value");
    CHECK_EXPECTED(bad_result_nomodule, TE_RC(TE_TAPI, TE_ENOENT), NULL);
    CHECK_EXPECTED(bad_result_nomodule, TE_RC(TE_TA_UNIX, TE_ENOENT), NULL);
    CHECK_EXPECTED(bad_result_output, TE_RC(TE_TAPI, TE_ENOENT), "value");
    CHECK_UNEXPECTED(bad_result_output, TE_RC(TE_TAPI, TE_ENOENT),
                     "mismatched value");
    CHECK_UNEXPECTED(bad_result_output, TE_RC(TE_TAPI, TE_ENOENT), NULL);

    CHECK_EXPECTED_INT(bad_int_result, TE_ENOENT, 42);
    CHECK_UNEXPECTED_INT(bad_int_result, TE_ENOENT, 43);
    CHECK_EXPECTED_INT(bad_result, TE_RC(TE_TAPI, TE_ENOENT), 42);
    CHECK_EXPECTED_INT(bad_result, TE_RC(TE_TAPI, TE_ENOENT), 43);
}

int
main(int argc, char **argv)
{
    TEST_START;

    //@ ghost te_fc_checked = 0;

    TEST_STEP("Check required parameters");
    check_required(argc, argv);

    TEST_STEP("Check optional parameters");
    check_optional(argc, argv);

    TEST_STEP("Check parameters with expected results");
    check_results(argc, argv);

    /*@ assert objective: te_fc_checked == 48; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

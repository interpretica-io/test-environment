/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test the scalar types dynamic casting
 *
 * Testing the dynamic casting of scalar types.
 */

/** @page tools_te_scalar_type te_scalar_dynamic_cast test
 *
 * @objective Testing the dynamic casting of scalar types.
 *
 * Test the correctness of scalar types casting.
 *
 * @par Test sequence:
 */

#define TE_TEST_NAME    "tools/te_scalar_type"

#include "te_config.h"

#include "tapi_test.h"
#include "te_numeric.h"
#include "te_enum.h"
#include "te_string.h"

/** Size of a buffer for a value of any scalar type */
#define ANY_SCALAR_SIZE sizeof(uintmax_t)

//@ ghost int te_fc_checked;

/**
 * Put a value of a given type into a buffer.
 *
 * @param val       Value.
 * @param type      Type.
 * @param buf       Buffer.
 */
/*@ requires te_fc_scalar_type(type);
    requires \valid(buf + (0 .. ANY_SCALAR_SIZE - 1));
    assigns buf[0 .. ANY_SCALAR_SIZE - 1]; */
static void
put_value(intmax_t val, te_scalar_type type, uint8_t *buf)
{
#define CASE(scalar_type_, src_type_, ...) \
    case(scalar_type_):                                 \
    {                                                   \
        src_type_ typed_val = (src_type_)val;           \
                                                        \
        memcpy(buf, &typed_val, sizeof(typed_val));     \
        break;                                          \
    }
    switch (type)
    {
        TE_SCALAR_TYPE_LIST(CASE)
    }
#undef CASE
}

/*@ requires te_fc_scalar_type(src_type) && te_fc_scalar_type(dst_type);
    requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
    assigns te_fc_jump, te_fc_checked, te_fc_scalar_cast_rc;
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
check_cast_func(intmax_t val, te_scalar_type src_type, te_scalar_type dst_type,
                bool expect_trunc)
{
    const te_errno exp_rc = expect_trunc ? TE_EOVERFLOW : 0;
    te_errno rc;
    uint8_t src[ANY_SCALAR_SIZE] = { 0 };
    uint8_t dst[ANY_SCALAR_SIZE] = { 0 };

    put_value(val, src_type, src);

    rc = te_scalar_dynamic_cast(src_type, src, dst_type, dst);
    if (rc != exp_rc)
    {
        /*@ assert defect: rc != exp_rc; */
        TEST_VERDICT("Unexpected result %r", rc);
    }

    if (!expect_trunc)
    {
        uint8_t src_back[ANY_SCALAR_SIZE] = { 0 };
        int cmp;

        CHECK_RC(te_scalar_dynamic_cast(dst_type, dst, src_type, src_back));
        cmp = memcmp(src, src_back, te_scalar_type_sizeof(src_type));
        if (cmp != 0)
        {
            /*@ assert defect: cmp != 0; */
            TEST_VERDICT("The value was not preserved");
        }
    }
    //@ ghost te_fc_checked++;
}

/*@ requires te_fc_str(type);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0;
    ensures te_fc_scalar_type(\result); */
static te_scalar_type
str2scalar_type(const char *type)
{
    int scalar_type;

    scalar_type = te_enum_map_from_str(te_scalar_type_names, type, INT_MIN);
    if (scalar_type < TE_SCALAR_TYPE_INT8_T ||
        scalar_type > TE_SCALAR_TYPE_BOOL)
    {
        /*@ assert defect: !te_fc_scalar_type(scalar_type); */
        TEST_FAIL("Invalid value of type test parameter: '%s'", type);
    }

    return (te_scalar_type)scalar_type;
}

int
main(int argc, char **argv)
{
    const char *src_type;
    const char *dst_type;
    int src_scalar_type;
    int dst_scalar_type;
    uintmax_t src_max;
    uintmax_t dst_max;
    intmax_t src_min;
    intmax_t dst_min;

    bool is_trunc = false;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    TEST_GET_STRING_PARAM(src_type);
    TEST_GET_STRING_PARAM(dst_type);

    src_scalar_type = str2scalar_type(src_type);
    dst_scalar_type = str2scalar_type(dst_type);

    src_max = te_scalar_type_max(src_scalar_type);
    dst_max = te_scalar_type_max(dst_scalar_type);
    src_min = te_scalar_type_min(src_scalar_type);
    dst_min = te_scalar_type_min(dst_scalar_type);

    TEST_STEP("Test the casting of maximum value");
    /* src_max > dst_max => src_size > dst_size or src_sign != dst_sign */
    check_cast_func((intmax_t)src_max, src_scalar_type, dst_scalar_type,
                    src_max > dst_max);

    TEST_STEP("Test the casting of minimum value");
    /* src_min < dst_min => src_size > dst_size or src_sign != dst_sign */
    check_cast_func(src_min, src_scalar_type, dst_scalar_type,
                    src_min < dst_min);

    TEST_STEP("Test the casting of '1' value");
    check_cast_func(1, src_scalar_type, dst_scalar_type, false);

    TEST_STEP("Test the casting of '-1' value");
    if (te_scalar_type_is_signed(src_scalar_type))
        is_trunc = te_scalar_type_is_signed(dst_scalar_type) ? false : true;
    else
        is_trunc = (src_max > dst_max);

    check_cast_func(-1, src_scalar_type, dst_scalar_type, is_trunc);

    /*@ assert objective: te_fc_checked == 4; */
    TEST_SUCCESS;

cleanup:
    TEST_END;
}

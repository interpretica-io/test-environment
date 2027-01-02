/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief TAPI Job options testing
 *
 * TAPI Job options testing
 *
 * Copyright (C) 2022-2022 OKTET Labs Ltd. All rights reserved.
 */

/** @page jobopt-sample A sample of all types of TAPI Job option types
 *
 * @objective Sanity check that options of all types are constructed correctly
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "jobopt/sample"

#include "te_config.h"
#ifdef HAVE_SYS_SOCKET_H
#include <sys/socket.h>
#endif
#ifdef HAVE_NETINET_IN_H
#include <netinet/in.h>
#endif
#ifdef HAVE_ARPA_INET_H
#include <arpa/inet.h>
#endif

#include "te_enum.h"
#include "te_sockaddr.h"
#include "tapi_job_opt.h"
#include "tapi_test.h"


/* How many arguments are compared */
//@ ghost int te_fc_checked;

/**
 * Check the number of constructed arguments.
 *
 * @param args      Constructed arguments.
 * @param exp_len   Expected number of arguments, including the terminating
 *                  @c NULL.
 */
/*@ requires \valid_read(args) && args->element_size == sizeof(char *);
    requires te_fc_jump == 0 && 0 < exp_len < 65536;
    assigns te_fc_jump;
    ensures te_fc_jump == 0;
    ensures checked: args->data.len / sizeof(char *) == exp_len; */
static void
check_number(const te_vec *args, size_t exp_len)
{
    size_t len = te_vec_size(args);

    if (len != exp_len)
    {
        /*@ assert defect: len != exp_len; */
        TEST_VERDICT("Number of constructed arguments is not as expected: "
                     "got %zu, expected %zu", len, exp_len);
    }
}

/**
 * Check a part of constructed arguments.
 *
 * @param args      Constructed arguments.
 * @param start     Index of the first argument to check.
 * @param exp_strs  Expected arguments.
 * @param n_strs    Number of expected arguments.
 */
/*@ requires \valid_read(args) && args->element_size == sizeof(char *);
    requires start < 65536 && n_strs < 65536;
    requires start + n_strs <= args->data.len / sizeof(char *);
    requires \forall integer k; 0 <= k < n_strs ==>
      \valid_read(exp_strs + k) && te_fc_str(exp_strs[k]);
    requires te_fc_jump == 0 && 0 <= te_fc_checked < 65536;
    assigns te_fc_jump, te_fc_checked;
    ensures te_fc_jump == 0;
    ensures checked: te_fc_checked == \old(te_fc_checked) + n_strs; */
static void
check_strings(const te_vec *args, size_t start, const char **exp_strs,
              size_t n_strs)
{
    size_t i;

    /*@ loop invariant 0 <= i <= n_strs;
        loop invariant te_fc_jump == 0;
        loop invariant te_fc_checked == \at(te_fc_checked, Pre) + i;
        loop assigns i, te_fc_jump, te_fc_checked;
        loop variant n_strs - i; */
    for (i = 0; i < n_strs; i++)
    {
        const char *val = TE_VEC_GET(const char *, args, start + i);
        const char *exp = exp_strs[i];

        if (val == NULL)
        {
            /*@ assert defect: val == \null; */
            TEST_VERDICT("%zu'th argument is NULL", start + i);
        }

        if (strcmp(val, exp) != 0)
        {
            /*@ assert defect: !te_fc_same_str(val, exp); */
            TEST_VERDICT("%zu'th argument differs: got '%s', expected '%s'",
                         start + i, val, exp);
        }
        //@ ghost te_fc_checked++;
    }
}

/**
 * Check that the last of constructed arguments is @c NULL.
 *
 * @param args      Constructed arguments.
 * @param idx       Index of the last one.
 */
/*@ requires \valid_read(args) && args->element_size == sizeof(char *);
    requires idx < args->data.len / sizeof(char *);
    requires te_fc_jump == 0;
    assigns te_fc_jump;
    ensures te_fc_jump == 0; */
static void
check_terminated(const te_vec *args, size_t idx)
{
    const char *last = TE_VEC_GET(const char *, args, idx);

    if (last != NULL)
    {
        /*@ assert defect: last != \null; */
        TEST_VERDICT("The arguments vector is not properly terminated");
    }
}

int
main(int argc, char **argv)
{
    enum sample_enum {
        E1,
        E2,
        E3,
    };
    typedef struct {
        unsigned int uint;
        tapi_job_opt_uint_t opt_uint1;
        tapi_job_opt_uint_t opt_uint2;
        tapi_job_opt_uint_t opt_uint3;
        tapi_job_opt_uint_t opt_uint4;
        tapi_job_opt_uintmax_t opt_uint64;
        tapi_job_opt_double_t dbl1;
        tapi_job_opt_double_t dbl2;
        const char *str;
        const char *str2;
        const char *str3;
        bool flag1;
        bool flag2;
        size_t n_array;
        const char *array[8];
        struct {
            tapi_job_opt_uint_t opt_uint;
            tapi_job_opt_double_t opt_double;
            const char *opt_str;
        } structure;
#ifdef HAVE_NETINET_IN_H
        const struct sockaddr *addr;
        te_sockaddr_subnet subnet;
#endif
        enum sample_enum e1;
        bool e2;
        bool e3;
        const char **array_ptr;
    } data_sample;

    static const te_enum_map enum_mapping[] = {
        {.name = "E1", .value = E1},
        {.name = "E2", .value = E2},
        {.name = "E3", .value = E3},
        TE_ENUM_MAP_END
    };
    static const te_enum_map yesno_mapping[] = {
        {.name = "yes", .value = true},
        {.name = "no", .value = false},
        TE_ENUM_MAP_END
    };

    const tapi_job_opt_bind option_descs[] =
        TAPI_JOB_OPT_SET(
            TAPI_JOB_OPT_UINT("--uint", false, NULL, data_sample, uint),
            TAPI_JOB_OPT_UINT_T("--uint=", true, NULL, data_sample, opt_uint1),
            TAPI_JOB_OPT_UINT_T("--uint=", true, NULL, data_sample, opt_uint2),
            TAPI_JOB_OPT_UINT_T_HEX("-h", false, "h", data_sample, opt_uint3),
            TAPI_JOB_OPT_UINT_T_OCTAL("-o", false, NULL, data_sample,
                                      opt_uint4),
            TAPI_JOB_OPT_UINTMAX_T("--uint64=", true, NULL, data_sample,
                                   opt_uint64),
            TAPI_JOB_OPT_DOUBLE("-d", false, NULL, data_sample, dbl1),
            TAPI_JOB_OPT_DOUBLE("-d", false, NULL, data_sample, dbl2),
            TAPI_JOB_OPT_STRING("-s", false, data_sample, str),
            TAPI_JOB_OPT_STRING("-s", false, data_sample, str2),
            TAPI_JOB_OPT_QUOTED_STRING("--quoted-str=", "\"", data_sample, str),
            TAPI_JOB_OPT_QUOTED_STRING("--quoted-str=", "\"",
                                       data_sample, str2),
            TAPI_JOB_OPT_QUOTED_STRING("--quoted-str=", "\"",
                                       data_sample, str3),
            TAPI_JOB_OPT_BOOL("--flag1", data_sample, flag1),
            TAPI_JOB_OPT_BOOL("--flag2", data_sample, flag2),
            TAPI_JOB_OPT_ARRAY(data_sample, n_array, array,
                               TAPI_JOB_OPT_STRING("--item=", true,
                                                   data_sample, array[0])),
            TAPI_JOB_OPT_EMBED_ARRAY("--items={", true, ",", "}",
                                     data_sample, n_array, array,
                                     TAPI_JOB_OPT_STRING(NULL, true,
                                                         data_sample,
                                                         array[0])),
            TAPI_JOB_OPT_ARRAY_PTR(data_sample, n_array, array_ptr,
                TAPI_JOB_OPT_CONTENT(TAPI_JOB_OPT_STRING, "--arr-ptr-item=",
                                     true)),
            TAPI_JOB_OPT_EMBED_ARRAY_PTR("--arr-ptr-items={", true, ",", "}",
                                         data_sample, n_array, array_ptr,
                                         TAPI_JOB_OPT_CONTENT(TAPI_JOB_OPT_STRING, NULL, false)),
            TAPI_JOB_OPT_STRUCT("--struct={", true, ":", "}",
                                TAPI_JOB_OPT_UINT_T(NULL, false, NULL, data_sample,
                                                    structure.opt_uint),
                                TAPI_JOB_OPT_DOUBLE(NULL, false, NULL, data_sample,
                                                    structure.opt_double),
                                TAPI_JOB_OPT_STRING(NULL, false, data_sample,
                                                    structure.opt_str)),
            TAPI_JOB_OPT_DUMMY("--dummy"),
#ifdef HAVE_NETINET_IN_H
            TAPI_JOB_OPT_SOCKADDR_PTR("--ip", false, data_sample, addr),
            TAPI_JOB_OPT_SOCKPORT_PTR("--port", false, data_sample, addr),
            TAPI_JOB_OPT_ADDR_PORT_PTR("--addr_port", false, data_sample, addr),
            TAPI_JOB_OPT_SOCKADDR_SUBNET("--subnet", false,
                                         data_sample, subnet),
#endif
            TAPI_JOB_OPT_ENUM("--enum", false, data_sample, e1, enum_mapping),
            TAPI_JOB_OPT_ENUM_BOOL("--", true, data_sample, e2, yesno_mapping),
            TAPI_JOB_OPT_ENUM_BOOL("--", true, data_sample, e3, yesno_mapping)
            );
#ifdef HAVE_NETINET_IN_H
    struct sockaddr_in sample_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(8888),
        .sin_addr = {htonl(INADDR_LOOPBACK)}
    };
#endif
    data_sample option_data = {
        .uint = 1,
        .opt_uint1 = TAPI_JOB_OPT_UINT_VAL(2),
        .opt_uint2 = TAPI_JOB_OPT_UINT_UNDEF,
        .opt_uint3 = TAPI_JOB_OPT_UINT_VAL(0xdeadbeef),
        .opt_uint4 = TAPI_JOB_OPT_UINT_VAL(0750),
        .opt_uint64 = TAPI_JOB_OPT_UINTMAX_VAL(UINT64_MAX),
        .dbl1 = TAPI_JOB_OPT_DOUBLE_VAL(1.0),
        .dbl2 = TAPI_JOB_OPT_DOUBLE_UNDEF,
        .str = "string",
        .str2 = NULL,
        .str3 = "",
        .flag1 = true,
        .flag2 = false,
        .n_array = 3,
        .array = {
            "value1",
            "value2",
            "value3",
        },
        .structure = {
            .opt_uint = TAPI_JOB_OPT_UINT_VAL(123),
            .opt_double = TAPI_JOB_OPT_DOUBLE_VAL(45.67),
            .opt_str = "struct_string"
        },
#ifdef HAVE_NETINET_IN_H
        .addr = (const struct sockaddr *)&sample_addr,
        .subnet = {
            .addr = (const struct sockaddr *)&sample_addr,
            .prefix_len = 8,
        },
#endif
        .e1 = E2,
        .e2 = true,
        .e3 = false,
        .array_ptr = option_data.array,
    };
    te_vec result_args = TE_VEC_INIT_AUTOPTR(char *);
    static const char *expected_strs[] = {
        "sample",
        "--uint", "1",
        "--uint=2",
        "-h", "0xdeadbeefh",
        "-o", "750",
        "--uint64=18446744073709551615",
        "-d", "1.000000",
        "-s", "string",
        "--quoted-str=\"string\"",
        "--quoted-str=\"\"",
        "--flag1",
        "--item=value1", "--item=value2", "--item=value3",
        "--items={value1,value2,value3}",
        "--arr-ptr-item=value1", "--arr-ptr-item=value2",
        "--arr-ptr-item=value3",
        "--arr-ptr-items={value1,value2,value3}",
        "--struct={123:45.670000:struct_string}",
        "--dummy",
#ifdef HAVE_NETINET_IN_H
        "--ip", "127.0.0.1",
        "--port", "8888",
        "--addr_port", "127.0.0.1:8888",
        "--subnet", "127.0.0.1/8",
#endif
        "--enum", "E2",
        "--yes", "--no",
    };
    static const char *extra_strings[] = {
        "string1",
        "string2",
        NULL
    };

    /** Number of arguments made from the options */
    const size_t n_exp = TE_ARRAY_LEN(expected_strs);
    /** Number of extra arguments */
    const size_t n_extra = TE_ARRAY_LEN(extra_strings) - 1;

    TEST_START;
    //@ ghost te_fc_checked = 0;
    /*@ admit table:
          (\forall integer k; 0 <= k < TE_ARRAY_LEN(expected_strs) ==>
            te_fc_str(expected_strs[k])) &&
          (\forall integer k; 0 <= k < TE_ARRAY_LEN(extra_strings) - 1 ==>
            te_fc_str(extra_strings[k])); */

    TEST_STEP("Building the argument vector");
    CHECK_RC(tapi_job_opt_build_args("sample",
                                     option_descs, &option_data,
                                     &result_args));
    TEST_STEP("Checking the vector contains expected items");
    check_number(&result_args, n_exp + 1);
    check_strings(&result_args, 0, expected_strs, n_exp);
    check_terminated(&result_args, n_exp);

    TEST_STEP("Extending the vector");
    CHECK_RC(tapi_job_opt_append_strings(extra_strings, &result_args));
    CHECK_RC(tapi_job_opt_append_args(option_descs, &option_data,
                                      &result_args));

    TEST_STEP("Checking the extended vector");
    check_number(&result_args, n_exp + n_extra + n_exp);
    check_strings(&result_args, 0, expected_strs, n_exp);
    check_strings(&result_args, n_exp, extra_strings, n_extra);
    /* Name of the tool is not repeated */
    check_strings(&result_args, n_exp + n_extra, expected_strs + 1,
                  n_exp - 1);
    check_terminated(&result_args, n_exp + n_extra + n_exp - 1);

    /*@ assert objective: te_fc_checked == n_exp + n_exp + n_extra +
          (n_exp - 1); */
    TEST_SUCCESS;

cleanup:
    te_vec_free(&result_args);

    TEST_END;
}

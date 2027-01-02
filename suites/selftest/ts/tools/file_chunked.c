/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2023 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Testing chunked read from a file
 *
 * Testing te_file_read_string chunked read correcteness
 */

/** @page tools_file_chunked te_file_read_string chunked read test
 *
 * @objective Testing te_file_read_string correctness on chunked reads.
 *
 * @par Test sequence:
 *
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/file_chunked"

#include "te_config.h"

#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

#include "tapi_test.h"
#include "te_file.h"

/*@ requires te_fc_str(pathname) && te_fc_string_init(dest);
    requires dest->ptr == \null && dest->len == 0;
    assigns *dest, te_fc_file_left, errno, te_fc_jump;
    ensures te_fc_string_init(dest);
    ensures read: te_fc_string_set(dest) &&
      \valid_read(dest->ptr + (0 .. dest->len)); */
static void
system_read_file(const char *pathname, te_string *dest)
{
    FILE *f = fopen(pathname, "r");
    char buf[1024];
    int err;
    bool failed;

    if (f == NULL)
    {
        TEST_SKIP("Cannot open '%s': %r",
                  pathname, te_rc_os2te(errno));
    }

    /*@ loop invariant te_fc_string_init(dest);
        loop invariant dest->ptr == \null ==> dest->len == 0;
        loop invariant dest->ptr != \null ==> te_fc_string_set(dest) &&
          \valid_read(dest->ptr + (0 .. dest->len));
        loop assigns *dest, te_fc_file_left, errno, te_fc_jump, err,
                     failed, buf[0 .. 1023];
        loop variant te_fc_file_left; */
    while (true)
    {
        size_t actual = fread(buf, 1, sizeof(buf), f);

        if (actual == 0)
        {
            err = errno;
            failed = ferror(f) != 0;
            fclose(f);
            if (failed)
            {
                /*@ assert defect: failed; */
                TEST_VERDICT("Cannot read from '%s': %r",
                             pathname, te_rc_os2te(err));
            }
            break;
        }

        te_string_append_buf(dest, buf, actual);
    }
    if (dest->ptr == NULL)
        TEST_SKIP("There is nothing in '%s'", pathname);
    te_string_chop(dest, "\n");
}

int
main(int argc, char **argv)
{
    te_string inbuf = TE_STRING_INIT;
    te_string expected = TE_STRING_INIT;
    const char *pathname = NULL;
    te_errno chk_rc;

    TEST_START;
    TEST_GET_STRING_PARAM(pathname);

    TEST_STEP("Reading a file via system functions");
    system_read_file(pathname, &expected);

    TEST_STEP("Reading from a file via TE");
    CHECK_RC(te_file_read_string(&inbuf, false, 0, "%s", pathname));

    if (!te_compare_bufs(expected.ptr, expected.len, 1,
                         inbuf.ptr, inbuf.len, TE_LL_ERROR))
    {
        /*@ assert defect: inbuf.len != expected.len ||
              !te_fc_same_bytes(expected.ptr, expected.len, 1, inbuf.ptr); */
        TEST_VERDICT("The contents of file being read is different "
                     "from written");
    }

    /*@ assert objective_read: inbuf.len == expected.len &&
          te_fc_same_bytes(expected.ptr, expected.len, 1, inbuf.ptr); */

    TEST_STEP("Checking for maxsize limit");
    chk_rc = te_file_read_string(&inbuf, false, inbuf.len / 2, "%s",
                                 pathname);
    if (chk_rc != TE_EFBIG)
    {
        /*@ assert defect: chk_rc != TE_EFBIG; */
        TEST_VERDICT("The maximum size of a file is not detected: %r", chk_rc);
    }
    if (inbuf.len != expected.len)
    {
        /*@ assert defect: inbuf.len != expected.len; */
        TEST_VERDICT("Buffer not rewound after error");
    }

    /*@ assert objective: chk_rc == TE_EFBIG &&
          inbuf.len == expected.len; */

    TEST_SUCCESS;

cleanup:

    te_string_free(&expected);
    te_string_free(&inbuf);

    TEST_END;
}

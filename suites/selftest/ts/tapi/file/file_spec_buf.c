/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2025 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI File Test Suite
 *
 * Generate a file according to a given spec.
 */

/** @page file_spec_buf Test for creating a file with randomized content.
 *
 * @objective Test that generating files by a given spec works properly.
 *
 * @param minlen     Minimum length of a random chunk
 * @param maxlen     Maximum length of a random chunk
 * @param minrepeat  Minimum number of chunks
 * @param maxrepeat  Maximum number of chunks
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME    "file_spec_buf"

#include "file_suite.h"
#include <ctype.h>

#define CUT_LINE "-8<-"
#define LINE_PREFIX ">>> "
#define GARBAGE "--- should be omitted ---"

/*@ requires te_fc_str(ta) && te_fc_str(filename);
    assigns te_fc_jump; */
static void
make_chunks(const char *ta, const char *filename,
            size_t minlen, size_t maxlen,
            size_t minrepeat, size_t maxrepeat)
{
    tapi_file_chunk_spec subchunks[] = {
        {
            .kind = TAPI_FILE_CHUNK_SPEC_KIND_LITERAL,
            .maxlen = sizeof(LINE_PREFIX) - 1,
            .u = {.spec = LINE_PREFIX GARBAGE},
        },
        {
            .kind = TAPI_FILE_CHUNK_SPEC_KIND_PATTERN,
            .minlen = minlen,
            .maxlen = maxlen,
            .u = {.spec = "([0-9a-fA-F])\n"},
        },
        {.kind = TAPI_FILE_CHUNK_SPEC_KIND_END}
    };
    tapi_file_chunk_spec chunks[] = {
        {
            .kind = TAPI_FILE_CHUNK_SPEC_KIND_LITERAL,
            .minlen = maxlen,
            .u = {.spec = CUT_LINE},
        },
        {
            .kind = TAPI_FILE_CHUNK_SPEC_KIND_LITERAL,
            .u = {.spec = "\n"},
        },
        {
            .kind = TAPI_FILE_CHUNK_SPEC_KIND_COMPOUND,
            .minlen = minrepeat,
            .maxlen = maxrepeat,
            .u = {.nested = subchunks},
        },
        {.kind = TAPI_FILE_CHUNK_SPEC_KIND_END}
    };

    CHECK_RC(tapi_file_create_by_spec_ta(ta, filename, chunks));
}

/* Number of lines after the first one */
/*@ ghost size_t lines_seen; */

/*@ requires te_fc_result_str(content);
    requires minrepeat <= maxrepeat < SIZE_MAX;
    assigns te_fc_jump, lines_seen, te_fc_pool[..];
    ensures minrepeat <= lines_seen <= maxrepeat; */
static void
validate_chunks(char *content, size_t minlen, size_t maxlen,
                size_t minrepeat, size_t maxrepeat)
{
    char *line;
    size_t n;
    bool first_ok;

    strtok(content, "\n");

    first_ok = te_compare_bufs(CUT_LINE, sizeof(CUT_LINE) - 1,
                               maxlen / (sizeof(CUT_LINE) - 1),
                               content, strlen(content), 0);
    if (!first_ok)
    {
        /*@ assert defect: !first_ok; */
        TEST_VERDICT("Wrong first line: %s", content);
    }

    /*@ loop invariant 0 <= n <= maxrepeat;
        loop invariant line == \null || te_fc_result_str(line);
        loop assigns line, n, te_fc_pool[..];
        loop variant maxrepeat - n; */
    for (line = strtok(NULL, "\n"), n = 0; line != NULL;
         line = strtok(NULL, "\n"), n++)
    {
        const char *no_prefix;
        const char *garbage;
        size_t line_len;

        if (n >= maxrepeat)
        {
            /*@ assert defect: n + 1 > maxrepeat; */
            TEST_VERDICT("Too many lines");
        }
        no_prefix = te_str_strip_prefix(line, LINE_PREFIX);
        if (no_prefix == NULL)
        {
            /*@ assert defect: no_prefix == \null; */
            TEST_VERDICT("Invalid line prefix");
        }
        garbage = te_str_strip_prefix(no_prefix, GARBAGE);
        if (garbage != NULL)
        {
            /*@ assert defect: garbage != \null; */
            TEST_VERDICT("Garbage at the beginning");
        }
        line_len = strlen(no_prefix) + 1;
        if (line_len < minlen)
        {
            /*@ assert defect: strlen(no_prefix) + 1 < minlen; */
            TEST_VERDICT("Line too short");
        }
        if (line_len > maxlen)
        {
            /*@ assert defect: strlen(no_prefix) + 1 > maxlen; */
            TEST_VERDICT("Line too long");
        }
        /*@ assert objective_line: minlen <= strlen(no_prefix) + 1 <= maxlen; */

        //@ ghost size_t off = 0;
        /*@ loop invariant 0 <= off <= strlen(\at(no_prefix, LoopEntry));
            loop invariant no_prefix == \at(no_prefix, LoopEntry) + off;
            loop assigns no_prefix, off;
            loop variant strlen(\at(no_prefix, LoopEntry)) - off; */
        for (; *no_prefix != '\0'; no_prefix++)
        {
            if (!isxdigit(*no_prefix))
            {
                /*@ assert defect: *no_prefix != 0; */
                TEST_VERDICT("Illegal character: %x", *no_prefix);
            }
            //@ ghost off++;
        }
    }
    //@ ghost lines_seen = n;
    if (n < minrepeat)
    {
        /*@ assert defect: n < minrepeat; */
        TEST_VERDICT("Too few lines");
    }
}

int
main(int argc, char **argv)
{
    te_string rfile = TE_STRING_INIT;
    char *content = NULL;
    rcf_rpc_server *pco_iut = NULL;
    size_t minlen;
    size_t maxlen;
    size_t minrepeat;
    size_t maxrepeat;

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_UINT_PARAM(minlen);
    TEST_GET_UINT_PARAM(maxlen);
    TEST_GET_UINT_PARAM(minrepeat);
    TEST_GET_UINT_PARAM(maxrepeat);

    /*@ admit params: minrepeat <= maxrepeat < SIZE_MAX; */

    TEST_STEP("Generate the file and put it onto TA");
    tapi_file_make_name(&rfile);
    make_chunks(pco_iut->ta, rfile.ptr, minlen, maxlen, minrepeat, maxrepeat);

    TEST_STEP("Verifying the file");
    CHECK_RC(tapi_file_read_ta(pco_iut->ta, rfile.ptr, &content));
    validate_chunks(content, minlen, maxlen, minrepeat, maxrepeat);

    /*@ assert objective: minrepeat <= lines_seen <= maxrepeat; */
    TEST_SUCCESS;

cleanup:

    if (rfile.ptr != NULL)
        CLEANUP_CHECK_RC(tapi_file_ta_unlink_fmt(pco_iut->ta, "%s", rfile.ptr));

    free(content);
    te_string_free(&rfile);

    TEST_END;
}

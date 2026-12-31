/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2025 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief TAPI Job filters test: UTF-8 strings
 *
 * TAPI Job filters test: UTF-8 strings
 */

/** @page filters-utf8 Testing filters on UTF-8 strings
 *
 * @objective Verify that TAPI Job can handle UTF-8 data properly.
 *
 * @param minlen                 Mininum length of a random chunk.
 * @param maxlen                 Maximum length of a random chunk.
 * @param block_size             Block size of the output.
 * @param utf8_len               Length of encoded UTF-8 sequences
 *                               (must be either 2, 3 or 4).
 *
 * @par Scenario:
 *
 */

#define TE_TEST_NAME "filters/utf8"

#include "filters_suite.h"
#include "tapi_file.h"

/*@ assigns \nothing;
    ensures \result == \null || te_fc_str(\result); */
static const char *
get_utf8_spec(unsigned int utf8_len)
{
    switch (utf8_len)
    {
        case 2:
            return "[\xC2-\xDF][\x80-\xBF]";
        case 3:
            return "[\xE2-\xEC][\xA0-\xBF][\x80-\xBF]";
        case 4:
            return "[\xF1-\xF4][\x80-\x8F][\x80-\xBF][\x80-\xBF]";
        default:
            return NULL;
    }
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    tapi_job_factory_t *factory = NULL;
    size_t minlen;
    size_t maxlen;
    size_t block_size;
    unsigned int utf8_len;
    tapi_job_t *dd_job = NULL;
    tapi_job_channel_t *filter_handle = NULL;
    const char *spec;
    size_t pre_len;
    size_t needle_len;
    size_t post_len;
    char *needle = NULL;

    te_string rfile = TE_STRING_INIT;
    te_string matched = TE_STRING_INIT;
    te_string re = TE_STRING_INIT;

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_UINT_PARAM(minlen);
    TEST_GET_UINT_PARAM(maxlen);
    TEST_GET_UINT_PARAM(block_size);
    TEST_GET_UINT_PARAM(utf8_len);

    /*@ admit params: 2 <= utf8_len <= 4 && minlen <= maxlen <= INT_MAX &&
          utf8_len <= minlen; */

    TEST_STEP("Initialize factory");
    CHECK_RC(tapi_job_factory_rpc_create(pco_iut, &factory));

    TEST_STEP("Create the data file");

    tapi_file_make_name(&rfile);
    CHECK_NOT_NULL(spec = get_utf8_spec(utf8_len));

    /*
     * All of the pre block, the needle and the post block must hold
     * a whole number of UTF-8 characters.
     */
    pre_len = te_rand_unsigned_div(minlen, maxlen, utf8_len, 0);
    needle_len = te_rand_unsigned_div(minlen, maxlen, utf8_len, 0);
    post_len = te_rand_unsigned_div(minlen, maxlen, utf8_len, 0);

    CHECK_NOT_NULL(needle = te_make_spec_buf(needle_len, needle_len, NULL,
                                             spec));
    te_string_append(&re, "(*UTF)%.*s", (int)needle_len, needle);

    CHECK_RC(tapi_file_create_by_spec_ta(
                 pco_iut->ta, rfile.ptr,
                 (const tapi_file_chunk_spec[]){
                     {
                         .kind = TAPI_FILE_CHUNK_SPEC_KIND_PATTERN,
                         .minlen = pre_len,
                         .maxlen = pre_len,
                         .u = {.spec = spec},
                     },
                     {
                         .kind = TAPI_FILE_CHUNK_SPEC_KIND_LITERAL,
                         /* There is no NUL at the end of the needle */
                         .maxlen = needle_len,
                         .u = {.spec = needle},
                     },
                     {
                         .kind = TAPI_FILE_CHUNK_SPEC_KIND_PATTERN,
                         .minlen = post_len,
                         .maxlen = post_len,
                         .u = {.spec = spec},
                     },
                     {.kind = TAPI_FILE_CHUNK_SPEC_KIND_END}
                 }));

    TEST_STEP("Create data dumping job");

    CHECK_RC(filters_create_dd_job(factory, rfile.ptr, block_size, re.ptr,
                                   &dd_job, &filter_handle));
    /*@ assert created: dd_job != \null && te_fc_job_usable(dd_job) &&
          dd_job->te_fc_state == TE_FC_LIVE &&
          dd_job->te_fc_factory == factory &&
          factory->te_fc_state == TE_FC_LIVE && filter_handle != \null; */

    TEST_STEP("Start the job");
    CHECK_RC(tapi_job_start(dd_job));

    TEST_STEP("Get the matching output");
    filters_check_job(dd_job, filter_handle, needle, needle_len, &matched);

    /*@ assert objective: matched.len == needle_len &&
          te_fc_same_bytes(needle, needle_len, 1, matched.ptr); */
    TEST_SUCCESS;

cleanup:
    CLEANUP_CHECK_RC(tapi_job_destroy(dd_job, -1));
    tapi_job_factory_destroy(factory);
    free(needle);
    te_string_free(&re);
    te_string_free(&matched);
    te_string_free(&rfile);

    TEST_END;
}

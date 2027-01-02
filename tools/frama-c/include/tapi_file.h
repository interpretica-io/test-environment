/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: files on Test Agents
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_FILE_H__
#define __TE_FC_TAPI_FILE_H__

#include_next "tapi_file.h"

#include <te_framac.h>
#include <te_string.h>

/*@ requires initialised: dest == \null || te_fc_string_init(dest);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_result_str(\result);
    ensures dest != \null ==>
      te_fc_string_set(dest) && \result == dest->ptr; */
extern char *tapi_file_make_name(te_string *dest);

/*@ requires initialised: dest == \null || te_fc_string_init(dest);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_result_str(\result);
    ensures dest != \null ==>
      te_fc_string_set(dest) && \result == dest->ptr; */
extern char *tapi_file_make_pathname(te_string *dest);

/*@ requires initialised: dest == \null || te_fc_string_init(dest);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_result_str(\result);
    ensures dest != \null ==>
      te_fc_string_set(dest) && \result == dest->ptr; */
extern char *tapi_file_make_custom_pathname(te_string *dest,
                                            const char *dirname,
                                            const char *suffix);

/*@ assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *tapi_file_create_pattern(size_t len, char c);

/*@ requires te_fc_str(ta);
    requires te_fc_str(filename);
    requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern te_errno tapi_file_create_ta(const char *ta, const char *filename,
                                    const char *fmt, ...);

/*@ requires te_fc_str(ta);
    requires te_fc_str(filename);
    requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern te_errno tapi_file_append_ta(const char *ta, const char *filename,
                                    const char *fmt, ...);

/*@ requires te_fc_str(ta);
    requires te_fc_str(filename);
    requires \valid(pbuf);
    assigns *pbuf;
    ensures \result != 0 ==> *pbuf == \old(*pbuf);
    ensures \result == 0 ==>
      te_fc_result_str(*pbuf) && strlen(*pbuf) < SIZE_MAX;
    ensures \result == 0 ==> te_fc_result_text(*pbuf); */
extern te_errno tapi_file_read_ta(const char *ta, const char *filename,
                                  char **pbuf);

/*@ requires ta_src == \null || te_fc_str(ta_src);
    requires te_fc_str(src);
    requires ta_dst == \null || te_fc_str(ta_dst);
    requires te_fc_str(dst);
    assigns \nothing; */
extern te_errno tapi_file_copy_ta(const char *ta_src, const char *src,
                                  const char *ta_dst, const char *dst);

/*@ requires te_fc_str(ta);
    requires fmt_not_null: te_fc_str(path_fmt);
    assigns \nothing; */
extern te_errno tapi_file_ta_unlink_fmt(const char *ta,
                                        const char *path_fmt, ...);

/*@ requires len == 0 || \valid(buf + (0 .. len - 1));
    assigns buf[0 .. len - 1];
    ensures \result == \null || te_fc_result_str(\result); */
extern char *tapi_file_create(size_t len, char *buf, bool random);

/* The mock of unlink() from libc demands a literal it knows */
/*@ requires te_fc_str(path);
    assigns \result, errno; */
extern int te_fc_unlink(const char *path);
#define unlink(path_) te_fc_unlink(path_)

/*@ requires ta == \null || te_fc_str(ta);
    requires te_fc_str(filename);
    requires \valid_read(specs);
    assigns \nothing; */
extern te_errno tapi_file_create_by_spec_ta(const char *ta,
                                            const char *filename,
                                            const tapi_file_chunk_spec *specs);

/*@ requires ta == \null || te_fc_str(ta);
    requires te_fc_str(template);
    requires fmt_not_null: te_fc_str(filename_fmt);
    assigns \nothing; */
extern te_errno tapi_file_expand_kvpairs(const char *ta,
                                         const char *template,
                                         const char *posargs
                                         [TE_EXPAND_MAX_POS_ARGS],
                                         const te_kvpair_h *kvpairs,
                                         const char *filename_fmt, ...);

/*@ requires initialised: dest == \null || te_fc_string_init(dest);
    requires te_fc_str(ta);
    requires relname == \null || te_fc_str(relname);
    assigns dest->ptr, dest->size, dest->len;
    ensures dest != \null ==> te_fc_string(dest);
    ensures \result == \null || te_fc_result_str(\result);
    ensures dest != \null && \result != \null ==>
      te_fc_string_set(dest) && \result == dest->ptr; */
extern char *tapi_file_resolve_ta_pathname(te_string *dest,
                                           const char *ta,
                                           tapi_cfg_base_ta_dir base_dir,
                                           const char *relname);

#endif /* !__TE_FC_TAPI_FILE_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: files of the Engine
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_FILE_H__
#define __TE_FC_TE_FILE_H__

#include_next "te_file.h"

#include "te_framac.h"

#include "te_string.h"

/* On success there is a string, though it may be empty */
/*@ requires initialised: te_fc_string_init(dest);
    requires fmt_not_null: te_fc_str(path_fmt);
    assigns dest->ptr, dest->size, dest->len;
    ensures te_fc_string_init(dest);
    ensures \result == 0 ==> te_fc_string_set(dest) &&
      \valid(dest->ptr + (0 .. dest->len)); */
extern te_errno te_file_read_string(te_string *dest, bool binary,
                                    size_t maxsize,
                                    const char *path_fmt, ...);

/*@ requires te_fc_string_init(src);
    requires src->len == 0 || \valid_read(src->ptr + (0 .. src->len - 1));
    requires fmt_not_null: te_fc_str(path_fmt);
    assigns \nothing; */
extern te_errno te_file_write_string(const te_string *src, size_t fitlen,
                                     int flags, mode_t mode,
                                     const char *path_fmt, ...);

/*@ requires prefix_not_null: te_fc_str(prefix_format);
    requires suffix == \null || te_fc_str(suffix);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_file_create_unique(const char *prefix_format,
                                   const char *suffix, ...);

/* It aborts if the pattern matches, but has not exactly one asterisk */
/*@ requires te_fc_str(filename) && te_fc_str(pattern);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_file_extract_glob(const char *filename, const char *pattern,
                                  bool basename);

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern te_errno te_unlink_fmt(const char *fmt, ...);

/*@ requires fmt_not_null: te_fc_str(path_fmt);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_readlink_fmt(const char *path_fmt, ...);

/* The one of libc has no contract */
/*@ requires te_fc_str(template) && \valid(template + (0 .. strlen(template)));
    assigns template[0 .. strlen(template) - 1];
    ensures \result == \null || \result == template;
    ensures te_fc_str(template); */
extern char *te_fc_mkdtemp(char *template);
#define mkdtemp(template_) te_fc_mkdtemp(template_)

/* The contract of libc does not tell that errno is changed */
/*@ requires te_fc_str(path);
    assigns \result, errno;
    ensures \result >= -1; */
extern long te_fc_pathconf(const char *path, int name);
#define pathconf(path_, name_) te_fc_pathconf(path_, name_)

#endif /* !__TE_FC_TE_FILE_H__ */

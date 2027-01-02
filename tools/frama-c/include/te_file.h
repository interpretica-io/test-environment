/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: files of the Engine
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TE_FILE_H__
#define __TE_FC_TE_FILE_H__

#include_next "te_file.h"

#include <stdio.h>
#include <errno.h>

#include <te_framac.h>

#include <te_string.h>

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
    ensures \result == \null || te_fc_result_str(\result);
    ensures \result == \null || te_fc_result_text(\result); */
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
    ensures te_fc_str(template);
    ensures \old(valid_read_string(template)) ==>
      valid_read_string(template); */
extern char *te_fc_mkdtemp(char *template);
#define mkdtemp(template_) te_fc_mkdtemp(template_)

/* The contract of libc does not tell that errno is changed */
/*@ requires te_fc_str(path);
    assigns \result, errno;
    ensures \result >= -1; */
extern long te_fc_pathconf(const char *path, int name);
#define pathconf(path_, name_) te_fc_pathconf(path_, name_)

/*@ requires \valid(total);
    requires te_fc_str(dirname);
    requires pattern_fmt == \null || te_fc_str(pattern_fmt);
    assigns *total;
    ensures *total >= 0; */
extern te_errno te_fc_scandir_open(int *total, const char *dirname,
                                   const char *pattern_fmt, ...);

/*@ assigns \nothing;
    ensures pattern_fmt == \null ==> \result == \null;
    ensures pattern_fmt != \null ==> te_fc_result_str(\result); */
extern const char *te_fc_scandir_pattern(const char *pattern_fmt, ...);

/* That it starts with the name of the directory is what tests check */
/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_fc_scandir_path(int i);

/* It calls the function itself, see te_string_process_lines() */
#define te_file_scandir(dirname_, cb_func_, opaque_, pattern_fmt_...) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ =                                        \
            te_fc_scandir_open(&te_fc_total_, dirname_, pattern_fmt_); \
        const char *te_fc_pattern_ = te_fc_scandir_pattern(pattern_fmt_); \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = cb_func_(te_fc_pattern_,                    \
                                 te_fc_scandir_path(te_fc_calls_),  \
                                 opaque_);                          \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_ == TE_EOK ? 0 : te_fc_rc_;                        \
    })

/* What is found and where is not promised, there is a test of it */
/*@ requires te_fc_str(filename);
    requires path == \null || te_fc_str(path);
    requires basename == \null || te_fc_str(basename);
    requires resolved == \null || \valid(resolved);
    assigns *resolved;
    ensures resolved != \null ==> *resolved == \old(*resolved) ||
      *resolved == \null || te_fc_result_str(*resolved); */
extern te_errno te_file_resolve_pathname(const char *filename,
                                         const char *path, int mode,
                                         const char *basename,
                                         char **resolved);

/*@ requires te_fc_str(path);
    assigns \nothing; */
extern te_errno te_file_check_executable(const char *path);

/* It is NULL if there is no name in the path */
/*@ requires pathname == \null || te_fc_str(pathname);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_basename(const char *pathname);

/*
 * Only the case when a new string is made, it is the only one that tests need
 */
/*@ requires new_string: result == \null;
    requires dirname == \null || te_fc_str(dirname);
    requires path == \null || te_fc_str(path);
    requires suffix == \null || te_fc_str(suffix);
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *te_file_join_filename(te_string *result, const char *dirname,
                                   const char *path, const char *suffix);

/** How much is left in the file being read: files are finite */
extern size_t te_fc_file_left;

/* The mock from libc demands a literal it knows */
/*@ requires te_fc_str(path) && te_fc_str(mode);
    assigns te_fc_file_left, errno;
    ensures \result == \null || \valid(\result); */
extern FILE *te_fc_fopen(const char *path, const char *mode);
#define fopen(path_, mode_) te_fc_fopen(path_, mode_)

/* What is in a stream is not modelled, only how much is left in it */
/*@ requires \valid(stream);
    assigns te_fc_file_left, errno; */
extern void te_fc_rewind(FILE *stream);
#define rewind(stream_) te_fc_rewind(stream_)

/*@ requires \valid(stream);
    requires \valid((char *)ptr + (0 .. size * nmemb - 1));
    requires bytes_only: size == 1;
    assigns ((char *)ptr)[0 .. size * nmemb - 1], te_fc_file_left, errno;
    ensures \result <= nmemb;
    ensures \result <= \old(te_fc_file_left);
    ensures te_fc_file_left == \old(te_fc_file_left) - \result; */
extern size_t te_fc_fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
#define fread(args_...) te_fc_fread(args_)

/*@ requires te_fc_str(path) && bufsize > 0;
    requires \valid(buffer + (0 .. bufsize - 1));
    assigns buffer[0 .. bufsize - 1];
    ensures \result == 0 ==> te_fc_str(buffer); */
extern te_errno te_file_read_text(const char *path, char *buffer,
                                  size_t bufsize);

#endif /* !__TE_FC_TE_FILE_H__ */

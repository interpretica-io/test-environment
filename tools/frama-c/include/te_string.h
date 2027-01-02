/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: dynamic strings
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_STRING_H__
#define __TE_FC_STRING_H__

#define te_string_reset te_fc_real_te_string_reset
#define te_string_move  te_fc_real_te_string_move
#define te_string_value te_fc_real_te_string_value
#define te_string_cut te_fc_real_te_string_cut
#define te_string_cut_beginning te_fc_real_te_string_cut_beginning
#define te_substring_invalidate te_fc_real_te_substring_invalidate
#define te_substring_is_valid te_fc_real_te_substring_is_valid
#define te_substring_past_end te_fc_real_te_substring_past_end
#include_next "te_string.h"
#undef te_substring_invalidate
#undef te_substring_is_valid
#undef te_substring_past_end
#undef te_string_cut
#undef te_string_cut_beginning
#undef te_string_reset
#undef te_string_move
#undef te_string_value

#include <te_framac.h>
#include <te_vector.h>

/**
 * An initialised string with memory of its own. Strings over a buffer of
 * the caller (TE_STRING_BUF_INIT() and the like) are not modelled.
 */
#define te_fc_string_init(s_) \
    (\valid(s_) && !(s_)->ext_buf && \
     (s_)->free_func == &te_string_free_heap)

/** The same with known contents */
#define te_fc_string(s_) \
    (te_fc_string_init(s_) && \
     ((s_)->ptr == \null || valid_read_string((s_)->ptr)))

/** The same after something was put into it */
#define te_fc_string_set(s_) \
    (te_fc_string(s_) && te_fc_result_str((s_)->ptr))

/*@ requires initialised: te_fc_string_init(str);
    requires fmt_not_null: te_fc_str(fmt);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern void te_string_append(te_string *str, const char *fmt, ...);

/*@ requires initialised: te_fc_string_init(str);
    requires fmt_not_null: te_fc_str(fmt);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern te_errno te_string_append_chk(te_string *str, const char *fmt, ...);

/*@ requires initialised: str == \null || te_fc_string_init(str);
    requires buf == \null || len == 0 || \valid_read(buf + (0 .. len - 1));
    assigns str->ptr, str->size, str->len;
    ensures str != \null && len == 0 ==>
      str->ptr == \old(str->ptr) && str->len == \old(str->len);
    ensures str != \null && len > 0 ==>
      te_fc_string_set(str) && str->len == \old(str->len) + len &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern te_errno te_string_append_buf(te_string *str, const char *buf,
                                     size_t len);

/*@ requires initialised: te_fc_string_init(str);
    assigns str->ptr, str->size;
    ensures te_fc_string_init(str);
    ensures \result == 0;
    ensures \old(str->size) < size ==>
      str->ptr != \null && \valid(str->ptr + (0 .. size - 1));
    ensures \old(str->size) >= size ==> str->ptr == \old(str->ptr); */
extern te_errno te_string_reserve(te_string *str, size_t size);

/*@ requires initialised: te_fc_string_init(str);
    assigns str->ptr, str->len;
    ensures str->len == 0;
    ensures te_fc_string(str);
    ensures \old(str->ptr) == \null <==> str->ptr == \null;
    ensures str->ptr != \null ==> te_fc_result_str(str->ptr); */
extern void te_string_reset(te_string *str);

/*@ requires initialised: str == \null || te_fc_string_init(str);
    assigns str->ptr, str->size, str->len;
    ensures str != \null ==>
      str->ptr == \null && str->size == 0 && str->len == 0; */
extern void te_string_free(te_string *str);

/*@ requires initialised: str == \null || te_fc_string(str);
    assigns \nothing;
    ensures \result != \null && valid_read_string(\result);
    ensures str != \null && str->ptr != \null ==> \result == str->ptr; */
extern const char *te_string_value(const te_string *str);

/*@ requires \valid(dest);
    requires initialised: te_fc_string(src);
    requires \separated(dest, src);
    assigns *dest, src->ptr, src->size, src->len;
    ensures *dest == \old(src->ptr);
    ensures src->ptr == \null && src->size == 0 && src->len == 0; */
extern void te_string_move(char **dest, te_string *src);

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *te_string_fmt(const char *fmt, ...);

/* An empty buffer appends nothing */
/*@ requires initialised: te_fc_string_init(str);
    requires len == 0 || \valid_read(bytes + (0 .. len - 1));
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures str->ptr != \null ==> te_fc_string_set(str); */
extern void te_string_encode_base64(te_string *str, size_t len,
                                    const uint8_t *bytes, bool url_safe);

/* A part of the result may be there after a failure */
/*@ requires initialised: te_fc_string_init(str);
    requires te_fc_str(base64str);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures str->ptr != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern te_errno te_string_decode_base64(te_string *str,
                                        const char *base64str);

/*@ requires te_fc_string_init(str);
    assigns \nothing;
    ensures \result >= 0; */
extern int te_fc_lines_total(const te_string *str);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern char *te_fc_line(int i);

/* How much is left is what tests check */
/*@ requires te_fc_string_init(str);
    assigns str->ptr, str->len;
    ensures te_fc_string(str);
    ensures \old(str->ptr) == \null <==> str->ptr == \null;
    ensures str->ptr != \null ==> te_fc_result_str(str->ptr); */
extern void te_fc_lines_cut(te_string *str);

/*
 * It calls the function for some lines, how many is not promised. The test
 * tells what the function changes and what is true before and after the call
 * as TE_FC_CB_ASSIGNS and TE_FC_CB_INVARIANT, like for tapi_cache_find().
 */
#define te_string_process_lines(str_, complete_, cb_func_, opaque_) \
    ({                                                              \
        te_string *te_fc_lines_ = (str_);                           \
        int te_fc_total_ = te_fc_lines_total(te_fc_lines_);         \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ = 0;                                     \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = cb_func_(te_fc_line(te_fc_calls_), opaque_); \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_lines_cut(te_fc_lines_);                              \
        te_fc_rc_ == TE_EOK ? 0 : te_fc_rc_;                        \
    })

/*
 * What is in the string after a replacement and how long it is, is not
 * promised: there is a test of it
 */
/*@ requires initialised: te_fc_string_init(str);
    requires buf == \null || buf_len == 0 ||
      \valid_read(buf + (0 .. buf_len - 1));
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures \old(str->ptr) != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern void te_string_replace_buf(te_string *str,
                                  size_t seg_start, size_t seg_len,
                                  const char *buf, size_t buf_len);

/*@ requires initialised: te_fc_string_init(str);
    requires fmt == \null || te_fc_str(fmt);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures \old(str->ptr) != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern size_t te_string_replace(te_string *str,
                                size_t seg_start, size_t seg_len,
                                const char *fmt, ...);

/*@ requires initialised: te_fc_string_init(str);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures \old(str->ptr) != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern void te_string_cut(te_string *str, size_t len);

/*@ requires initialised: te_fc_string_init(str);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures \old(str->ptr) != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern void te_string_cut_beginning(te_string *str, size_t len);

/*
 * What is in the string is not promised. Nothing is added for an empty
 * argument, so there may be no string at all: use te_string_value().
 */
/*@ requires initialised: te_fc_string_init(str);
    requires te_fc_str(arg);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string(str); */
extern void te_string_append_escape_uri(te_string *str,
                                        te_string_uri_escape_mode mode,
                                        const char *arg);

/*@ requires initialised: te_fc_string_init(str);
    requires \valid_read(strvec);
    requires strvec->element_size == sizeof(char *);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string(str); */
extern void te_string_join_uri_path(te_string *str, const te_vec *strvec);

/*@ requires initialised: te_fc_string_init(str);
    requires scheme == \null || te_fc_str(scheme);
    requires userinfo == \null || te_fc_str(userinfo);
    requires host == \null || te_fc_str(host);
    requires path == \null || te_fc_str(path);
    requires query == \null || te_fc_str(query);
    requires frag == \null || te_fc_str(frag);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string(str); */
extern void te_string_build_uri(te_string *str, const char *scheme,
                                const char *userinfo, const char *host,
                                uint16_t port, const char *path,
                                const char *query, const char *frag);

/*@ requires initialised: te_fc_string_init(str);
    requires te_fc_str(src);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_init(str);
    ensures padlen > 0 || \old(str->ptr) != \null ==>
      te_fc_string_set(str); */
extern void te_string_add_centered(te_string *str, const char *src,
                                   size_t padlen, char padchar);

/*@ requires size == 0 || \valid_read(data + (0 .. size - 1));
    assigns \nothing;
    ensures \result == \null || te_fc_result_str(\result); */
extern char *raw2string(const uint8_t *data, size_t size);

/*@ requires initialised: te_fc_string_init(str);
    requires te_fc_str(arg);
    assigns str->ptr, str->size, str->len;
    ensures te_fc_string_set(str);
    ensures \result == 0; */
extern te_errno te_string_append_shell_arg_as_is(te_string *str,
                                                 const char *arg);

/* How much is left is what tests check */
/*@ requires initialised: te_fc_string_init(str);
    requires te_fc_str(trail);
    assigns str->ptr, str->len;
    ensures str->len <= \old(str->len);
    ensures te_fc_string_init(str);
    ensures \old(str->ptr) == \null <==> str->ptr == \null;
    ensures str->ptr != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern void te_string_chop(te_string *str, const char *trail);

/** A substring, the string itself may be read only */
#define te_fc_substring(s_) \
    (\valid(s_) && \valid_read((s_)->base) && \
     ((s_)->base->ptr == \null || te_fc_str((s_)->base->ptr)))

/** A substring of a string which can be changed */
#define te_fc_substring_rw(s_) \
    (\valid(s_) && te_fc_string((s_)->base) && \
     \separated((s_), (s_)->base))

/**
 * What a function for substrings returned last. What it has to be is not
 * promised, since there is a test of it.
 */
extern long long te_fc_substring_res;

/*@ requires te_fc_substring(substr);
    assigns substr->start, substr->len; */
extern void te_substring_invalidate(te_substring_t *substr);

/*@ requires te_fc_substring(substr);
    assigns te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_is_valid(const te_substring_t *substr);

/*@ requires te_fc_substring(substr);
    assigns te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_past_end(const te_substring_t *substr);

/*@ requires te_fc_substring(substr);
    requires te_fc_substring(substr2);
    assigns te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern int te_substring_compare(const te_substring_t *substr,
                                const te_substring_t *substr2);

/*@ requires te_fc_substring(substr);
    requires str == \null || te_fc_str(str);
    assigns te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern int te_substring_compare_str(const te_substring_t *substr,
                                    const char *str);

/*@ requires te_fc_substring(substr);
    requires te_fc_str(str);
    assigns substr->start, substr->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_find(te_substring_t *substr,
                              const char *str);

/*@ requires te_fc_substring(substr);
    requires te_fc_str(cset);
    assigns substr->start, substr->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern char te_substring_span(te_substring_t *substr,
                              const char *cset,
                              bool inverted);

/*@ requires te_fc_substring(substr);
    assigns substr->start, substr->len; */
extern size_t te_substring_skip(te_substring_t *substr,
                                char skip,
                                size_t at_most);

/*@ requires te_fc_substring(substr);
    requires te_fc_str(prefix);
    assigns substr->start, substr->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_strip_prefix(te_substring_t *substr,
                                      const char *prefix);

/*@ requires te_fc_substring(substr);
    requires te_fc_str(suffix);
    assigns substr->start, substr->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_strip_suffix(te_substring_t *substr,
                                      const char *suffix);

/*@ requires te_fc_substring(substr);
    requires \valid(suffix_val);
    assigns substr->start, substr->len, te_fc_substring_res,
            *suffix_val;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_strip_uint_suffix(te_substring_t *substr,
                                           uintmax_t *suffix_val);

/*@ requires te_fc_substring(substr);
    assigns substr->start, substr->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res; */
extern bool te_substring_advance(te_substring_t *substr);

/* WP does not use contracts of variadic functions */
/*@ requires te_fc_substring_rw(substr);
    requires fmt == \null || te_fc_str(fmt);
    assigns substr->start, substr->len, substr->base->ptr,
            substr->base->size, substr->base->len;
    ensures te_fc_string_set(substr->base) &&
      \valid_read(substr->base->ptr + (0 .. substr->base->len)); */
extern size_t te_fc_substring_modify(te_substring_t *substr,
                                     te_substring_mod_op op,
                                     const char *fmt);
#define te_substring_modify(substr_, op_, fmt_, args_...) \
    te_fc_substring_modify(substr_, op_, fmt_)

/*@ requires te_fc_substring_rw(substr);
    assigns substr->start, substr->len, substr->base->ptr,
            substr->base->size, substr->base->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res;
    ensures te_fc_string_set(substr->base) &&
      \valid_read(substr->base->ptr + (0 .. substr->base->len)); */
extern bool te_substring_insert_sep(te_substring_t *substr,
                                    char sep,
                                    bool at_bol);

/*@ requires te_fc_substring_rw(substr);
    requires te_fc_substring(src);
    requires \separated(substr->base, src->base) && \separated(substr, src);
    assigns substr->start, substr->len, substr->base->ptr,
            substr->base->size, substr->base->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res;
    ensures te_fc_string_set(substr->base) &&
      \valid_read(substr->base->ptr + (0 .. substr->base->len)); */
extern bool te_substring_copy(te_substring_t *substr,
                              const te_substring_t *src,
                              te_substring_mod_op op);

/*@ requires te_fc_string(str);
    requires te_fc_str(new) && te_fc_str(old);
    assigns str->ptr, str->size, str->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res;
    ensures \old(str->ptr) != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern bool te_string_replace_substring(te_string *str,
                                        const char *new,
                                        const char *old);

/*@ requires te_fc_string(str);
    requires te_fc_str(new) && te_fc_str(old);
    assigns str->ptr, str->size, str->len, te_fc_substring_res;
    ensures \result == te_fc_substring_res;
    ensures \old(str->ptr) != \null ==> te_fc_string_set(str) &&
      \valid_read(str->ptr + (0 .. str->len)); */
extern size_t te_string_replace_all_substrings(te_string *str,
                                               const char *new,
                                               const char *old);

#endif /* !__TE_FC_STRING_H__ */

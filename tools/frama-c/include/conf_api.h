/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: Configurator
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_CONF_API_H__
#define __TE_FC_CONF_API_H__

#include_next "conf_api.h"

#include "te_framac.h"

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int(int *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_bool(bool *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int8(int8_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint8(uint8_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int16(int16_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint16(uint16_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int32(int32_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint32(uint32_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int64(int64_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint64(uint64_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_double(double *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val);
    ensures \result == 0 && val != \null ==> te_fc_result_str(*val); */
extern te_errno cfg_get_string(char **val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int_sync(int *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_bool_sync(bool *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int8_sync(int8_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint8_sync(uint8_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int16_sync(int16_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint16_sync(uint16_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int32_sync(int32_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint32_sync(uint32_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_int64_sync(int64_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_uint64_sync(uint64_t *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val); */
extern te_errno cfg_get_double_sync(double *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires val == \null || \valid(val);
    assigns *val;
    ensures \result != 0 && val != \null ==> *val == \old(*val);
    ensures \result == 0 && val != \null ==> te_fc_result_str(*val); */
extern te_errno cfg_get_string_sync(char **val, const char *oid_fmt, ...);

/*
 * cfg_get_instance_fmt() takes the place for the value as void *. What it
 * points to is taken from the argument; other types than these are to be
 * read with the functions above.
 */
/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns \nothing; */
extern te_errno te_fc_cfg_probe(void *val, const char *oid_fmt, ...);

#define cfg_get_instance_fmt(type_, val_, fmt_...) \
    _Generic((val_),                                                \
             int *: cfg_get_int,                                    \
             bool *: cfg_get_bool,                                  \
             unsigned int *: cfg_get_uint32,                        \
             int64_t *: cfg_get_int64,                              \
             uint64_t *: cfg_get_uint64,                            \
             double *: cfg_get_double,                              \
             char **: cfg_get_string,                               \
             void *: te_fc_cfg_probe)((val_), fmt_)

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle; */
extern te_errno cfg_find_fmt(cfg_handle *p_handle, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle; */
extern te_errno cfg_find_str(const char *oid, cfg_handle *p_handle);

/*@ requires fmt_not_null: te_fc_str(ptrn_fmt);
    requires \valid(p_num) && \valid(p_set);
    assigns *p_num, *p_set;
    ensures \result != 0 ==> *p_num == 0 && *p_set == \null;
    ensures *p_num > 0 ==> \valid(*p_set + (0 .. *p_num - 1)); */
extern te_errno cfg_find_pattern_fmt(unsigned int *p_num, cfg_handle **p_set,
                                     const char *ptrn_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns \nothing; */
extern te_errno cfg_set_instance_fmt(cfg_val_type type, const void *val,
                                     const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns \nothing; */
extern te_errno cfg_set_instance_local_fmt(cfg_val_type type, const void *val,
                                           const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle; */
extern te_errno cfg_add_instance_fmt(cfg_handle *p_handle, cfg_val_type type,
                                     const void *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns \nothing; */
extern te_errno cfg_del_instance_fmt(bool with_children,
                                     const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns \nothing; */
extern te_errno cfg_commit_fmt(const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns \nothing; */
extern te_errno cfg_synchronize_fmt(bool subtree, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid);
    assigns \nothing; */
extern te_errno cfg_synchronize(const char *oid, bool subtree);

/*@ requires fmt_not_null: te_fc_str(id_fmt);
    assigns \nothing; */
extern te_errno cfg_tree_print(const char *filename,
                               const unsigned int log_lvl,
                               const char *id_fmt, ...);

#endif /* !__TE_FC_CONF_API_H__ */

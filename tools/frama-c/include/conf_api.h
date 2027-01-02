/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: Configurator
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_CONF_API_H__
#define __TE_FC_CONF_API_H__

#include_next "conf_api.h"

#include <te_framac.h>
#include <te_sockaddr.h>

/*
 * The state of the Configurator tree. Every call that may change the tree
 * changes it to an unknown one, and what is known about the tree is known
 * about the given state only.
 */
extern int te_fc_cfg_state;

/*@ axiomatic te_fc_cfg {
      predicate te_fc_cfg_local(integer state, integer handle);
      predicate te_fc_cfg_differs(integer state, char *backup);
    } */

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
    requires \valid(val);
    assigns *val;
    ensures \result != 0 ==> *val == \old(*val);
    ensures \result == 0 ==> te_fc_result_addr(*val); */
extern te_errno cfg_get_addr(struct sockaddr **val, const char *oid_fmt, ...);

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

/*
 * Handles which were found are somewhere in here. It is a global array since
 * WP forgets that other memory is valid when a block with variables, like
 * the one of CHECK_RC(), is left.
 */
#define TE_FC_CFG_FOUND_SIZE (1UL << 40)
extern cfg_handle te_fc_cfg_found[TE_FC_CFG_FOUND_SIZE];

/*@ requires fmt_not_null: te_fc_str(ptrn_fmt);
    requires \valid(p_num) && \valid(p_set);
    assigns *p_num, *p_set;
    ensures \result != 0 ==> *p_num == 0 && *p_set == \null;
    ensures *p_num > 0 ==> \exists integer k;
      0 <= k && k + *p_num <= TE_FC_CFG_FOUND_SIZE &&
      *p_set == &te_fc_cfg_found[k]; */
extern te_errno cfg_find_pattern_fmt(unsigned int *p_num, cfg_handle **p_set,
                                     const char *ptrn_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns te_fc_cfg_state; */
extern te_errno cfg_set_instance_fmt(cfg_val_type type, const void *val,
                                     const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns te_fc_cfg_state; */
extern te_errno cfg_set_instance_local_fmt(cfg_val_type type, const void *val,
                                           const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle, te_fc_cfg_state; */
extern te_errno cfg_add_instance_fmt(cfg_handle *p_handle, cfg_val_type type,
                                     const void *val, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns te_fc_cfg_state; */
extern te_errno cfg_del_instance_fmt(bool with_children,
                                     const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns te_fc_cfg_state; */
extern te_errno cfg_commit_fmt(const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    assigns te_fc_cfg_state; */
extern te_errno cfg_synchronize_fmt(bool subtree, const char *oid_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid);
    assigns te_fc_cfg_state; */
extern te_errno cfg_synchronize(const char *oid, bool subtree);

/*@ requires fmt_not_null: te_fc_str(id_fmt);
    assigns \nothing; */
extern te_errno cfg_tree_print(const char *filename,
                               const unsigned int log_lvl,
                               const char *id_fmt, ...);

/*@ requires fmt_not_null: te_fc_str(oid_fmt);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle, te_fc_cfg_state; */
extern te_errno cfg_add_instance_local_fmt(cfg_handle *p_handle,
                                           cfg_val_type type, const void *val,
                                           const char *oid_fmt, ...);

/*@ requires te_fc_str(oid);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle, te_fc_cfg_state; */
extern te_errno cfg_add_instance_str(const char *oid, cfg_handle *p_handle,
                                     cfg_val_type type, ...);

/*@ requires fmt_not_null: te_fc_str(suboid_fmt);
    requires p_handle == \null || \valid(p_handle);
    assigns *p_handle, te_fc_cfg_state; */
extern te_errno cfg_add_instance_child_fmt(cfg_handle *p_handle,
                                           cfg_val_type type, const void *val,
                                           cfg_handle parent,
                                           const char *suboid_fmt, ...);

/*@ requires \valid(oid);
    assigns *oid;
    ensures \result != 0 ==> *oid == \null;
    ensures \result == 0 ==> te_fc_result_str(*oid); */
extern te_errno cfg_get_oid_str(cfg_handle handle, char **oid);

/*@ assigns te_fc_cfg_state; */
extern te_errno cfg_wait_changes(void);

/*@ assigns te_fc_cfg_state; */
extern te_errno cfg_del_instance(cfg_handle handle, bool with_children);

/*@ requires \valid(local);
    assigns *local;
    ensures \result == 0 ==>
      (*local <==> te_fc_cfg_local(te_fc_cfg_state, handle));
    ensures \result != 0 ==> *local == \old(*local); */
extern te_errno cfg_instance_is_local(cfg_handle handle, bool *local);

/*@ requires \valid(name);
    assigns *name;
    ensures \result != 0 ==> *name == \null;
    ensures \result == 0 ==> te_fc_result_str(*name); */
extern te_errno cfg_create_backup(char **name);

/*
 * A failure may also mean that there is no backup, or that it cannot be
 * compared, so only success says something about the tree.
 */
/*@ requires te_fc_str(name);
    assigns \nothing;
    ensures \result == 0 ==> !te_fc_cfg_differs(te_fc_cfg_state, name); */
extern te_errno cfg_verify_backup(const char *name);

/*@ requires te_fc_str(name);
    assigns te_fc_cfg_state; */
extern te_errno cfg_restore_backup(const char *name);

/*@ requires te_fc_str(ta) && te_fc_str(name);
    assigns te_fc_cfg_state; */
extern te_errno cfg_restore_backup_ta(const char *ta, const char *name);

/*@ requires te_fc_str(name);
    assigns te_fc_cfg_state; */
extern te_errno cfg_restore_backup_nohistory(const char *name);

/*@ requires \valid(name);
    requires no_backup: te_fc_str(*name);
    assigns *name;
    ensures \result == 0 ==> *name == \null;
    ensures \result != 0 ==> *name == \old(*name); */
extern te_errno cfg_release_backup(char **name);

/*@ requires type_not_supported: type == CVT_UINT32;
    requires \valid((uint32_t *)val);
    assigns *(uint32_t *)val; */
extern te_errno cfg_get_inst_name_type(cfg_handle handle, cfg_val_type type,
                                       cfg_inst_val *val);

/*@ requires te_fc_str(pattern);
    requires \valid(p_num) && \valid(p_set);
    assigns *p_num, *p_set;
    ensures \result != 0 ==> *p_num == \old(*p_num) &&
      *p_set == \old(*p_set);
    ensures \result == 0 && *p_num > 0 ==>
      \valid_read(*p_set + (0 .. *p_num - 1)); */
extern te_errno cfg_find_pattern(const char *pattern, unsigned int *p_num,
                                 cfg_handle **p_set);

/*@ requires \valid(name);
    assigns *name;
    ensures \result != 0 ==> *name == \old(*name);
    ensures \result == 0 ==> te_fc_result_str(*name); */
extern te_errno cfg_get_inst_name(cfg_handle handle, char **name);

/*@ requires te_fc_str(fmt);
    requires \valid(total);
    assigns *total;
    ensures *total >= 0; */
extern te_errno te_fc_cfg_find_iter(const char *fmt, int *total);

/* It calls the function itself, see tapi_cache_find() */
#define cfg_find_pattern_iter_fmt(cb_func_, opaque_, fmt_, args_...) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ =                                        \
            te_fc_cfg_find_iter(fmt_, &te_fc_total_);               \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, TE_FC_CB_ASSIGNS; \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = cb_func_(te_fc_cfg_handle(te_fc_calls_),    \
                                 opaque_);                          \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_;                                                  \
    })

/*@ assigns \nothing; */
extern cfg_handle te_fc_cfg_handle(int i);

#endif /* !__TE_FC_CONF_API_H__ */

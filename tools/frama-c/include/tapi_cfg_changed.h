/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: changed regions
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_CHANGED_H__
#define __TE_FC_TAPI_CFG_CHANGED_H__

#include_next "tapi_cfg_changed.h"

#include <te_framac.h>
#include <conf_api.h>

/* Which regions are left is what tests check */
/*@ requires te_fc_str(tag);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_changed_add_region(const char *tag, size_t start,
                                            size_t len);

/*@ requires te_fc_str(tag);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_changed_add_region_overlap(const char *tag,
                                                    size_t start, size_t len);

/*@ requires te_fc_str(tag);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_changed_remove_region(const char *tag, size_t start);

/*@ requires te_fc_str(tag);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_changed_remove_region_overlap(const char *tag,
                                                       size_t start,
                                                       size_t len);

/*@ requires te_fc_str(tag);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_changed_clear_tag(const char *tag);

/*@ requires te_fc_str(tag);
    requires \valid(total);
    assigns *total;
    ensures *total >= 0; */
extern te_errno te_fc_changed_find(const char *tag, int *total);

/*@ assigns te_fc_cfg_state; */
extern te_errno te_fc_changed_del(int i);

/*@ assigns \nothing;
    ensures te_fc_result_str(\result); */
extern const char *te_fc_changed_tag(int i);

/*@ assigns \nothing; */
extern size_t te_fc_changed_start(int i);

/*@ assigns \nothing; */
extern size_t te_fc_changed_len(int i);

/*
 * It calls the function itself for some regions, see tapi_cache_find().
 * A region is kept if the function returns TE_EAGAIN.
 */
#define tapi_cfg_changed_process_regions(tag_, cb_func_, ctx_) \
    ({                                                              \
        int te_fc_total_;                                           \
        int te_fc_calls_ = 0;                                       \
        te_errno te_fc_rc_ = te_fc_changed_find(tag_, &te_fc_total_); \
                                                                    \
        /*@ loop invariant 0 <= te_fc_calls_;                       \
            loop invariant te_fc_calls_ <= te_fc_total_;            \
            loop invariant TE_FC_CB_INVARIANT;                      \
            loop assigns te_fc_calls_, te_fc_rc_, te_fc_cfg_state,  \
              TE_FC_CB_ASSIGNS;                                     \
            loop variant te_fc_total_ - te_fc_calls_; */            \
        while (te_fc_rc_ == 0 && te_fc_calls_ < te_fc_total_)       \
        {                                                           \
            te_fc_rc_ = cb_func_(te_fc_changed_tag(te_fc_calls_),   \
                                 te_fc_changed_start(te_fc_calls_), \
                                 te_fc_changed_len(te_fc_calls_),   \
                                 ctx_);                             \
            if (TE_RC_GET_ERROR(te_fc_rc_) == TE_EAGAIN)            \
                te_fc_rc_ = 0;                                      \
            else if (te_fc_rc_ == 0)                                \
                te_fc_rc_ = te_fc_changed_del(te_fc_calls_);        \
            te_fc_calls_++;                                         \
        }                                                           \
        te_fc_rc_;                                                  \
    })

#endif /* !__TE_FC_TAPI_CFG_CHANGED_H__ */

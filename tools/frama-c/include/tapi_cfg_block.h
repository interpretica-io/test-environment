/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: block devices
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_CFG_BLOCK_H__
#define __TE_FC_TAPI_CFG_BLOCK_H__

#include_next "tapi_cfg_block.h"

#include <te_framac.h>
#include <conf_api.h>

/*@ requires te_fc_str(ta);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_block_initialize_loop(const char *ta);

/*@ requires te_fc_str(ta) && te_fc_str(block_dev);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_block_grab(const char *ta, const char *block_dev);

/*@ requires te_fc_str(ta) && te_fc_str(block_dev);
    assigns \nothing; */
extern bool tapi_cfg_block_is_loop(const char *ta, const char *block_dev);

/* It is NULL if there is no file */
/*@ requires te_fc_str(ta) && te_fc_str(block_dev);
    requires \valid(filename);
    assigns *filename;
    ensures \result == 0 ==>
      *filename == \null || te_fc_result_str(*filename);
    ensures \result != 0 ==> *filename == \old(*filename); */
extern te_errno tapi_cfg_block_loop_get_backing_file(const char *ta,
                                                     const char *block_dev,
                                                     char **filename);

/* NULL detaches the file */
/*@ requires te_fc_str(ta) && te_fc_str(block_dev);
    requires filename == \null || te_fc_str(filename);
    assigns te_fc_cfg_state; */
extern te_errno tapi_cfg_block_loop_set_backing_file(const char *ta,
                                                     const char *block_dev,
                                                     const char *filename);

#endif /* !__TE_FC_TAPI_CFG_BLOCK_H__ */

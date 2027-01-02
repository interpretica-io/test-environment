/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: MI logger
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_MI_LOG_H__
#define __TE_FC_MI_LOG_H__

/* These are inline functions, get them out of the way */
#define te_mi_logger_meas_graph_axis_add_name \
    te_fc_real_te_mi_logger_meas_graph_axis_add_name
#define te_mi_logger_meas_graph_axis_add_type \
    te_fc_real_te_mi_logger_meas_graph_axis_add_type
#include_next "te_mi_log.h"
#undef te_mi_logger_meas_graph_axis_add_name
#undef te_mi_logger_meas_graph_axis_add_type

#include <te_framac.h>

/* The type is opaque for tests, so the model defines it */
struct te_mi_logger {
    int te_fc_state;
};

extern te_mi_logger te_fc_mi[TE_FC_MAX];
extern int te_fc_mi_num;
extern int te_fc_mi_owed;

#define te_fc_mi_live(p_) \
    ((p_) != \null && \valid(p_) && (p_)->te_fc_state != TE_FC_NONE)

/*@ requires te_fc_str(tool);
    requires \valid(logger);
    requires te_fc_room(te_fc_mi_num);
    assigns *logger,
            te_fc_mi_owed,
            te_fc_mi_num,
            te_fc_mi[te_fc_mi_num].te_fc_state;
    ensures failed: \result != 0 ==>
      *logger == \old(*logger) &&
      te_fc_mi_num == \old(te_fc_mi_num) &&
      te_fc_mi_owed == \old(te_fc_mi_owed);
    ensures created: \result == 0 ==>
      *logger == &te_fc_mi[\old(te_fc_mi_num)] &&
      te_fc_mi_num == \old(te_fc_mi_num) + 1 &&
      te_fc_mi_owed == \old(te_fc_mi_owed) + 1 &&
      te_fc_mi[\old(te_fc_mi_num)].te_fc_state == TE_FC_LIVE; */
extern te_errno te_mi_logger_meas_create(const char *tool,
                                         te_mi_logger **logger);

/*@ requires not_released: logger == \null || te_fc_mi_live(logger);
    assigns logger->te_fc_state, te_fc_mi_owed;
    ensures logger == \null ==> te_fc_mi_owed == \old(te_fc_mi_owed);
    ensures released: logger != \null ==>
      logger->te_fc_state == TE_FC_NONE &&
      te_fc_mi_owed ==
        te_fc_released(\old(te_fc_mi_owed), \old(logger->te_fc_state)); */
extern void te_mi_logger_destroy(te_mi_logger *logger);

/*@ requires not_released: te_fc_mi_live(logger);
    assigns \nothing; */
extern te_errno te_mi_logger_flush(te_mi_logger *logger);

/*@ requires not_released: te_fc_mi_live(logger);
    assigns \nothing; */
extern void te_mi_logger_reset(te_mi_logger *logger);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    requires te_fc_str(name);
    requires te_fc_str(value_fmt);
    assigns *retval; */
extern void te_mi_logger_add_comment(te_mi_logger *logger, te_errno *retval,
                                     const char *name,
                                     const char *value_fmt, ...);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    assigns *retval; */
extern void te_mi_logger_add_meas(te_mi_logger *logger, te_errno *retval,
                                  te_mi_meas_type type, const char *name,
                                  te_mi_meas_aggr aggr, double val,
                                  te_mi_meas_multiplier multiplier);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    requires te_fc_str(key);
    requires te_fc_str(value_fmt);
    assigns *retval; */
extern void te_mi_logger_add_meas_key(te_mi_logger *logger, te_errno *retval,
                                      const char *key,
                                      const char *value_fmt, ...);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    requires te_fc_str(name);
    requires te_fc_str(title);
    assigns *retval; */
extern void te_mi_logger_add_meas_view(te_mi_logger *logger,
                                       te_errno *retval,
                                       te_mi_meas_view_type type,
                                       const char *name, const char *title);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    requires te_fc_str(view_name);
    assigns *retval; */
extern void te_mi_logger_meas_graph_axis_add(te_mi_logger *logger,
                                             te_errno *retval,
                                             te_mi_meas_view_type view_type,
                                             const char *view_name,
                                             te_mi_graph_axis axis,
                                             te_mi_meas_type meas_type,
                                             const char *meas_name);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    requires te_fc_str(view_name);
    requires te_fc_str(meas_name);
    assigns *retval; */
extern void
te_mi_logger_meas_graph_axis_add_name(
    te_mi_logger *logger, te_errno *retval, te_mi_meas_view_type view_type,
    const char *view_name, te_mi_graph_axis axis, const char *meas_name);

/*@ requires not_released: te_fc_mi_live(logger);
    requires retval == \null || \valid(retval);
    requires te_fc_str(view_name);
    assigns *retval; */
extern void
te_mi_logger_meas_graph_axis_add_type(
    te_mi_logger *logger, te_errno *retval, te_mi_meas_view_type view_type,
    const char *view_name, te_mi_graph_axis axis, te_mi_meas_type meas_type);

/*@ requires te_fc_str(tool);
    requires \valid_read(measurements);
    requires keys == \null || \valid_read(keys);
    requires comments == \null || \valid_read(comments);
    assigns \nothing; */
extern te_errno te_mi_log_meas(const char *tool,
                               const te_mi_meas *measurements,
                               const te_mi_log_kvpair *keys,
                               const te_mi_log_kvpair *comments);

#endif /* !__TE_FC_MI_LOG_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: logging
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_LOGGER_API_H__
#define __TE_FC_LOGGER_API_H__

#define te_log_message te_fc_real_te_log_message
#include_next "logger_api.h"
#undef te_log_message

#include "te_framac.h"

/*@ requires fmt_not_null: te_fc_str(fmt);
    assigns \nothing; */
extern void te_log_message(const char *file, unsigned int line,
                           unsigned int level, const char *entity,
                           const char *user, const char *fmt, ...);

/* The level is not known in advance, so arguments are always checked */
#undef TE_DO_IF_LOG_LEVEL
#define TE_DO_IF_LOG_LEVEL(lvl_, args_...) \
    do {                                                            \
        args_;                                                      \
    } while (0)

#endif /* !__TE_FC_LOGGER_API_H__ */

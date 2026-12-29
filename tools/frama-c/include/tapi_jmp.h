/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: jumps
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_JMP_H__
#define __TE_FC_TAPI_JMP_H__

#include_next "tapi_jmp.h"

#include "te_framac.h"
#include "te_errno.h"

#undef TAPI_JMP_DO
#define TAPI_JMP_DO(val_) ({ TE_FC_JUMP(val_); 0; })

/*@ assigns \nothing; */
extern int te_fc_any(void);

/* A jump to a point set by the test itself may come at any time */
#undef TAPI_ON_JMP
#define TAPI_ON_JMP(x) \
    do {                                                        \
        int jmp_rc = te_fc_any();                               \
                                                                \
        if (jmp_rc != 0)                                        \
        {                                                       \
            x;                                                  \
        }                                                       \
    } while (0)

/*@ assigns \nothing; */
extern int tapi_jmp_pop(const char *file, unsigned int lineno);

/*@ assigns \nothing; */
extern bool tapi_jmp_stack_is_empty(void);

#endif /* !__TE_FC_TAPI_JMP_H__ */

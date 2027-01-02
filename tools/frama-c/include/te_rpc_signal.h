/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: numbers of signals
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_RPC_SIGNAL_H__
#define __TE_FC_RPC_SIGNAL_H__

#include_next "te_rpc_signal.h"

#include <te_framac.h>

/*@ assigns \nothing;
    ensures te_fc_str(\result); */
extern const char *signum_rpc2str(rpc_signum s);

/*@ assigns \nothing; */
extern int signum_rpc2h(rpc_signum s);

#endif /* !__TE_FC_RPC_SIGNAL_H__ */

/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C: types of Sun RPC used by the generated tarpc.h
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_RPC_RPC_H__
#define __TE_FC_RPC_RPC_H__

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdint.h>

typedef int bool_t;
typedef int enum_t;

enum xdr_op {
    XDR_ENCODE = 0,
    XDR_DECODE = 1,
    XDR_FREE = 2,
};

enum clnt_stat {
    RPC_SUCCESS = 0,
    RPC_FAILED = 16,
};

typedef struct te_fc_xdr XDR;
typedef struct te_fc_client CLIENT;
typedef struct te_fc_svcxprt SVCXPRT;
struct svc_req;

typedef bool_t (*xdrproc_t)();

#endif /* !__TE_FC_RPC_RPC_H__ */

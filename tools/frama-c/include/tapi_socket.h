/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: socket CSAPs
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_SOCKET_H__
#define __TE_FC_TAPI_SOCKET_H__

#include_next "tapi_socket.h"

#include <te_framac.h>
#include <rcf_rpc.h>

/*@ requires te_fc_str(ta_name);
    requires \valid_read((char *)sa) && \valid(tcp_csap);
    assigns *tcp_csap;
    ensures \result != 0 ==> *tcp_csap == \old(*tcp_csap);
    ensures \result == 0 ==> *tcp_csap != CSAP_INVALID_HANDLE; */
extern te_errno tapi_tcp_server_csap_create(const char *ta_name, int sid,
                                            const struct sockaddr *sa,
                                            csap_handle_t *tcp_csap);

/*@ requires te_fc_str(ta_name);
    requires created: tcp_csap != CSAP_INVALID_HANDLE;
    requires \valid(socket);
    assigns *socket; */
extern te_errno tapi_tcp_server_recv(const char *ta_name, int sid,
                                     csap_handle_t tcp_csap,
                                     unsigned int timeout, int *socket);

#endif /* !__TE_FC_TAPI_SOCKET_H__ */

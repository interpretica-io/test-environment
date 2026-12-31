/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: emulation of TCP connections
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_TCP_H__
#define __TE_FC_TAPI_TCP_H__

#include_next "tapi_tcp.h"

#include "te_framac.h"
#include "asn_usr.h"

/* Handles of connections are positive, so 0 is no connection */
/*@ requires te_fc_str(agt) && te_fc_str(local_iface);
    requires \valid_read((char *)local_addr);
    requires \valid_read((char *)remote_addr);
    requires \valid_read(local_mac + (0 .. 5));
    requires \valid_read(remote_mac + (0 .. 5));
    requires \valid(handler);
    assigns *handler;
    ensures \result != 0 ==> *handler == \old(*handler);
    ensures \result == 0 ==> *handler > 0; */
extern te_errno tapi_tcp_init_connection(const char *agt,
                                         tapi_tcp_mode_t mode,
                                         const struct sockaddr *local_addr,
                                         const struct sockaddr *remote_addr,
                                         const char *local_iface,
                                         const uint8_t *local_mac,
                                         const uint8_t *remote_mac,
                                         int window,
                                         tapi_tcp_handler_t *handler);

/*@ requires connected: handler != 0;
    assigns \nothing; */
extern int tapi_tcp_wait_open(tapi_tcp_handler_t handler, int timeout);

/*@ requires connected: handler != 0;
    assigns \nothing; */
extern int tapi_tcp_send_rst(tapi_tcp_handler_t handler);

/*@ requires connected: handler != 0;
    assigns \nothing; */
extern int tapi_tcp_destroy_connection(tapi_tcp_handler_t handler);

/*@ requires connected: handler != 0;
    requires template != \null;
    assigns \nothing; */
extern int tapi_tcp_send_template(tapi_tcp_handler_t handler,
                                  const asn_value *template,
                                  rcf_call_mode_t blk_mode);

/*@ requires connected: handler != 0;
    assigns \nothing; */
extern int tapi_tcp_update_sent_seq(tapi_tcp_handler_t handler,
                                    size_t new_sent_len);

/*@ requires connected: handler != 0;
    assigns \nothing; */
extern tapi_tcp_pos_t tapi_tcp_next_ackn(tapi_tcp_handler_t handler);

/*@ requires connected: handler != 0;
    assigns \nothing; */
extern tapi_tcp_pos_t tapi_tcp_next_seqn(tapi_tcp_handler_t handler);

/* There are never more bytes than there is space for */
/*@ requires connected: handler != 0;
    requires \valid(len) && \valid(buffer + (0 .. *len - 1));
    requires seqn_got == \null || \valid(seqn_got);
    requires ackn_got == \null || \valid(ackn_got);
    requires flags == \null || \valid(flags);
    requires ack_mode == TAPI_TCP_AUTO || ack_mode == TAPI_TCP_QUIET;
    assigns buffer[0 .. \old(*len) - 1], *len, *seqn_got, *ackn_got, *flags;
    ensures *len <= \old(*len); */
extern int tapi_tcp_recv_msg(tapi_tcp_handler_t handler, int timeout,
                             tapi_tcp_protocol_mode_t ack_mode,
                             uint8_t *buffer, size_t *len,
                             tapi_tcp_pos_t *seqn_got,
                             tapi_tcp_pos_t *ackn_got, uint8_t *flags);

/*
 * A segment without ACK is dropped by the peer once the connection is
 * established, so the number is to be there.
 */
/*@ requires connected: handler != 0;
    requires len == 0 || \valid_read(payload + (0 .. len - 1));
    requires seq_mode != TAPI_TCP_QUIET;
    requires has_ack: ack_mode != TAPI_TCP_QUIET;
    requires frags == \null || \valid_read(frags + (0 .. frag_num - 1));
    assigns \nothing; */
extern int tapi_tcp_send_msg(tapi_tcp_handler_t handler, uint8_t *payload,
                             size_t len, tapi_tcp_protocol_mode_t seq_mode,
                             tapi_tcp_pos_t seqn,
                             tapi_tcp_protocol_mode_t ack_mode,
                             tapi_tcp_pos_t ackn, tapi_ip_frag_spec *frags,
                             size_t frag_num);

#endif /* !__TE_FC_TAPI_TCP_H__ */

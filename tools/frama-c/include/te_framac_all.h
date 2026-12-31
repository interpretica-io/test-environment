/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: all of them
 *
 * To be included before a test (gcc -include). An installed TE header
 * includes its neighbours directly and not the mocks, so the mocks have
 * to come first. tapi_test.h is not here: it depends on macros the test
 * defines before including it. Neither are headers which include it, such as
 * tapi_ndn.h and tapi_eth.h.
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FRAMAC_ALL_H__
#define __TE_FRAMAC_ALL_H__

#include "te_config.h"

#include "te_framac.h"
#include "tad_common.h"
#include "logger_api.h"
#include "te_log_stack.h"
#include "te_sleep.h"
#include "te_vector.h"
#include "te_alloc.h"
#include "te_rand.h"
#include "te_bufs.h"
#include "te_string.h"
#include "te_str.h"
#include "te_kvpair.h"
#include "te_expand.h"
#include "te_fc_regex.h"
#include "te_hex_diff_dump.h"
#include "te_timer.h"
#include "rcf_api.h"
#include "te_mi_log.h"
#include "tapi_jmp.h"
#include "tapi_test_log.h"
#include "conf_api.h"
#include "conf_oid.h"
#include "tapi_cfg.h"
#include "tapi_cfg_key.h"
#include "tapi_cfg_net.h"
#include "te_sockaddr.h"
#include "tapi_cache.h"
#include "te_rpc_errno.h"
#include "rcf_rpc.h"
#include "tapi_rpc_unistd.h"
#include "tapi_rpc_socket.h"
#include "tapi_job.h"
#include "tapi_job_factory_rpc.h"
#include "tapi_job_factory_cfg.h"
#include "tapi_rpc_dirent.h"
#include "tapi_rpc_signal.h"
#include "tapi_rpc_stdio.h"
#include "te_file.h"
#include "te_enum.h"
#include "te_rpc_signal.h"
#include "te_intset.h"
#include "te_units.h"
#include "tapi_cfg_base.h"
#include "tapi_cfg_changed.h"
#include "tapi_cfg_cpu.h"
#include "tapi_cfg_dcbx.h"
#include "tapi_cfg_ets.h"
#include "tapi_cfg_nginx.h"
#include "tapi_cfg_pfc.h"
#include "tapi_cfg_phy.h"
#include "tapi_cfg_process.h"
#include "tapi_cfg_block.h"
#include "tapi_file.h"
#include "tapi_mem.h"
#include "tapi_memcached.h"
#include "tapi_redis_srv.h"
#include "tapi_dns_zone_file.h"
#include "asn_usr.h"
#include "te_rpc_sys_socket.h"
#include "tapi_rpc.h"
#include "tapi_tad.h"
#include "tapi_socket.h"
#include "tapi_sockaddr.h"

#endif /* !__TE_FRAMAC_ALL_H__ */

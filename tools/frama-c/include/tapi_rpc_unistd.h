/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Frama-C mocks: file and process calls over RPC
 *
 * A remote call jumps to the cleanup when it fails, unless the test awaits
 * the error (RPC_AWAIT_ERROR()); every call sets the expectation back. Even
 * an awaited error may end in a jump: this happens if something has failed
 * before, for example in another thread.
 *
 * Numbers from the agent are not limited by what POSIX says about them, since
 * the agent may be what is tested.
 *
 * Copyright (C) 2026 Interpretica. All rights reserved.
 */

#ifndef __TE_FC_TAPI_RPC_UNISTD_H__
#define __TE_FC_TAPI_RPC_UNISTD_H__

#define rpc_read te_fc_real_rpc_read
#include <sys/utsname.h>

#include_next "tapi_rpc_unistd.h"
#undef rpc_read

#include "te_framac.h"
#include "rcf_rpc.h"

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_open(rcf_rpc_server *rpcs, const char *path,
                    rpc_fcntl_flags flags, rpc_file_mode_flags mode);
#define rpc_open(args_...) TE_FC_CALL(rpc_open(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_close(rcf_rpc_server *rpcs, int fd);
#define rpc_close(args_...) TE_FC_CALL(rpc_close(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            ((char *)buf)[0 .. count - 1];
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_read(rcf_rpc_server *rpcs, int fd, void *buf,
                    size_t count);
#define rpc_read(rpcs_, fd_, buf_, size_) \
    TE_FC_CALL(rpc_read(rpcs_, fd_, TE_FC_OUT(buf_, size_), size_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_write(rcf_rpc_server *rpcs, int fd, const void *buf,
                     size_t count);
#define rpc_write(rpcs_, fd_, buf_, size_) \
    TE_FC_CALL(rpc_write(rpcs_, fd_, TE_FC_IN(buf_, size_), size_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_unlink(rcf_rpc_server *rpcs, const char *path);
#define rpc_unlink(args_...) TE_FC_CALL(rpc_unlink(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path_old);
    requires te_fc_str(path_new);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_rename(rcf_rpc_server *rpcs, const char *path_old,
                      const char *path_new);
#define rpc_rename(args_...) TE_FC_CALL(rpc_rename(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_mkdir(rcf_rpc_server *rpcs, const char *path,
                     rpc_file_mode_flags mode);
#define rpc_mkdir(args_...) TE_FC_CALL(rpc_mkdir(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_rmdir(rcf_rpc_server *rpcs, const char *path);
#define rpc_rmdir(args_...) TE_FC_CALL(rpc_rmdir(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_chmod(rcf_rpc_server *rpcs, const char *path,
                     rpc_file_mode_flags mode);
#define rpc_chmod(args_...) TE_FC_CALL(rpc_chmod(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_chown(rcf_rpc_server *rpcs, const char *path, int owner,
                     int group);
#define rpc_chown(args_...) TE_FC_CALL(rpc_chown(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern pid_t rpc_getpid(rcf_rpc_server *rpcs);
#define rpc_getpid(args_...) TE_FC_CALL(rpc_getpid(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump,
            te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_write_and_close(rcf_rpc_server *rpcs, int fd,
                               const void *buf, size_t count);
#define rpc_write_and_close(rpcs_, fd_, buf_, size_) \
    TE_FC_CALL(rpc_write_and_close(rpcs_, fd_, TE_FC_IN(buf_, size_), size_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    requires \valid(buf);
    assigns *buf, rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump,
            te_fc_jump;
    ensures \result >= -1;
    ensures \result <= 0;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_stat_func(rcf_rpc_server *rpcs, const char *path,
                         rpc_stat *buf);
#define rpc_stat_func(args_...) TE_FC_CALL(rpc_stat_func(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures \result <= 0;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_access(rcf_rpc_server *rpcs, const char *path,
                      int mode);
#define rpc_access(args_...) TE_FC_CALL(rpc_access(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    requires \valid(buf);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *buf;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_fstat(rcf_rpc_server *rpcs, int fd, rpc_stat *buf);
#define rpc_fstat(args_...) TE_FC_CALL(rpc_fstat(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern tarpc_off_t rpc_lseek(rcf_rpc_server *rpcs, int fd,
                             tarpc_off_t pos, rpc_lseek_mode mode);
#define rpc_lseek(args_...) TE_FC_CALL(rpc_lseek(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_ftruncate(rcf_rpc_server *rpcs, int fd, tarpc_off_t length);
#define rpc_ftruncate(args_...) TE_FC_CALL(rpc_ftruncate(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(template);
    requires \valid(pathname);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *pathname;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result >= 0 ==> te_fc_result_str(*pathname);
    ensures \result < 0 ==> *pathname == \null || te_fc_result_str(*pathname);
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_mkstemp(rcf_rpc_server *rpcs, const char *template,
                       char **pathname);
#define rpc_mkstemp(args_...) TE_FC_CALL(rpc_mkstemp(args_))

/* Only for requests which put nothing into the argument */
/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_ioctl(rcf_rpc_server *rpcs, int fd, rpc_ioctl_code request,
                     ...);
#define rpc_ioctl(args_...) TE_FC_CALL(rpc_ioctl(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires te_fc_str(path);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures \result <= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_truncate(rcf_rpc_server *rpcs, const char *path,
                        tarpc_off_t length);
#define rpc_truncate(args_...) TE_FC_CALL(rpc_truncate(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            ((char *)buf)[0 .. count - 1];
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_pread(rcf_rpc_server *rpcs, int fd, void *buf, size_t count,
                     tarpc_off_t offset);
#define rpc_pread(rpcs_, fd_, buf_, size_, off_) \
    TE_FC_CALL(rpc_pread(rpcs_, fd_, TE_FC_OUT(buf_, size_), size_, off_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires valid_fd: rpcs->iut_err_jump ==> fd >= 0;
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures \result >= -1;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result >= 0;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_pwrite(rcf_rpc_server *rpcs, int fd, const void *buf,
                      size_t count, off_t offset);
#define rpc_pwrite(rpcs_, fd_, buf_, size_, off_) \
    TE_FC_CALL(rpc_pwrite(rpcs_, fd_, TE_FC_IN(buf_, size_), size_, off_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires \valid(buf);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump,
            *buf;
    ensures -1 <= \result <= 0;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result == 0;
    ensures \result == 0 ==>
      valid_read_string(&buf->sysname[0]) &&
      valid_read_string(&buf->release[0]) &&
      valid_read_string(&buf->version[0]) &&
      valid_read_string(&buf->machine[0]);
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_uname(rcf_rpc_server *rpcs, struct utsname *buf);
#define rpc_uname(args_...) TE_FC_CALL(rpc_uname(args_))

/* Memory of the agent. It is not checked that it is freed */

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures checked: \old(te_fc_rpcs_strict(rpcs)) && te_fc_jump == 0 ==>
      \result != RPC_NULL;
    ensures te_fc_rpcs_strict(rpcs); */
extern rpc_ptr rpc_malloc_misaligned(rcf_rpc_server *rpcs, size_t alignment,
                                     size_t size, size_t offset);
#define rpc_malloc_misaligned(args_...) TE_FC_CALL(rpc_malloc_misaligned(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures te_fc_rpcs_strict(rpcs); */
extern uint64_t rpc_get_addr_by_id(rcf_rpc_server *rpcs, rpc_ptr id);
#define rpc_get_addr_by_id(args_...) TE_FC_CALL(rpc_get_addr_by_id(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    requires \valid(ptr);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump, *ptr;
    ensures te_fc_rpcs_strict(rpcs); */
extern int rpc_posix_memalign(rcf_rpc_server *rpcs, rpc_ptr *ptr,
                              size_t alignment, size_t size);
#define rpc_posix_memalign(args_...) TE_FC_CALL(rpc_posix_memalign(args_))

/*@ requires not_released: te_fc_rpcs_live(rpcs);
    assigns rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump, te_fc_jump;
    ensures te_fc_rpcs_strict(rpcs); */
extern void rpc_free(rcf_rpc_server *rpcs, rpc_ptr buf);
#define rpc_free(args_...) TE_FC_CALL_VOID(rpc_free(args_))

#endif /* !__TE_FC_TAPI_RPC_UNISTD_H__ */

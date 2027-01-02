/* SPDX-License-Identifier: Apache-2.0 */
/** @file
 * @brief Test Environment
 *
 * RPC servers threads send and receive each other.
 *
 * Copyright (C) 2004-2022 OKTET Labs Ltd. All rights reserved.
 */

#define TE_TEST_NAME    "rs_threads_sr"

#include "rpc_suite.h"

#include "tapi_sockaddr.h"
#define CLIENTS_NUM      32
/** Number of server and client threads */
#define THREADS_NUM      (2 * CLIENTS_NUM)
#define BUF_SIZE1        100123
#define BUF_SIZE2        100543
#define MAX_BUF_SIZE     BUF_SIZE2
#define PATTERN1         0x54
#define PATTERN2         0x37

/** Describes the threads start routines arguments. */
typedef struct _wt_arg_s {
    int               this_num;  /**< This thread number */
    rcf_rpc_server   *rs;        /**< RPC server */
    int               sock;      /**< Socket descriptor */
} wt_arg_s;

/*
 * Resources of threads: the first CLIENTS_NUM are server threads, the rest
 * are client ones.
 */
/** RPC servers of threads */
static rcf_rpc_server *thread_rpcs[THREADS_NUM];
/** Arguments of threads */
static wt_arg_s thread_args[THREADS_NUM];
/** Identifiers of threads */
static pthread_t thread_ids[THREADS_NUM];
/** Sockets of threads */
static int thread_socks[THREADS_NUM];
/** Buffers of threads */
static char thread_bufs[THREADS_NUM][MAX_BUF_SIZE];
/** Number of threads which are started and not joined yet */
static int threads_started = 0;

/* How many threads finished without errors */
//@ ghost int te_fc_checked;

/** A thread may be started with such arguments */
#define te_fc_thread_args(args_) \
    (\valid_read(args_) && 0 <= (args_)->this_num < THREADS_NUM && \
     te_fc_rpcs_live((args_)->rs) && \
     te_fc_rpcs_strict((args_)->rs) && (args_)->sock >= 0 && \
     \separated(args_, (args_)->rs, \
       &thread_bufs[0][0] + (0 .. THREADS_NUM * MAX_BUF_SIZE - 1)))

/** The first RPC servers of threads are created. Two are PCOs. */
#define te_fc_threads_created(n_) \
    (\forall integer k; 0 <= k < (n_) ==> \
       thread_rpcs[k] == &te_fc_rpcs[2 + k] && \
       te_fc_rpcs[2 + k].sid == TE_FC_LIVE && \
       te_fc_rpcs_strict(&te_fc_rpcs[2 + k]))

/** All sockets are open */
#define te_fc_socks_open \
    (\forall integer k; 0 <= k < THREADS_NUM ==> thread_socks[k] >= 0)

/**
 * Send the whole buffer.
 *
 * @param rs        RPC server.
 * @param sock      Socket.
 * @param buf       Buffer.
 * @param len       Size of the buffer.
 * @param this_num  Number of the thread.
 *
 * @return @c true if everything is sent.
 */
/*@ requires not_released: te_fc_rpcs_live(rs) && te_fc_rpcs_strict(rs);
    requires sock >= 0 && 0 < len <= MAX_BUF_SIZE;
    requires \valid_read(buf + (0 .. len - 1));
    requires te_fc_jump == 0;
    assigns te_fc_jump, rs->_errno, rs->err_jump, rs->iut_err_jump;
    ensures te_fc_rpcs_strict(rs) && te_fc_jump == 0; */
static bool
send_whole_buf(rcf_rpc_server *rs, int sock, const char *buf, int len,
               int this_num)
{
    int total = 0;

    /*@ loop invariant 0 <= total <= len;
        loop invariant te_fc_rpcs_strict(rs) && te_fc_jump == 0;
        loop assigns total, te_fc_jump, rs->_errno, rs->err_jump,
          rs->iut_err_jump;
        loop variant len - total; */
    while (total < len)
    {
        ssize_t current;

        RPC_AWAIT_IUT_ERROR(rs);
        current = rpc_send(rs, sock, buf + total, len - total, 0);
        if (current <= 0 || current > len - total)
        {
            ERROR("rpc_send() unexpectedly returned %zd in %dth thread, "
                  "errno=%s", current, this_num,
                  errno_rpc2str(RPC_ERRNO(rs)));
            return false;
        }
        total += current;
    }

    return true;
}

/**
 * Receive the whole buffer.
 *
 * @param rs        RPC server.
 * @param sock      Socket.
 * @param buf       Buffer.
 * @param len       Size of the buffer.
 * @param this_num  Number of the thread.
 *
 * @return @c true if everything is received.
 */
/*@ requires not_released: te_fc_rpcs_live(rs) && te_fc_rpcs_strict(rs);
    requires sock >= 0 && 0 < len <= MAX_BUF_SIZE;
    requires \valid(buf + (0 .. len - 1));
    requires \separated(rs, buf + (0 .. len - 1));
    requires te_fc_jump == 0;
    assigns te_fc_jump, rs->_errno, rs->err_jump, rs->iut_err_jump,
            buf[0 .. len - 1];
    ensures te_fc_rpcs_strict(rs) && te_fc_jump == 0; */
static bool
recv_whole_buf(rcf_rpc_server *rs, int sock, char *buf, int len,
               int this_num)
{
    int total = 0;

    /*@ loop invariant 0 <= total <= len;
        loop invariant te_fc_rpcs_strict(rs) && te_fc_jump == 0;
        loop assigns total, te_fc_jump, rs->_errno, rs->err_jump,
          rs->iut_err_jump, buf[0 .. len - 1];
        loop variant len - total; */
    while (total < len)
    {
        ssize_t current;

        RPC_AWAIT_IUT_ERROR(rs);
        current = rpc_recv(rs, sock, buf + total, len - total, 0);
        if (current <= 0 || current > len - total)
        {
            ERROR("rpc_recv() unexpectedly returned %zd in %dth thread, "
                  "errno=%s", current, this_num,
                  errno_rpc2str(RPC_ERRNO(rs)));
            return false;
        }
        total += current;
    }

    return true;
}

/**
 * Check that a buffer is filled with a pattern.
 *
 * @param buf       Buffer.
 * @param len       Size of the buffer.
 * @param pattern   Pattern.
 * @param this_num  Number of the thread.
 *
 * @return @c true if it is.
 */
/*@ requires 0 < len <= MAX_BUF_SIZE && \valid_read(buf + (0 .. len - 1));
    assigns \nothing;
    ensures \result <==>
      \forall integer k; 0 <= k < len ==> buf[k] == pattern; */
static bool
check_buf(const char *buf, int len, char pattern, int this_num)
{
    int i;

    /*@ loop invariant 0 <= i <= len;
        loop invariant \forall integer k; 0 <= k < i ==> buf[k] == pattern;
        loop assigns i;
        loop variant len - i; */
    for (i = 0; i < len; i++)
    {
        if (buf[i] != pattern)
        {
            ERROR("Byte %d received by %dth thread is %x and not %x",
                  i, this_num, buf[i], pattern);
            return false;
        }
    }

    return true;
}

/** A server_thread start routine. */
/*@ requires te_fc_thread_args((wt_arg_s *)arg) && te_fc_jump == 0;
    assigns te_fc_jump, ((wt_arg_s *)arg)->rs->_errno,
            ((wt_arg_s *)arg)->rs->err_jump,
            ((wt_arg_s *)arg)->rs->iut_err_jump,
            thread_bufs[0 .. THREADS_NUM - 1][0 .. MAX_BUF_SIZE - 1];
    ensures te_fc_jump == 0; */
static void *
server_thread(void *arg)
{
    const wt_arg_s *args = arg;
    char *buf = thread_bufs[args->this_num];
    bool ok;

    /*@ assert own_buf: \valid(buf + (0 .. MAX_BUF_SIZE - 1)) &&
          \separated(args, args->rs, buf + (0 .. MAX_BUF_SIZE - 1)); */

    if (!recv_whole_buf(args->rs, args->sock, buf, BUF_SIZE1, args->this_num))
        return (void *)-1;

    ok = check_buf(buf, BUF_SIZE1, PATTERN1, args->this_num);
    /*@ assert received: ok ==>
          \forall integer k; 0 <= k < BUF_SIZE1 ==> buf[k] == PATTERN1; */

    /* The client waits for an answer, whatever is received */
    memset(buf, PATTERN2, BUF_SIZE2);
    if (!send_whole_buf(args->rs, args->sock, buf, BUF_SIZE2, args->this_num))
        return (void *)-1;

    return ok ? NULL : (void *)-1;
}

/** A client_thread start routine. */
/*@ requires te_fc_thread_args((wt_arg_s *)arg) && te_fc_jump == 0;
    assigns te_fc_jump, ((wt_arg_s *)arg)->rs->_errno,
            ((wt_arg_s *)arg)->rs->err_jump,
            ((wt_arg_s *)arg)->rs->iut_err_jump,
            thread_bufs[0 .. THREADS_NUM - 1][0 .. MAX_BUF_SIZE - 1];
    ensures te_fc_jump == 0; */
static void *
client_thread(void *arg)
{
    const wt_arg_s *args = arg;
    char *buf = thread_bufs[args->this_num];
    bool ok;

    /*@ assert own_buf: \valid(buf + (0 .. MAX_BUF_SIZE - 1)) &&
          \separated(args, args->rs, buf + (0 .. MAX_BUF_SIZE - 1)); */

    memset(buf, PATTERN1, BUF_SIZE1);
    if (!send_whole_buf(args->rs, args->sock, buf, BUF_SIZE1, args->this_num) ||
        !recv_whole_buf(args->rs, args->sock, buf, BUF_SIZE2, args->this_num))
        return (void *)-1;

    ok = check_buf(buf, BUF_SIZE2, PATTERN2, args->this_num);
    /*@ assert received: ok ==>
          \forall integer k; 0 <= k < BUF_SIZE2 ==> buf[k] == PATTERN2; */

    return ok ? NULL : (void *)-1;
}

/** Nothing is open or created yet. */
/*@ assigns threads_started, thread_socks[0 .. THREADS_NUM - 1],
            thread_rpcs[0 .. THREADS_NUM - 1];
    ensures threads_started == 0;
    ensures \forall integer k; 0 <= k < THREADS_NUM ==>
      thread_socks[k] == -1 && thread_rpcs[k] == \null; */
static void
init_threads(void)
{
    int i;

    threads_started = 0;

    /*@ loop invariant 0 <= i <= THREADS_NUM;
        loop invariant \forall integer k; 0 <= k < i ==>
          thread_socks[k] == -1 && thread_rpcs[k] == \null;
        loop assigns i, thread_socks[0 .. THREADS_NUM - 1],
          thread_rpcs[0 .. THREADS_NUM - 1];
        loop variant THREADS_NUM - i; */
    for (i = 0; i < THREADS_NUM; i++)
    {
        thread_socks[i] = -1;
        thread_rpcs[i] = NULL;
    }
}

/**
 * Establish connections.
 *
 * @param pco_iut   RPC server on IUT.
 * @param pco_tst   RPC server on TST.
 * @param iut_addr  Address to listen at.
 * @param tst_addr  Address to connect from, ports are different.
 * @param iut_sl    Where to put the listening socket.
 */
/*@ requires not_released:
      te_fc_rpcs_live(pco_iut) && te_fc_rpcs_strict(pco_iut) &&
      te_fc_rpcs_live(pco_tst) && te_fc_rpcs_strict(pco_tst);
    requires \valid_read(CONST_SIN(tst_addr)) && \valid(iut_sl);
    requires \separated(iut_sl, pco_iut, pco_tst,
      &thread_socks[0 .. THREADS_NUM - 1]);
    requires te_fc_jump == 0;
    assigns te_fc_jump, *iut_sl, thread_socks[0 .. THREADS_NUM - 1],
            pco_iut->_errno, pco_iut->err_jump, pco_iut->iut_err_jump,
            pco_tst->_errno, pco_tst->err_jump, pco_tst->iut_err_jump;
    ensures te_fc_rpcs_strict(pco_iut) && te_fc_rpcs_strict(pco_tst);
    ensures te_fc_socks_open && *iut_sl >= 0 && te_fc_jump == 0; */
static void
open_sockets(rcf_rpc_server *pco_iut, rcf_rpc_server *pco_tst,
             const struct sockaddr *iut_addr, const struct sockaddr *tst_addr,
             int *iut_sl)
{
    struct sockaddr_in addr = *CONST_SIN(tst_addr);
    int *iut_s = &thread_socks[0];
    int *tst_s = &thread_socks[CLIENTS_NUM];
    int i;

    *iut_sl = rpc_socket(pco_iut, RPC_PF_INET, RPC_SOCK_STREAM,
                         RPC_PROTO_DEF);
    rpc_bind(pco_iut, *iut_sl, iut_addr);
    rpc_listen(pco_iut, *iut_sl, 64);

    /*@ loop invariant 0 <= i <= CLIENTS_NUM;
        loop invariant \forall integer k; 0 <= k < i ==>
          thread_socks[k] >= 0;
        loop invariant \forall integer k;
          CLIENTS_NUM <= k < CLIENTS_NUM + i ==> thread_socks[k] >= 0;
        loop invariant te_fc_rpcs_strict(pco_iut) && te_fc_rpcs_strict(pco_tst);
        loop invariant te_fc_jump == 0;
        loop assigns i, addr, te_fc_jump, thread_socks[0 .. THREADS_NUM - 1],
          pco_iut->_errno, pco_iut->err_jump, pco_iut->iut_err_jump,
          pco_tst->_errno, pco_tst->err_jump, pco_tst->iut_err_jump;
        loop variant CLIENTS_NUM - i; */
    for (i = 0; i < CLIENTS_NUM; i++)
    {
        if (i > 0)
            CHECK_RC(tapi_allocate_port_htons(pco_tst, &addr.sin_port));

        tst_s[i] = rpc_socket(pco_tst, RPC_PF_INET, RPC_SOCK_STREAM,
                              RPC_PROTO_DEF);
        rpc_bind(pco_tst, tst_s[i], SA(&addr));
        rpc_connect(pco_tst, tst_s[i], iut_addr);
        iut_s[i] = rpc_accept(pco_iut, *iut_sl, NULL, NULL);
    }
}

/**
 * Create RPC servers for threads.
 *
 * @param pco_iut   RPC server on IUT.
 * @param pco_tst   RPC server on TST.
 */
/*@ requires pcos: pco_iut == &te_fc_rpcs[0] && pco_tst == &te_fc_rpcs[1];
    requires not_released:
      te_fc_rpcs_live(pco_iut) && te_fc_rpcs_strict(pco_iut) &&
      te_fc_rpcs_live(pco_tst) && te_fc_rpcs_strict(pco_tst);
    requires te_fc_rpcs_num == 2 && te_fc_rpcs_owed == 0;
    requires te_fc_jump == 0;
    assigns te_fc_jump, te_fc_rpcs_num, te_fc_rpcs_owed,
            te_fc_rpcs[2 .. THREADS_NUM + 1],
            thread_rpcs[0 .. THREADS_NUM - 1];
    ensures te_fc_threads_created(THREADS_NUM);
    ensures te_fc_rpcs_owed == THREADS_NUM && te_fc_jump == 0; */
static void
create_rpcs(rcf_rpc_server *pco_iut, rcf_rpc_server *pco_tst)
{
    int i;

    /*@ loop invariant 0 <= i <= THREADS_NUM;
        loop invariant te_fc_threads_created(i);
        loop invariant te_fc_rpcs_num == 2 + i && te_fc_rpcs_owed == i;
        loop invariant te_fc_jump == 0;
        loop assigns i, te_fc_jump, te_fc_rpcs_num, te_fc_rpcs_owed,
          te_fc_rpcs[2 .. THREADS_NUM + 1],
          thread_rpcs[0 .. THREADS_NUM - 1];
        loop variant THREADS_NUM - i; */
    for (i = 0; i < THREADS_NUM; i++)
    {
        rcf_rpc_server *pco = i < CLIENTS_NUM ? pco_iut : pco_tst;
        char *name = te_string_fmt("%s_%d", pco->name, i % CLIENTS_NUM);
        te_errno rc;

        rc = rcf_rpc_server_thread_create(pco, name, &thread_rpcs[i]);
        free(name);
        if (rc != 0)
        {
            /*@ assert defect: rc != 0; */
            TEST_FAIL("RPC server for %dth thread is not created: %r", i, rc);
        }
    }
}

/**
 * Destroy RPC servers of threads.
 *
 * @return Status code, it is of the last failure.
 */
/*@ requires (te_fc_threads_created(THREADS_NUM) &&
              te_fc_rpcs_owed == THREADS_NUM) ||
             (te_fc_rpcs_owed == 0 && \forall integer k;
              0 <= k < THREADS_NUM ==> thread_rpcs[k] == \null);
    assigns te_fc_rpcs_owed, te_fc_rpcs[2 .. THREADS_NUM + 1];
    ensures te_fc_rpcs_owed == 0; */
static te_errno
destroy_rpcs(void)
{
    te_errno result = 0;
    int i;

    //@ ghost bool created = te_fc_rpcs_owed != 0;
    /*@ loop invariant 0 <= i <= THREADS_NUM;
        loop invariant te_fc_rpcs_owed == (created ? THREADS_NUM - i : 0);
        loop invariant !created ==> \forall integer k;
          0 <= k < THREADS_NUM ==> thread_rpcs[k] == \null;
        loop invariant created ==> \forall integer k;
          i <= k < THREADS_NUM ==> thread_rpcs[k] == &te_fc_rpcs[2 + k] &&
          te_fc_rpcs[2 + k].sid == TE_FC_LIVE;
        loop assigns i, result, te_fc_rpcs_owed,
          te_fc_rpcs[2 .. THREADS_NUM + 1];
        loop variant THREADS_NUM - i; */
    for (i = 0; i < THREADS_NUM; i++)
    {
        te_errno rc = rcf_rpc_server_destroy(thread_rpcs[i]);

        if (rc != 0)
            result = rc;
    }

    return result;
}

/**
 * Close sockets, those which are not open are skipped.
 *
 * @param rpcs      RPC server, may be @c NULL.
 * @param socks     Sockets.
 * @param num       Number of sockets.
 *
 * @return @c true if all sockets are closed.
 */
/*@ requires not_released: rpcs == \null || te_fc_rpcs_live(rpcs);
    requires 0 <= num <= CLIENTS_NUM && \valid_read(socks + (0 .. num - 1));
    requires rpcs == \null || \separated(rpcs, socks + (0 .. num - 1));
    requires te_fc_jump == 0;
    assigns te_fc_jump, fd_not_closed_verdict, rpcs->_errno, rpcs->err_jump,
            rpcs->iut_err_jump, rpcs->use_libc_once;
    ensures te_fc_jump == 0; */
static bool
close_sockets(rcf_rpc_server *rpcs, const int *socks, int num)
{
    int result = EXIT_SUCCESS;
    int i;

    /*@ loop invariant 0 <= i <= num;
        loop invariant te_fc_jump == 0;
        loop assigns i, result, fd_not_closed_verdict, te_fc_jump,
          rpcs->_errno, rpcs->err_jump, rpcs->iut_err_jump,
          rpcs->use_libc_once;
        loop variant num - i; */
    for (i = 0; i < num; i++)
        CLEANUP_RPC_CLOSE(rpcs, socks[i]);

    return result == EXIT_SUCCESS;
}

/** Start all threads. */
/*@ requires te_fc_threads_created(THREADS_NUM) && te_fc_socks_open;
    requires threads_started == 0 && te_fc_jump == 0;
    assigns te_fc_jump, threads_started, thread_args[0 .. THREADS_NUM - 1],
            thread_ids[0 .. THREADS_NUM - 1];
    ensures threads_started == THREADS_NUM && te_fc_jump == 0; */
static void
start_threads(void)
{
    int i;

    /*@ loop invariant 0 <= i <= THREADS_NUM;
        loop invariant threads_started == i && te_fc_jump == 0;
        loop assigns i, te_fc_jump, threads_started,
          thread_args[0 .. THREADS_NUM - 1],
          thread_ids[0 .. THREADS_NUM - 1];
        loop variant THREADS_NUM - i; */
    for (i = 0; i < THREADS_NUM; i++)
    {
        int ret;

        thread_args[i].this_num = i;
        thread_args[i].rs = thread_rpcs[i];
        thread_args[i].sock = thread_socks[i];

        /*@ assert ready: te_fc_thread_args(&thread_args[i]); */
        ret = pthread_create(&thread_ids[i], NULL,
                             i < CLIENTS_NUM ? server_thread : client_thread,
                             &thread_args[i]);
        if (ret != 0)
        {
            /*@ assert defect: ret != 0; */
            TEST_FAIL("Failed to create %dth thread: %r", i,
                      te_rc_os2te(ret));
        }
        threads_started++;
    }
}

/**
 * Wait for all threads which are started.
 *
 * @return Number of threads which finished without errors.
 */
/*@ requires 0 <= threads_started <= THREADS_NUM;
    assigns threads_started, te_fc_checked;
    ensures threads_started == 0;
    ensures 0 <= \result <= \old(threads_started);
    ensures counted: te_fc_checked == \result; */
static int
join_threads(void)
{
    int passed = 0;

    //@ ghost te_fc_checked = 0;
    /*@ loop invariant 0 <= threads_started <= \at(threads_started, Pre);
        loop invariant 0 <= passed <=
          \at(threads_started, Pre) - threads_started;
        loop invariant te_fc_checked == passed;
        loop assigns threads_started, passed, te_fc_checked;
        loop variant threads_started; */
    while (threads_started > 0)
    {
        void *retval = NULL;
        int ret;

        threads_started--;
        ret = pthread_join(thread_ids[threads_started], &retval);
        if (ret != 0)
        {
            ERROR("pthread_join() failed with %r", te_rc_os2te(ret));
        }
        else if (retval == NULL)
        {
            passed++;
            //@ ghost te_fc_checked++;
        }
    }

    return passed;
}

int
main(int argc, char *argv[])
{
    rcf_rpc_server          *pco_iut = NULL;
    rcf_rpc_server          *pco_tst = NULL;
    int                      iut_sl = -1;
    const struct sockaddr   *iut_addr;
    const struct sockaddr   *tst_addr;
    int                      passed;

    init_threads();

    TEST_START;

    TEST_GET_PCO(pco_iut);
    TEST_GET_PCO(pco_tst);
    TEST_GET_ADDR(pco_iut, iut_addr);
    TEST_GET_ADDR(pco_tst, tst_addr);

    open_sockets(pco_iut, pco_tst, iut_addr, tst_addr, &iut_sl);
    create_rpcs(pco_iut, pco_tst);
    start_threads();

    passed = join_threads();
    if (passed != THREADS_NUM)
    {
        /*@ assert defect: te_fc_checked != THREADS_NUM; */
        TEST_VERDICT("Data is not transferred by some of threads");
    }

    /*@ assert objective: te_fc_checked == THREADS_NUM; */
    TEST_SUCCESS;

cleanup:
    (void)join_threads();
    CLEANUP_CHECK_RC(destroy_rpcs());

    if (!close_sockets(pco_iut, &thread_socks[0], CLIENTS_NUM))
        result = EXIT_FAILURE;
    if (!close_sockets(pco_tst, &thread_socks[CLIENTS_NUM], CLIENTS_NUM))
        result = EXIT_FAILURE;
    if (!close_sockets(pco_iut, &iut_sl, 1))
        result = EXIT_FAILURE;

    TEST_END;
}

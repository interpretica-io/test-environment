/** @file
 * @brief
 * Allocate misaligned memory then free it.
 *
 * Copyright (C) 2022 OKTET Labs Ltd., St. Petersburg, Russia
 */

/** @page memory A sample of memory management TAPI
 *
 * @objective Check that memory management routines work correctly
 *
 * @par Scenario:
 *
 * @author Nikolai Kosovskii <nikolai.kosovskii@oktetlabs.ru>
 */

#define TE_TEST_NAME "memory/memory"

#include "memory_suite.h"

/* Almost arbitrarily chosen constants */
#define MIN_SIZE 90
#define MAX_SIZE 100
#define MIN_ALIGNMENT 8
#define MAX_ALIGNMENT 4096
#define OFFSETS_NUM 11

/* What has been checked, for proofs only */
//@ ghost bool te_fc_misaligned;
//@ ghost bool te_fc_aligned;

/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires alignment > 0;
    assigns te_fc_misaligned, te_fc_jump, pco->_errno, pco->err_jump,
            pco->iut_err_jump;
    ensures te_fc_rpcs_strict(pco) && te_fc_misaligned; */
static void
check_misaligned(rcf_rpc_server *pco, size_t alignment, size_t size,
                 size_t offset)
{
    rpc_ptr ptr;
    size_t  addr;

    RPC_AWAIT_ERROR(pco);
    ptr = rpc_malloc_misaligned(pco, alignment, size, offset);
    if (ptr == RPC_NULL)
    {
        if (RPC_ERRNO(pco) == TE_RC(TE_TA_UNIX, TE_EOPNOTSUPP))
        {
            TEST_SKIP("rpc_malloc_misaligned() gets RPC that "
                      "is not supported");
        }
        /*@ assert defect: ptr == RPC_NULL; */
        TEST_VERDICT("rpc_malloc_misaligned() failed: %r", RPC_ERRNO(pco));
    }

    addr = rpc_get_addr_by_id(pco, ptr);
    if (RPC_ERRNO(pco) != 0)
    {
        /*@ assert defect: pco->_errno != 0; */
        TEST_VERDICT("rpc_malloc_misaligned() produce ptr for"
                     "which rpc_get_addr_by_id() failed");
    }
    if ((addr - offset) % alignment != 0)
    {
        /*@ assert defect: (size_t)(addr - offset) % alignment != 0; */
        TEST_VERDICT("rpc_malloc_misaligned() produce wrong alignment");
    }
    /*@ assert objective_misaligned: ptr != RPC_NULL &&
          (size_t)(addr - offset) % alignment == 0; */
    //@ ghost te_fc_misaligned = true;

    rpc_free(pco, ptr);
}

/*@ requires te_fc_rpcs_live(pco) && te_fc_rpcs_strict(pco);
    requires alignment > 0;
    assigns te_fc_aligned, te_fc_jump, pco->_errno, pco->err_jump,
            pco->iut_err_jump;
    ensures te_fc_rpcs_strict(pco) && te_fc_aligned; */
static void
check_memalign(rcf_rpc_server *pco, size_t alignment, size_t size)
{
    rpc_ptr ptr = RPC_NULL;
    size_t  addr;
    int     rc;

    RPC_AWAIT_ERROR(pco);
    rc = rpc_posix_memalign(pco, &ptr, alignment, size);
    if (RPC_ERRNO(pco) != 0)
    {
        /*@ assert defect: pco->_errno != 0; */
        TEST_VERDICT("rpc_posix_memalign() failed via errno");
    }
    if (rc != 0)
    {
        /*@ assert defect: rc != 0; */
        TEST_VERDICT("rpc_posix_memalign() failed via rc");
    }

    addr = rpc_get_addr_by_id(pco, ptr);
    if (addr % alignment != 0)
    {
        /*@ assert defect: addr % alignment != 0; */
        TEST_VERDICT("rpc_posix_memalign() produce wrong alignment");
    }
    /*@ assert objective_aligned: rc == 0 && addr % alignment == 0; */
    //@ ghost te_fc_aligned = true;

    rpc_free(pco, ptr);
}

int
main(int argc, char **argv)
{
    rcf_rpc_server *pco_iut = NULL;
    size_t alignment;
    size_t size;
    size_t offset;
    rpc_ptr ptr = RPC_NULL;

    TEST_START;
    //@ ghost te_fc_misaligned = false;
    //@ ghost te_fc_aligned = false;
    TEST_GET_PCO(pco_iut);

    TEST_STEP("Allocate various misaligned pointers on TA using "
              "malloc_misaligned where offset < alignment");
    /*@ loop invariant MIN_ALIGNMENT <= alignment <= 2 * MAX_ALIGNMENT;
        loop invariant te_fc_rpcs_strict(pco_iut);
        loop invariant alignment == MIN_ALIGNMENT || te_fc_misaligned;
        loop assigns alignment, offset, size, te_fc_misaligned,
                     te_fc_jump, pco_iut->_errno, pco_iut->err_jump,
                     pco_iut->iut_err_jump;
        loop variant 2 * MAX_ALIGNMENT - alignment; */
    for (alignment = MIN_ALIGNMENT; alignment <= MAX_ALIGNMENT;
         alignment *= 2)
    {
        /*@ loop invariant 0 <= offset <= 2 * alignment;
            loop invariant te_fc_rpcs_strict(pco_iut);
            loop invariant offset == 0 || te_fc_misaligned;
            loop assigns offset, size, te_fc_misaligned,
                         te_fc_jump, pco_iut->_errno, pco_iut->err_jump,
                         pco_iut->iut_err_jump;
            loop variant 2 * alignment - offset; */
        for (offset = 0;
             offset < alignment;
             offset += ((alignment / OFFSETS_NUM) + 1))
        {
            /*@ loop invariant MIN_SIZE <= size <= MAX_SIZE;
                loop invariant te_fc_rpcs_strict(pco_iut);
                loop invariant size == MIN_SIZE || te_fc_misaligned;
                loop assigns size, te_fc_misaligned,
                             te_fc_jump, pco_iut->_errno, pco_iut->err_jump,
                             pco_iut->iut_err_jump;
                loop variant MAX_SIZE - size; */
            for (size = MIN_SIZE; size < MAX_SIZE; size++)
                check_misaligned(pco_iut, alignment, size, offset);
        }
    }

    TEST_STEP("Try to allocate memory on TA using "
              "malloc_misaligned where offset > alignment");

    /* Almost arbitrarily chosen numbers. */
    offset = alignment + ((alignment / OFFSETS_NUM) + 1);
    RPC_AWAIT_ERROR(pco_iut);
    ptr = rpc_malloc_misaligned(pco_iut, alignment, MIN_SIZE, offset);
    if (ptr != RPC_NULL)
    {
        /*@ assert defect: ptr != RPC_NULL; */
        TEST_VERDICT("rpc_malloc_misaligned() produce not RPC_NULL pointer "
                     "even if offset>alignment");
    }
    if (RPC_ERRNO(pco_iut) != TE_RC(TE_TA_UNIX, EINVAL))
    {
        /*@ assert defect: ptr == RPC_NULL &&
              pco_iut->_errno != TE_RC(TE_TA_UNIX, EINVAL); */
        TEST_VERDICT("rpc_malloc_misaligned() failed");
    }
    /*@ assert objective_offset: ptr == RPC_NULL &&
          pco_iut->_errno == TE_RC(TE_TA_UNIX, EINVAL); */

    TEST_STEP("Allocate memory on TA using posix_memalign several steps");
    /*@ loop invariant MIN_ALIGNMENT <= alignment <= 2 * MAX_ALIGNMENT;
        loop invariant te_fc_rpcs_strict(pco_iut);
        loop invariant alignment == MIN_ALIGNMENT || te_fc_aligned;
        loop assigns alignment, size, te_fc_aligned,
                     te_fc_jump, pco_iut->_errno, pco_iut->err_jump,
                     pco_iut->iut_err_jump;
        loop variant 2 * MAX_ALIGNMENT - alignment; */
    for (alignment = MIN_ALIGNMENT; alignment <= MAX_ALIGNMENT;
         alignment *= 2)
    {
        /*@ loop invariant MIN_SIZE <= size <= MAX_SIZE;
            loop invariant te_fc_rpcs_strict(pco_iut);
            loop invariant size == MIN_SIZE || te_fc_aligned;
            loop assigns size, te_fc_aligned,
                         te_fc_jump, pco_iut->_errno, pco_iut->err_jump,
                         pco_iut->iut_err_jump;
            loop variant MAX_SIZE - size; */
        for (size = MIN_SIZE; size < MAX_SIZE; size++)
            check_memalign(pco_iut, alignment, size);
    }

    TEST_STEP("Try to allocate memory on TA using posix_memalign "
              "with wrong alignment");
    alignment = MIN_ALIGNMENT + 5; /* to be not power of 2 */
    RPC_AWAIT_ERROR(pco_iut);

    rc = rpc_posix_memalign(pco_iut, &ptr, alignment, MIN_SIZE);
    if (rc != TE_RC(TE_TA_UNIX, EINVAL))
    {
        /*@ assert defect: rc != TE_RC(TE_TA_UNIX, EINVAL); */
        TEST_VERDICT("rpc_posix_memalign() should fail with another error");
    }

    /*@ assert objective: te_fc_misaligned && te_fc_aligned &&
          rc == TE_RC(TE_TA_UNIX, EINVAL); */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

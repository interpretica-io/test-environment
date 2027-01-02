/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright (C) 2025 OKTET Labs Ltd. All rights reserved. */
/** @file
 * @brief Test for pseudo random number generator.
 *
 * Testing the correctness of pseudo random number generator.
 */

/** @page tools_rand PRNG test
 *
 * @objective Testing the sanity of PRNG routines.
 *
 * The test is not a replacement for real PRNG burnout tests:
 * basically it uses Pearson's chi square test to verify that
 * generated random values are uniformly distributed.
 *
 * @par Test sequence:
 */

/** Logging subsystem entity name */
#define TE_TEST_NAME    "tools/rand"

#include "te_config.h"

#include <math.h>
#include "tapi_test.h"
#include "te_rand.h"
#include "te_numeric.h"

/*
 * The following critical values for chi square test with
 * significance level of 0.9999 were precalculated using
 * SciPy's stats module. The part of the name after the
 * `chi` prefix denotes the degrees of freedom.
 */
static double chi1 = 15.136705226623606;
static double chi2 = 18.420680743952584;
static double chi255 = 347.6542127045896;
static double chi2_63 = 9.22337205282783E+18;
static double chi2_64 = 1.844674409629886E+19;

/** The greatest possible number of random numbers */
#define MAX_NUMBERS 65536

//@ ghost int te_fc_checked;

typedef struct prng_params {
    intmax_t min;
    intmax_t max;
    size_t bitstart;
    size_t bitlen;
    double chi;
} prng_params;

/*@ requires \valid_read((intmax_t *)v1) && \valid_read((intmax_t *)v2);
    assigns \nothing;
    ensures \result == 0 <==> *(intmax_t *)v1 == *(intmax_t *)v2;
    ensures \result > 0 <==> *(intmax_t *)v1 > *(intmax_t *)v2; */
static int
compare_intmax(const void *v1, const void *v2)
{
    intmax_t i1 = *(intmax_t *)v1;
    intmax_t i2 = *(intmax_t *)v2;

    if (i1 == i2)
        return 0;

    return i1 > i2 ? 1 : -1;
}

/** What is known about parameters */
/*@ predicate te_fc_prng_params{L}(prng_params *params) =
      params->min <= params->max && params->bitstart < 64 &&
      params->bitlen <= 64; */

/*
 * The following is doing Pearson's chi-square goodness-of-fit test
 * for the uniform distribution.
 *
 * See https://en.wikipedia.org/wiki/Pearson%27s_chi-squared_test
 * for an introduction to the topic.
 */
/*@ requires \valid_read(params) && te_fc_prng_params(params);
    requires 0 < n <= MAX_NUMBERS && \valid(seq + (0 .. n - 1));
    requires \separated(params, seq + (0 .. n - 1));
    requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
    assigns te_fc_jump, te_fc_checked, seq[0 .. n - 1];
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
validate_random(const prng_params *params, unsigned int n, intmax_t seq[n])
{
    double n_bins;
    double sum = 0.0;
    unsigned int span = 1;
    unsigned int i;

    if (params->bitlen == 0 || params->bitlen == TE_BITSIZE(intmax_t))
    {
        /* The difference of doubles is not exact for great numbers */
        n_bins = (double)((uintmax_t)params->max -
                          (uintmax_t)params->min) + 1.0;
    }
    else
    {
        n_bins = (double)(1ull << params->bitlen);
    }

    qsort(seq, n, sizeof(*seq), compare_intmax);

    /*@ loop invariant 0 <= i <= n;
        loop assigns i, span, sum;
        loop variant n - i; */
    for (i = 0; i < n; i += span)
    {
        double expected;

        /*@ loop invariant 1 <= span && i + span <= n;
            loop assigns span;
            loop variant n - span; */
        for (span = 1; i + span < n && seq[i + span] == seq[i]; span++)
            ;
        expected = (double)n / n_bins;
        sum += (((double)span - expected) *
                ((double)span - expected)) / expected;
    }

    if (sum > params->chi)
    {
        /*@ assert defect: \gt_double(sum, params->chi); */
        TEST_VERDICT("The sampling of %zu..%zu bits of %jd..%jd "
                     "appears non-uniform: %f > %f",
                     params->bitstart,
                     params->bitstart +
                     (params->bitlen > 0 ? params->bitlen - 1 :
                      TE_BITSIZE(intmax_t) - 1),
                     params->min, params->max,
                     sum, params->chi);
    }
    //@ ghost te_fc_checked++;
}

/*@ requires \valid_read(params) && te_fc_prng_params(params);
    requires 0 < n <= MAX_NUMBERS && \valid(seq + (0 .. n - 1));
    requires \separated(params, seq + (0 .. n - 1));
    requires te_fc_jump == 0 && te_fc_checked < INT_MAX;
    assigns te_fc_jump, te_fc_checked, seq[0 .. n - 1];
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == \old(te_fc_checked) + 1; */
static void
generate_random(const prng_params *params, unsigned int n, intmax_t seq[n])
{
    unsigned int i;

    /*@ loop invariant 0 <= i <= n;
        loop invariant te_fc_jump == 0;
        loop assigns i, te_fc_jump, seq[0 .. n - 1];
        loop variant n - i; */
    for (i = 0; i < n; i++)
    {
        intmax_t r = te_rand_signed(params->min, params->max);

        if (r < params->min)
        {
            /*@ assert defect: r < params->min; */
            TEST_VERDICT("Generated value is less than %jd", params->min);
        }
        if (r > params->max)
        {
            /*@ assert defect: r > params->max; */
            TEST_VERDICT("Generated value is greater than %jd", params->max);
        }

        if (params->bitlen != 0 && params->bitlen < TE_BITSIZE(intmax_t))
            r = TE_EXTRACT_BITS(r, params->bitstart, params->bitlen);

        seq[i] = r;
    }

    validate_random(params, n, seq);
}

/** Numbers to check */
static intmax_t numbers[MAX_NUMBERS];

/*@ requires 0 < n <= MAX_NUMBERS;
    requires te_fc_jump == 0 && te_fc_checked == 0;
    assigns te_fc_jump, te_fc_checked, numbers[0 .. MAX_NUMBERS - 1];
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == 13; */
static void
test_random(unsigned int n)
{
    const prng_params variants[] = {
        {
            .min = INTMAX_MIN, .max = INTMAX_MAX,
            .chi = chi2_64,
        },
        {
            .min = INTMAX_MIN, .max = INTMAX_MAX,
            .bitstart = 0, .bitlen = 1,
            .chi = chi1,
        },
        {
            .min = INTMAX_MIN, .max = INTMAX_MAX,
            .bitstart = 0, .bitlen = 8,
            .chi = chi255,
        },
        {
            .min = INTMAX_MIN, .max = INTMAX_MAX,
            .bitstart = TE_BITSIZE(intmax_t) - 8, .bitlen = 8,
            .chi = chi255,

        },
        {
            .min = INTMAX_MIN, .max = INTMAX_MAX,
            .bitstart = TE_BITSIZE(intmax_t) - 1, .bitlen = 1,
            .chi = chi1,
        },
        {
            .min = 0, .max = INTMAX_MAX,
            .chi = chi2_63,
        },
        {
            .min = 0, .max = 1,
            .chi = chi1,
        },
        {
            .min = -1, .max = 1,
            .chi = chi2,
        },
        {
            .min = 0, .max = UINT8_MAX,
            .chi = chi255,
        },
        {
            .min = 0, .max = UINT8_MAX,
            .bitstart = 0, .bitlen = 1,
            .chi = chi1,
        },
        {
            .min = -1, .max = INTMAX_MAX,
            .chi = chi2_63,
        },
        {
            .min = INTMAX_MIN, .max = 0,
            .chi = chi2_63,
        },
        {
            .min = INTMAX_MIN, .max = INTMAX_MIN + 1,
            .chi = chi1,
        },
    };
    unsigned int i;

    /*@ admit table: \forall integer k; 0 <= k < TE_ARRAY_LEN(variants) ==>
          te_fc_prng_params(&variants[k]); */
    /*@ assert all: TE_ARRAY_LEN(variants) == 13; */

    /*@ loop invariant 0 <= i <= TE_ARRAY_LEN(variants);
        loop invariant te_fc_jump == 0 && te_fc_checked == i;
        loop assigns i, te_fc_jump, te_fc_checked,
          numbers[0 .. MAX_NUMBERS - 1];
        loop variant TE_ARRAY_LEN(variants) - i; */
    for (i = 0; i < TE_ARRAY_LEN(variants); i++)
    {
        TEST_SUBSTEP("Generating %jd..%jd, testing bits %zu..%zu",
                     variants[i].min, variants[i].max,
                     variants[i].bitstart,
                     variants[i].bitstart +
                     (variants[i].bitlen == 0 ? TE_BITSIZE(intmax_t) :
                      variants[i].bitlen) - 1);
        generate_random(&variants[i], n, numbers);
    }
}

/** Numbers to check, for every type */
static intmax_t signed_bytes[MAX_NUMBERS];
static intmax_t unsigned_bytes[MAX_NUMBERS];
static intmax_t bools[MAX_NUMBERS];

/*@ requires 0 < n_numbers <= MAX_NUMBERS;
    requires te_fc_jump == 0 && te_fc_checked == 13;
    assigns te_fc_jump, te_fc_checked,
            signed_bytes[0 .. MAX_NUMBERS - 1],
            unsigned_bytes[0 .. MAX_NUMBERS - 1], bools[0 .. MAX_NUMBERS - 1];
    ensures te_fc_jump == 0;
    ensures counted: te_fc_checked == 16; */
static void
test_scalar_random(unsigned int n_numbers)
{
    unsigned int i;
    const prng_params signed_params = {
        .min = INT8_MIN, .max = INT8_MAX, .chi = chi255,
    };
    const prng_params unsigned_params = {
        .min = 0, .max = UINT8_MAX, .chi = chi255,
    };
    const prng_params bool_params = { .min = 0, .max = 1, .chi = chi1 };

    /*@ loop invariant 0 <= i <= n_numbers;
        loop assigns i, signed_bytes[0 .. MAX_NUMBERS - 1],
          unsigned_bytes[0 .. MAX_NUMBERS - 1],
          bools[0 .. MAX_NUMBERS - 1];
        loop variant n_numbers - i; */
    for (i = 0; i < n_numbers; i++)
    {
        int8_t i8;
        uint8_t u8;
        bool b;

        te_scalar_random(TE_SCALAR_TYPE_INT8_T, &i8);
        te_scalar_random(TE_SCALAR_TYPE_UINT8_T, &u8);
        te_scalar_random(TE_SCALAR_TYPE_BOOL, &b);

        signed_bytes[i] = i8;
        unsigned_bytes[i] = u8;
        bools[i] = b;
    }

    validate_random(&signed_params, n_numbers, signed_bytes);
    validate_random(&unsigned_params, n_numbers, unsigned_bytes);
    validate_random(&bool_params, n_numbers, bools);
}

/*@ requires te_fc_jump == 0 && n_numbers <= MAX_NUMBERS;
    assigns te_fc_jump;
    ensures te_fc_jump == 0; */
static void
test_random_div(unsigned int n_numbers)
{
    unsigned int i;

    /*@ loop invariant 0 <= i <= n_numbers;
        loop invariant te_fc_jump == 0;
        loop assigns i, te_fc_jump;
        loop variant n_numbers - i; */
    for (i = 0; i < n_numbers; i++)
    {
        unsigned j;

        /*@ loop invariant 1 <= j <= 7;
            loop invariant te_fc_jump == 0;
            loop assigns j, te_fc_jump;
            loop variant 7 - j; */
        for (j = 1; j < 7; j++)
        {
            unsigned k;

            /*@ loop invariant 0 <= k <= j;
                loop invariant te_fc_jump == 0;
                loop assigns k, te_fc_jump;
                loop variant j - k; */
            for (k = 0; k < j; k++)
            {
                uintmax_t uv = te_rand_unsigned_div(0, UINTMAX_MAX, j, k);
                intmax_t v = te_rand_signed_div(-(int)j - (int)k,
                                                (int)j + (int)k, j, k);
                uintmax_t urem;
                intmax_t rem;
                intmax_t exp_rem;

                urem = uv % j;
                if (urem != k)
                {
                    /*@ assert defect: urem != k; */
                    TEST_VERDICT("Invalid unsigned value");
                }
                if ((v < -(int)j - (int)k) || (v > (int)j + (int)k))
                {
                    /*@ assert defect: v < -j - k || v > j + k; */
                    TEST_VERDICT("Signed value not in range: %jd", v);
                }
                rem = v % j;
                exp_rem = v > 0 ? (intmax_t)k : -(intmax_t)k;
                if (rem != exp_rem)
                {
                    /*@ assert defect: rem != exp_rem; */
                    TEST_VERDICT("Invalid signed value");
                }
            }
        }
    }
}

int
main(int argc, char **argv)
{
    unsigned int n_numbers;

    TEST_START;
    TEST_GET_UINT_PARAM(n_numbers);
    if (n_numbers == 0 || n_numbers > MAX_NUMBERS)
    {
        /*@ assert defect: n_numbers == 0 || n_numbers > MAX_NUMBERS; */
        TEST_FAIL("n_numbers is out of range");
    }
    //@ ghost te_fc_checked = 0;

    RING("The first random number "
         "(must be the same if te_rand_seed is the same): %ju",
         te_rand_unsigned(0, UINTMAX_MAX));

    TEST_STEP("Checking random number generator");
    test_random(n_numbers);

    TEST_STEP("Checking random scalar values");
    test_scalar_random(n_numbers);

    TEST_STEP("Checking random number generator with a given remainder");
    test_random_div(n_numbers);

    /*@ assert objective: te_fc_checked == 16; */
    TEST_SUCCESS;

cleanup:

    TEST_END;
}

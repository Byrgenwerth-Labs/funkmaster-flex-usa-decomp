/* e_log10.c - filename ours. Constants from the SN math table. */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

#include "snabi.h"
#include "snmath.h"

static const double two54 = 1.8014398509481984e16;
static const double zero = 0.0;
static const double ivln10 = 0.4342944819032518;
static const double log10_2hi = 0.30102999566361177;
static const double log10_2lo = 3.694239077158931e-13;

/* Split off a power of two before converting the reduced log to base ten. */
SN_ABI
double sn_log10(double x)
{
    int hi, k = 0, negative;
    unsigned int lo;
    double y, z;

    extractWords(x, &hi, &lo);
    if (hi < HIDDEN_BIT) {
        if (((hi & ABS_MASK) | lo) == 0)
            return -two54 / zero;  /* IEEE pole, folded to -infinity on EE */
        if (hi < 0)
            return 0.0;
        k -= 54;
        x *= two54;
        hi = highWord(x);
    }
    if (hi >= EXP_MASK)
        return x + x;
    k += (hi >> HIGH_BITS) - EXP_BIAS;
    negative = (unsigned int)k >> 31;
    hi = (hi & FRACTION) | ((EXP_BIAS - negative) << HIGH_BITS);
    y = k + negative;
    x = withHighWord(x, hi);
    z = y * log10_2lo + sn_log(x) * ivln10;
    return z + y * log10_2hi;
}

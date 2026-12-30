/* s_floor.c - filename ours, following the fdlibm naming convention. */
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

static const double huge = 1.0e300;

/* Round down by clearing fraction bits, carrying for negative x.
 * Call EE dpadd directly to request inexact when discarding a fraction.
 * An unused C addition would be optimized out. */
SN_ABI
double sn_floor(double x)
{
    int hi, exponent;
    unsigned int lo, mask, sum;

    extractWords(x, &hi, &lo);
    exponent = ((hi >> HIGH_BITS) & (EXP_MASK >> HIGH_BITS)) - EXP_BIAS;
    if (exponent < HIGH_BITS) {
        if (exponent < 0) {
            dpadd(x, huge);
            if (hi >= 0)
                hi = lo = 0;
            else if ((hi & ABS_MASK) | lo) {
                hi = SIGN_BIT | ONE_HIGH;
                lo = 0;
            }
        } else {
            mask = FRACTION >> exponent;
            if (((hi & mask) | lo) == 0)
                return x;
            dpadd(x, huge);
            if (hi < 0)
                hi += HIDDEN_BIT >> exponent;
            hi &= ~mask;
            lo = 0;
        }
    } else if (exponent >= FRAC_BITS) {
        if (exponent == EXP_BIAS + 1)
            return x + x;
        return x;
    } else {
        mask = ~0U >> (exponent - HIGH_BITS);
        if (!(lo & mask))
            return x;
        dpadd(x, huge);
        if (hi < 0) {
            if (exponent == HIGH_BITS)
                hi++;
            else {
                sum = lo + (1U << (FRAC_BITS - exponent));
                if (sum < lo)
                    hi++;
                lo = sum;
            }
        }
        lo &= ~mask;
    }
    return fromWords(hi, lo);
}

/* s_floor.c - filename ours, following the fdlibm naming convention. */
#include "snmath.h"

/* EE software double addition. A discarded C sum is optimized out.
 * Calling the runtime directly keeps the inexact operation. */
double dpadd(double x, double y);

static const double huge = 1.0e300;

/* Round down by clearing fraction bits, carrying for negative x.
 * Adding huge requests an inexact exception when a fraction is discarded. */
double sn_floor(double x)
{
    DoubleShape bits;
    int hi, exponent;
    unsigned int lo, mask, sum;

    bits.value = x;
    hi = bits.word.hi;
    lo = bits.word.lo;
    exponent = ((hi & EXP_MASK) >> HIGH_BITS) - EXP_BIAS;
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
    bits.word.hi = hi;
    bits.word.lo = lo;
    return bits.value;
}

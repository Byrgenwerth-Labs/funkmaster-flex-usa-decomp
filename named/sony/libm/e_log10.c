/* e_log10.c - filename ours. Constants from the SN math table. */
#include "snmath.h"

static const double two54 = 1.8014398509481984e16;
static const double zero = 0.0;
static const double ivln10 = 0.4342944819032518;
static const double log10_2hi = 0.30102999566361177;
static const double log10_2lo = 3.694239077158931e-13;

/* Split off a power of two before converting the reduced log to base ten. */
double sn_log10(double x)
{
    DoubleShape bits;
    int hi, k = 0, negative;
    double y, z;

    bits.value = x;
    hi = bits.word.hi;
    if (hi < HIDDEN_BIT) {
        if (((hi & ABS_MASK) | bits.word.lo) == 0)
            return -two54 / zero;  /* IEEE pole, folded to -infinity on EE */
        if (hi < 0)
            return 0.0;
        k -= 54;
        bits.value *= two54;
        hi = bits.word.hi;
    }
    if (hi >= EXP_MASK)
        return bits.value + bits.value;
    k += (hi >> HIGH_BITS) - EXP_BIAS;
    negative = (unsigned int)k >> 31;
    hi = (hi & FRACTION) | ((EXP_BIAS - negative) << HIGH_BITS);
    y = k + negative;
    bits.word.hi = hi;
    z = y * log10_2lo + sn_log(bits.value) * ivln10;
    return z + y * log10_2hi;
}

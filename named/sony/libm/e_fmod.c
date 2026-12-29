/* e_fmod.c - filename ours, following the fdlibm naming convention. */
#include "snmath.h"

static const double Zero[] = { 0.0, -0.0 };

/* Find the exponent of a nonzero magnitude, including subnormals. */
static inline int exponent(int high, unsigned int low)
{
    unsigned int scan;
    int exp;

    if (high >= HIDDEN_BIT)
        return (high >> HIGH_BITS) - EXP_BIAS;
    if (high == 0) {
        exp = MIN_EXP - HIGH_BITS - 1;
        scan = low;
    } else {
        exp = MIN_EXP;
        scan = high << (31 - HIGH_BITS);
    }
    while ((int)scan > 0) {
        scan <<= 1;
        exp--;
    }
    return exp;
}

/* Restore the hidden bit or shift a subnormal into normal position. */
static inline void normalize(int *high, unsigned int *low, int exp)
{
    int shift = MIN_EXP - exp;
    if (shift <= 0)
        *high = (*high & FRACTION) | HIDDEN_BIT;
    else if (shift < 32) {
        *high = (*high << shift) | (*low >> (32 - shift));
        *low <<= shift;
    } else {
        *high = *low << (shift - 32);
        *low = 0;
    }
}

/* Reduce the two-word significands by binary long division, retaining x's sign. */
double sn_fmod(double x, double y)
{
    DoubleShape dividend, divisor;
    int hx, hy, difference, ex, ey, shift;
    unsigned int lx, ly, remainder, sign;

    dividend.value = x;
    divisor.value = y;
    hx = dividend.word.hi;
    lx = dividend.word.lo;
    hy = divisor.word.hi & ABS_MASK;
    ly = divisor.word.lo;
    sign = hx & SIGN_BIT;
    hx ^= sign;
    /* Zero divisor, nonfinite dividend or NaN divisor raises invalid
     * or propagates the NaN via the product and quotient. */
    if (!(hy | ly) || hx >= EXP_MASK || (hy | ((ly | -ly) >> 31)) > EXP_MASK)
        return (x * y) / (x * y);
    if (hx <= hy) {
        if (hx < hy || lx < ly)
            return x;
        if (lx == ly)
            return Zero[sign >> 31];
    }

    ex = exponent(hx, lx);
    ey = exponent(hy, ly);
    normalize(&hx, &lx, ex);
    normalize(&hy, &ly, ey);
    shift = ex - ey;
    while (shift--) {
        difference = hx - hy - (lx < ly);
        remainder = lx - ly;
        if (difference < 0) {
            hx = (hx << 1) + (lx >> 31);
            lx <<= 1;
        } else {
            if (!(difference | remainder))
                return Zero[sign >> 31];
            hx = (difference << 1) + (remainder >> 31);
            lx = remainder << 1;
        }
    }
    difference = hx - hy - (lx < ly);
    remainder = lx - ly;
    if (difference >= 0) {
        hx = difference;
        lx = remainder;
    }
    if (!(hx | lx))
        return Zero[sign >> 31];

    /* Normalize the remainder, then encode its exponent or denormalize it. */
    while (hx < HIDDEN_BIT) {
        hx = (hx << 1) + (lx >> 31);
        lx <<= 1;
        ey--;
    }
    if (ey >= MIN_EXP)
        hx = (hx - HIDDEN_BIT) | ((ey + EXP_BIAS) << HIGH_BITS);
    else {
        shift = MIN_EXP - ey;
        if (shift <= HIGH_BITS) {
            lx = (lx >> shift) | ((unsigned int)hx << (32 - shift));
            hx >>= shift;
        } else {
            if (shift < 32)
                lx = ((unsigned int)hx << (32 - shift)) | (lx >> shift);
            else
                lx = hx >> (shift - 32);
            /* All fraction bits fit in the low word. */
            hx = 0;
        }
    }
    dividend.word.hi = hx | sign;
    dividend.word.lo = lx;
    return dividend.value;
}

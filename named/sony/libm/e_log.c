/* e_log.c - filename ours. The constant names and values survive in .rodata. */
#include "snmath.h"

static const double ln2_hi = 0.6931471803691238;
static const double ln2_lo = 1.9082149292705877e-10;
static const double two54 = 1.8014398509481984e16;
static const double Lg1 = 0.6666666666666735;
static const double Lg2 = 0.3999999999940942;
static const double Lg3 = 0.2857142874366239;
static const double Lg4 = 0.22222198432149784;
static const double Lg5 = 0.1818357216161805;
static const double Lg6 = 0.15313837699209373;
static const double Lg7 = 0.14798198605116586;
static const double zero = 0.0;

/* High-word thresholds used in argument reduction and reconstruction. */
#define SQRT2_ADJUST 0x95f64
#define INTERVAL_LO  0x6147a
#define INTERVAL_HI  0x6b851

/* Reduce x to 2^k (1+f) and approximate log(1+f) about 1.
 * The SN code returns zero on negative inputs. */
double sn_log(double x)
{
    DoubleShape bits;
    int hi, k = 0, adjust, interval;
    double f, dk, s, z, w, even, odd, r, half_square;

    bits.value = x;
    hi = bits.word.hi;
    if (hi < HIDDEN_BIT) {
        if (((hi & ABS_MASK) | bits.word.lo) == 0)
            return -two54 / zero;  /* IEEE pole, folded to -infinity on EE */
        if (hi < 0)
            return zero;
        k -= 54;
        bits.value *= two54;
        hi = bits.word.hi;
    }
    if (hi >= EXP_MASK)
        return bits.value + bits.value;
    k += (hi >> HIGH_BITS) - EXP_BIAS;
    hi &= FRACTION;
    /* Keep the significand between sqrt(1/2) and sqrt(2). */
    adjust = (hi + SQRT2_ADJUST) & HIDDEN_BIT;
    bits.word.hi = hi | (adjust ^ ONE_HIGH);
    k += adjust >> HIGH_BITS;
    f = bits.value - 1.0;
    if (((hi + 2) & FRACTION) < 3) {
        if (f == zero) {
            if (!k)
                return zero;
            dk = k;
            return dk * ln2_hi + dk * ln2_lo;
        }
        r = f * f * (0.5 - f * (1.0 / 3.0));
        if (!k)
            return f - r;
        dk = k;
        return dk * ln2_hi - ((r - dk * ln2_lo) - f);
    }

    s = f / (2.0 + f);
    dk = k;
    z = s * s;
    w = z * z;
    /* Select the reconstruction that avoids losing low bits near sqrt(2). */
    interval = (hi - INTERVAL_LO) | (INTERVAL_HI - hi);
    even = w * (Lg2 + w * (Lg4 + w * Lg6));
    odd = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
    r = odd + even;
    if (interval > 0) {
        half_square = 0.5 * f * f;
        if (!k)
            return f - (half_square - s * (half_square + r));
        return dk * ln2_hi - ((half_square - (s * (half_square + r) + dk * ln2_lo)) - f);
    }
    if (k)
        return dk * ln2_hi - ((s * (f - r) - dk * ln2_lo) - f);
    return f - s * (f - r);
}

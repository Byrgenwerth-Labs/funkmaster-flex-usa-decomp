#ifndef STRSCAN_H
#define STRSCAN_H
#include "ee.h"

/* EE packed operations for aligned strings. A zero byte has its top bit
 * set after subtraction by one, but not before it. The doubleword version
 * can borrow between bytes since only the existence of a zero matters. */
#define ONES  0x0101010101010101UL
#define HIGHS 0x8080808080808080UL
#define HAS_ZERO(x) (((x) - ONES) & ~(x) & HIGHS)
#define ALIGNED_TO(address, type) (!((u_int)(address) & (sizeof(type) - 1)))

/* EE assembly. Replicate a doubleword in both halves of a quadword. */
static __inline__ u_long128 repeat64(u_long pattern)
{
    u_long128 result;
    __asm__("pcpyld %0, %1, %1" : "=r"(result) : "r"(pattern));
    return result;
}

/* EE assembly. Fold the halves together for a nonzero test. */
static __inline__ u_long any128(u_long128 value)
{
    u_long upper, bits;
    __asm__("pcpyud %0, %2, $0\n\tor %1, %0, %2"
            : "=&r"(upper), "=r"(bits) : "r"(value));
    return bits;
}

/* EE assembly. Subtract one in each byte and retain the high bits of zero lanes. */
static __inline__ u_long zero128(u_long128 value)
{
    u_long128 less, inverse, bits;
    __asm__("psubb %0, %1, %2" : "=r"(less) : "r"(value), "r"(repeat64(ONES)));
    __asm__("pnor %0, $0, %1" : "=r"(inverse) : "r"(value));
    __asm__("pand %0, %1, %2" : "=r"(bits) : "r"(less), "r"(inverse));
    __asm__("pand %0, %1, %2" : "=r"(bits) : "r"(bits), "r"(repeat64(HIGHS)));
    return any128(bits);
}

/* EE assembly. Mark differing bits in a pair of quadwords. */
static __inline__ u_long128 xor128(u_long128 left, u_long128 right)
{
    u_long128 diff;
    __asm__("pxor %0, %1, %2" : "=r"(diff) : "r"(left), "r"(right));
    return diff;
}

char *strcpy(char *dest, const char *source);

#endif

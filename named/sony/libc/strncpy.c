/* strncpy.c (name ours). Aligned EE string copy. */
#include "ee_types.h"
#define ONES  0x0101010101010101UL
#define HIGHS 0x8080808080808080UL

/* Test all sixteen bytes with the original packed MMI operations. */
static inline u_long zeroMask(u_long128 data, u_long128 ones, u_long128 highs)
{
    u_long128 inverted, mask;
    u_long lower, upper;
    __asm__("pnor %0,$0,%1" : "=r"(inverted) : "r"(data));
    __asm__("psubb %0,%1,%2" : "=r"(mask) : "r"(data), "r"(ones));
    __asm__("pand %0,%1,%2" : "=r"(mask) : "r"(mask), "r"(inverted));
    /* Keep the low half and bring the high half into a scalar register. */
    __asm__("pand %0,%2,%3\n\tpcpyud %1,%0,$0"
            : "=r"(lower), "=r"(upper) : "r"(mask), "r"(highs));
    return lower | upper;
}

/* Copy complete aligned words until a NUL byte occurs. EE MMI broadcasts
 * the two byte masks. Finish in bytes and zero-pad the destination. */
char *strncpy(char *dst, const char *src, size_t n)
{
    char *p = dst;
    u_int alignment = (u_int)dst | (u_int)src;
    if (!(alignment & (sizeof(u_long128) - 1))) {
        u_long128 ones, highs;
        __asm__("pcpyld %0,%1,%1" : "=r"(ones) : "r"(ONES));
        __asm__("pcpyld %0,%1,%1" : "=r"(highs) : "r"(HIGHS));
        while (n >= sizeof(u_long128) && !zeroMask(*(const u_long128 *)src, ones, highs)) {
            *(u_long128 *)p = *(const u_long128 *)src;
            p += sizeof(u_long128);
            src += sizeof(u_long128);
            n -= sizeof(u_long128);
        }
    } else if (!(alignment & (sizeof(u_long) - 1))) {
        while (n >= sizeof(u_long)) {
            u_long word = *(const u_long *)src;
            if ((word - ONES) & ~word & HIGHS) break;
            *(u_long *)p = word;
            p += sizeof(u_long);
            src += sizeof(u_long);
            n -= sizeof(u_long);
        }
    }
    while (n) {
        --n;
        if (!(*p++ = *src++)) break;
    }
    while (n--) {
        *p++ = 0;
    }
    return dst;
}

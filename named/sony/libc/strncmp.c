/* File name ours. */
#include "ee.h"

#define ONES 0x0101010101010101UL
#define HIGH 0x8080808080808080UL
#define HAS_ZERO(x) (((x) - ONES) & ~(x) & HIGH)

/* Compare aligned blocks, falling back to individual bytes on a difference.
   The quadword path uses EE multimedia assembly for parallel byte and word arithmetic. */
int strncmp(const char *left, const char *right, size_t n)
{
    if (!n)
        return 0;
    if (!(((u_int)left | (u_int)right) & 7)) {
        if (!(((u_int)left | (u_int)right) & 15) && n >= sizeof(u_long128)) {
            const u_long128 *a = (const u_long128 *)left;
            const u_long128 *b = (const u_long128 *)right;
            u_long128 ones, high, diff, mask;
            u_long folded;
            __asm__("pcpyld %0,%1,%1" : "=r"(ones) : "r"(ONES));
            __asm__("pcpyld %0,%1,%1" : "=r"(high) : "r"(HIGH));
            while (n >= sizeof(*a)) {
                __asm__("psubw %0,%1,%2" : "=r"(diff) : "r"(*a), "r"(*b));
                __asm__("pcpyud %0,%1,$0\n\tor %0,%0,%1" : "=&r"(folded) : "r"(diff));
                if (folded)
                    break;
                n -= sizeof(*a);
                if (!n)
                    return 0;
                __asm__("pnor %0,$0,%1" : "=r"(mask) : "r"(*a));
                __asm__("psubb %0,%1,%2" : "=r"(diff) : "r"(*a), "r"(ones));
                __asm__("pand %0,%1,%2" : "=r"(diff) : "r"(diff), "r"(mask));
                __asm__("pand %0,%1,%2" : "=r"(mask) : "r"(diff), "r"(high));
                __asm__("pcpyud %0,%1,$0\n\tor %0,%0,%1" : "=&r"(folded) : "r"(mask));
                if (folded)
                    return 0;
                a++;
                b++;
            }
            left = (const char *)a;
            right = (const char *)b;
        } else {
            const u_long *a = (const u_long *)left;
            const u_long *b = (const u_long *)right;
            while (n >= sizeof(*a) && *a == *b) {
                n -= sizeof(*a);
                if (!n || HAS_ZERO(*a))
                    return 0;
                a++;
                b++;
            }
            left = (const char *)a;
            right = (const char *)b;
        }
    }
    while (n-- && *left == *right) {
        if (!n || !*left)
            return 0;
        left++;
        right++;
    }
    return (u_char)*left - (u_char)*right;
}

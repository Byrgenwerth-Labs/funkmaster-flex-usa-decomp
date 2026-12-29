/* memchr.c - filename ours. */
#include "ee.h"

/* Search aligned quadwords with the original EE multimedia instructions.
 * For each byte of x = data XOR key, (x - 1) & ~x has bit 7 set iff x is 0.
 * Scan the first candidate block and any tail byte by byte. */
void *memchr(const void *src, int c, unsigned int length)
{
    const unsigned char *p = src;
    unsigned char key = c;

    if (length >= sizeof(u_long128) && !((unsigned int)p & 15)) {
        const u_long128 *block = (const u_long128 *)p;
        unsigned long pair = ((unsigned long)key << 8) + key;
        unsigned long ones = 0x0101010101010101UL;
        unsigned long high = 0x8080808080808080UL;
        u_long128 pattern, mask;

        __asm__("pcpyh %0,%1\n\tpcpyld %0,%0,%0" : "=r"(pattern) : "r"(pair));
        __asm__("pcpyld %0,%1,%1" : "=r"(mask) : "r"(high));
        do {
            u_long128 x, diff, inverse;
            unsigned long found;

            __asm__("pxor %0,%1,%2" : "=r"(x) : "r"(*block), "r"(pattern));
            __asm__("pcpyld %0,%1,%1" : "=r"(diff) : "r"(ones));
            __asm__("pnor %0,$0,%1" : "=r"(inverse) : "r"(x));
            __asm__("psubb %0,%1,%2" : "=r"(x) : "r"(x), "r"(diff));
            __asm__("pand %0,%1,%2" : "=r"(x) : "r"(x), "r"(inverse));
            __asm__("pand %0,%1,%2" : "=r"(x) : "r"(x), "r"(mask));
            __asm__("pcpyud %0,%1,%1\n\tor %0,%1,%0" : "=&r"(found) : "r"(x));
            if (found)
                break;
            block++;
            length -= sizeof(*block);
        } while (length >= sizeof(*block));
        p = (const unsigned char *)block;
    }
    while (length--) {
        if (*p == key)
            return (void *)p;
        p++;
    }
    return 0;
}

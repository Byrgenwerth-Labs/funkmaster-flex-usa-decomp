/* memset.c (name ours). EE aligned fill. */
#include "ee_types.h"

/* Use the original MMI halfword and doubleword broadcasts for wide fills.
 * The tail and the unaligned case are byte stores. */
void *memset(void *dst, int value, size_t n)
{
    u_char *p = dst;
    if (n >= sizeof(u_long) && !((u_int)p & 15)) {
        u_long byte = value & 255;
        u_long pair = (byte << 8) | byte;
        u_long word;
        u_long128 quad;
        __asm__("pcpyh %0,%1" : "=r"(word) : "r"(pair));
        __asm__("pcpyld %0,%1,%1" : "=r"(quad) : "r"(word));
        while (n >= 2 * sizeof(quad)) {
            *(u_long128 *)p = quad;
            p += sizeof(quad);
            *(u_long128 *)p = quad;
            p += sizeof(quad);
            n -= 2 * sizeof(quad);
        }
        while (n >= sizeof(word)) {
            *(u_long *)p = word;
            p += sizeof(word);
            n -= sizeof(word);
        }
    }
    while (n--) {
        *p++ = value;
    }
    return dst;
}

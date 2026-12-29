/* File name ours. */
#include "ee.h"

#define BLOCK_SIZE (2 * sizeof(u_long128))

/* Copy backwards on overlap. Copy aligned forward blocks two quadwords at a time. */
void *memmove(void *dst, const void *src, size_t size)
{
    int n = size;
    char *out = dst;
    const char *in = src;
    if (in < out && out < in + n) {
        out += n;
        in += n;
        while (n--)
            *--out = *--in;
    } else {
        if (n >= BLOCK_SIZE && !(((u_int)in | (u_int)out) & 15)) {
            u_long128 *to = (u_long128 *)out;
            const u_long128 *from = (const u_long128 *)in;
            u_long *d;
            const u_long *s;
            while (n >= BLOCK_SIZE) {
                *to++ = *from++;
                *to++ = *from++;
                n -= BLOCK_SIZE;
            }
            d = (u_long *)to;
            s = (const u_long *)from;
            while (n >= sizeof(u_long)) {
                *d++ = *s++;
                n -= sizeof(u_long);
            }
            out = (char *)d;
            in = (const char *)s;
        }
        while (n--)
            *out++ = *in++;
    }
    return dst;
}

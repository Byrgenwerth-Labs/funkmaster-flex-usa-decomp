/* File name ours. */
#include "ee.h"

/* Copy aligned blocks two quadwords at a time, then doublewords and bytes. */
void *memcpy(void *dest, const void *src, size_t length)
{
    u_char *out = dest;
    const u_char *in = src;
    int count = length;
    if (count >= 2 * sizeof(u_long128) &&
        !(((u_int)in | (u_int)out) & (sizeof(u_long128) - 1))) {
        u_long128 *qd = (u_long128 *)out;
        const u_long128 *qs = (const u_long128 *)in;
        u_long *dd;
        const u_long *ds;
        do {
            qd[0] = qs[0];
            qd[1] = qs[1];
            qd += 2;
            qs += 2;
            count -= 2 * sizeof(*qd);
        } while (count >= 2 * sizeof(*qd));
        dd = (u_long *)qd;
        ds = (const u_long *)qs;
        while (count >= sizeof(*dd)) {
            *dd++ = *ds++;
            count -= sizeof(*dd);
        }
        out = (u_char *)dd;
        in = (const u_char *)ds;
    }
    while (count--) {
        *out++ = *in++;
    }
    return dest;
}

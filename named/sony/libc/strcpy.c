/* File name ours. */
#include "strscan.h"

/* Use EE assembly to test blocks for NUL, then copy through the terminator. */
char *strcpy(char *dest, const char *source)
{
    char *start = dest;
    u_int alignment = (u_int)source | (u_int)dest;
    if (ALIGNED_TO(alignment, u_long)) {
        if (ALIGNED_TO(alignment, u_long128)) {
            u_long128 *out = (u_long128 *)dest;
            const u_long128 *in = (const u_long128 *)source;
            while (!zero128(*in)) {
                *out++ = *in++;
            }
            dest = (char *)out;
            source = (const char *)in;
        } else {
            u_long *out = (u_long *)dest;
            const u_long *in = (const u_long *)source;
            while (!HAS_ZERO(*in)) {
                *out++ = *in++;
            }
            dest = (char *)out;
            source = (const char *)in;
        }
    }
    while ((*dest++ = *source++)) {
    }
    return start;
}

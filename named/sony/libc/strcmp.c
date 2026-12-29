/* File name ours. */
#include "strscan.h"

/* Use EE packed subtraction in assembly for aligned blocks, then compare unsigned bytes. */
int strcmp(const char *a, const char *b)
{
    u_int alignment = (u_int)a | (u_int)b;
    if (ALIGNED_TO(alignment, u_long)) {
        if (ALIGNED_TO(alignment, u_long128)) {
            const u_long128 *left = (const u_long128 *)a;
            const u_long128 *right = (const u_long128 *)b;
            u_long128 diff;
            for (;;) {
                __asm__("psubw %0, %1, %2" : "=r"(diff) : "r"(*left), "r"(*right));
                if (any128(diff)) {
                    break;
                }
                if (zero128(*left)) {
                    return 0;
                }
                left++;
                right++;
            }
            a = (const char *)left;
            b = (const char *)right;
        } else {
            const u_long *left = (const u_long *)a;
            const u_long *right = (const u_long *)b;
            while (*left == *right) {
                if (HAS_ZERO(*left)) {
                    return 0;
                }
                left++;
                right++;
            }
            a = (const char *)left;
            b = (const char *)right;
        }
    }
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (u_char)*a - (u_char)*b;
}

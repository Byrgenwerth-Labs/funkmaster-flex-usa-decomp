/* File name ours. */
#include "strscan.h"

/* Skip equal quadwords with EE packed XOR assembly, then compare unsigned bytes. */
int memcmp(const void *left, const void *right, size_t count)
{
    const u_char *a = left;
    const u_char *b = right;
    if (count >= sizeof(u_long128) && ALIGNED_TO((u_int)a | (u_int)b, u_long128)) {
        do {
            u_long128 leftBlock = *(const u_long128 *)a;
            u_long128 rightBlock = *(const u_long128 *)b;
            if (any128(xor128(rightBlock, leftBlock))) {
                break;
            }
            a += sizeof(leftBlock);
            b += sizeof(rightBlock);
            count -= sizeof(leftBlock);
        } while (count >= sizeof(u_long128));
    }
    while (count--) {
        if (*a != *b) {
            return *a - *b;
        }
        a++;
        b++;
    }
    return 0;
}

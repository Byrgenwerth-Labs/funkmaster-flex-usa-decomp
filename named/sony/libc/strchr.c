/* File name ours. */
#include "strscan.h"

/* Scan aligned blocks for a match or NUL using EE packed byte tests in assembly. */
char *strchr(const char *string, int character)
{
    u_char match = character;
    if (ALIGNED_TO(string, u_long)) {
        u_long pattern = match;
        pattern += pattern << 8;
        pattern += pattern << 16;
        pattern += pattern << 32;
        if (ALIGNED_TO(string, u_long128)) {
            const u_long128 *quad = (const u_long128 *)string;
            u_long128 needle = repeat64(pattern);
            while (!zero128(*quad) && !zero128(xor128(*quad, needle))) {
                quad++;
            }
            string = (const char *)quad;
        } else {
            const u_long *word = (const u_long *)string;
            while (!HAS_ZERO(*word) && !HAS_ZERO(*word ^ pattern)) {
                word++;
            }
            string = (const char *)word;
        }
    }
    while (*string && (u_char)*string != match) {
        string++;
    }
    return (u_char)*string == match ? (char *)string : NULL;
}

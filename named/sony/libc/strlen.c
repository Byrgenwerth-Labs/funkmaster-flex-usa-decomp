/* File name ours. */
#include "strscan.h"

/* Use EE packed byte tests in assembly to locate the block containing NUL. */
size_t strlen(const char *string)
{
    const char *cursor = string;
    if (ALIGNED_TO(cursor, u_long)) {
        if (ALIGNED_TO(cursor, u_long128)) {
            const u_long128 *quad = (const u_long128 *)cursor;
            while (!zero128(*quad)) {
                quad++;
            }
            cursor = (const char *)quad;
        } else {
            const u_long *word = (const u_long *)cursor;
            while (!HAS_ZERO(*word)) {
                word++;
            }
            cursor = (const char *)word;
        }
    }
    while (*cursor) {
        cursor++;
    }
    return cursor - string;
}

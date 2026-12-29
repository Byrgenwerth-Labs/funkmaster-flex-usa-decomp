/* File name ours. */
#include "strscan.h"

/* Find NUL with EE packed byte tests in assembly, then append the source. */
char *strcat(char *dest, const char *source)
{
    char *cursor = dest;
    if (ALIGNED_TO(cursor, u_long)) {
        if (ALIGNED_TO(cursor, u_long128)) {
            u_long128 *quad = (u_long128 *)cursor;
            while (!zero128(*quad)) {
                quad++;
            }
            cursor = (char *)quad;
        } else {
            u_long *word = (u_long *)cursor;
            while (!HAS_ZERO(*word)) {
                word++;
            }
            cursor = (char *)word;
        }
    }
    while (*cursor) {
        cursor++;
    }
    strcpy(cursor, source);
    return dest;
}

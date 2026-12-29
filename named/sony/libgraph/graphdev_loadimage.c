/* Host to local transfer. Original graphdev.c. File suffix ours to preserve object boundaries. */
#include "graph.h"

#define WAIT_GIF() while (READ_HW(D2_CHCR) & DMA_STR) { \
    if (count++ > DMA_TIMEOUT) { \
        scePrintf("sceGsExecLoadImage: DMA Ch.2 does not terminate\r\n"); \
        return -1; \
    } \
}

/* Send the GIF setup packet, then launch image DMA via the channel registers. */
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *srcaddr)
{
    u_int count = 0;
    WAIT_GIF();
    WRITE_HW(D2_QWC, sizeof(*lp) / 16);
    setMadr(D2_MADR, lp);
    WRITE_HW(D2_CHCR, DMA_SEND);
    WAIT_GIF();
    WRITE_HW(D2_QWC, lp->giftag1.NLOOP);
    setMadr(D2_MADR, srcaddr);
    WRITE_HW(D2_CHCR, DMA_SEND);
    return 0;
}

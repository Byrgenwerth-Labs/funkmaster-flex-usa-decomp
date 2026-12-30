#include "graph.h"
#include "dma.h"

#define D2_CHCR (*(u_int *)0x1000a000)
#define D2_MADR (*(u_int *)0x1000a010)
#define D2_QWC  (*(u_int *)0x1000a020)
#define DMA_TIMEOUT 0x1000000
#define DMA_ADDRESS 0x0fffffff
#define DMA_SPR 0x80000000
#define SPR_BASE 0x70000000

/* Poll the GIF channel and send the draw environment via EE DMA register assembly. */
int sceGsPutDrawEnv(sceGifTag *giftag)
{
    u_int count = 0;
    u_int madr;

    if (readEEReg(&D2_CHCR) & DMA_START) {
        do {
            if (count++ > DMA_TIMEOUT) {
                scePrintf("sceGsPutDrawEnv: DMA Ch.2 does not terminate\r\n");
                return -1;
            }
        } while (readEEReg(&D2_CHCR) & DMA_START);
    }
    WRITE_DMA(D2_QWC, giftag->NLOOP + 1);
    if (((u_int)giftag & SPR_BASE) == SPR_BASE)
        madr = ((u_int)giftag & DMA_ADDRESS) | DMA_SPR;
    else
        madr = (u_int)giftag & DMA_ADDRESS;
    WRITE_DMA(D2_MADR, madr);
    WRITE_DMA(D2_CHCR, DMA_FROM_MEM | DMA_START);
    return 0;
}

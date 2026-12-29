/* File name is ours. */
#include "graph.h"
#include "dma.h"

#define D2_CHCR (*(u_int *)0x1000a000)
#define D2_MADR (*(u_int *)0x1000a010)
#define D2_QWC  (*(u_int *)0x1000a020)
#define DMA_TIMEOUT 0x1000000U
#define SCRATCHPAD_MASK 0x70000000U
#define PHYSICAL_MASK 0x0fffffffU
#define DMA_SPR_BIT 0x80000000U

/* Send a draw-environment GIF packet over DMA channel 2 after waiting for idle. */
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
    if (((u_int)giftag & SCRATCHPAD_MASK) == SCRATCHPAD_MASK)
        madr = ((u_int)giftag & PHYSICAL_MASK) | DMA_SPR_BIT;
    else
        madr = (u_int)giftag & PHYSICAL_MASK;
    WRITE_DMA(D2_MADR, madr);
    WRITE_DMA(D2_CHCR, DMA_FROM_MEM | DMA_START);
    return 0;
}

/* Local to host transfer. Original graphdev.c. */
#include "graph.h"

#define WAIT_VIF_DMA() while (READ_HW(D1_CHCR) & DMA_STR) { \
    if (count++ > DMA_TIMEOUT) { \
        scePrintf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n"); \
        return -1; \
    } \
}

/* Reset the GS bus, GIF and VIF1 through their control registers on timeout. */
static __inline__ void resetTransfer(void)
{
    WRITE_HW64(GS_CSR, GS_FLUSH);
    WRITE_HW64(GS_BUSDIR, 0);
    WRITE_HW(GIF_CTRL, 1);
    WRITE_HW(VIF1_FBRST, 1);
}

#define WAIT_DATA() while (!(READ_HW(VIF1_STAT) & VIF1_FQC)) { \
    if (count++ > DMA_TIMEOUT) { \
        scePrintf("sceGsExecStoreImage: Enough data does not reach VIF1\n"); \
        resetTransfer(); \
        return -1; \
    } \
}

/* Read back a GS rectangle. DMA handles blocks of eight quadwords. Drain the
   rest through the VIF1 FIFO, copying only the requested bytes of the tail.
   Device registers and FIFO use explicit EE transfer instructions. */
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr)
{
    static u_int init_mp3[4] __attribute__((aligned(16))) = { VIF_MSKPATH3, 0, 0, 0 };
    int dma = 0, whole = 0, tail = 0, discard = 0;
    u_int count = 0;
    int rows = 0, bytes, i, imr;
    int w = sp->trxreg.RRW, h = sp->trxreg.RRH;
    QWORD last;

    switch ((int)sp->bitbltbuf.SPSM) {
    case GS_PSMCT32:
    case GS_PSMZ32:
        bytes = w * h * 4;
        dma = (bytes >> 4) & ~7U;
        whole = (bytes >> 4) & 7;
        tail = bytes & 15;
        if (tail) {
            rows = (h + 3) & ~3U;
            discard = (w * rows >> 2) - dma - whole - 1;
        } else {
            rows = h;
            discard = 0;
        }
        break;
    case GS_PSMCT24:
    case GS_PSMZ24:
        bytes = w * h * 3;
        dma = (bytes >> 4) & ~7U;
        whole = (bytes >> 4) & 7;
        tail = bytes & 15;
        if (tail) {
            rows = (h + 15) & ~15U;
            discard = (w * rows * 3 >> 4) - dma - whole - 1;
        } else {
            rows = h;
            discard = 0;
        }
        break;
    case GS_PSMCT16:
    case GS_PSMCT16S:
    case GS_PSMZ16:
    case GS_PSMZ16S:
        bytes = w * h * 2;
        dma = (bytes >> 4) & ~7U;
        whole = (bytes >> 4) & 7;
        tail = bytes & 15;
        if (tail) {
            rows = (h + 7) & ~7U;
            discard = (w * rows >> 3) - dma - whole - 1;
        } else {
            rows = h;
            discard = 0;
        }
        break;
    case GS_PSMT8:
    case GS_PSMT8H:
        bytes = w * h;
        dma = (bytes >> 4) & ~7U;
        whole = (bytes >> 4) & 7;
        tail = bytes & 15;
        if (tail) {
            rows = (h + 7) & ~7U;
            discard = (w * rows >> 4) - dma - whole - 1;
        } else {
            rows = h;
            discard = 0;
        }
        break;
    case GS_PSMT4:
    case GS_PSMT4HL:
    case GS_PSMT4HH:
        bytes = (w * h) >> 1;
        dma = (bytes >> 4) & ~7U;
        whole = (bytes >> 4) & 7;
        tail = bytes & 15;
        if (tail) {
            rows = (h + 7) & ~7U;
            discard = (w * rows >> 5) - dma - whole - 1;
        } else {
            rows = h;
            discard = 0;
        }
        break;
    }
    if (tail) {
        u_long *trxreg = UNCACHED(&sp->trxreg);
        *trxreg = sp->trxreg.RRW | ((u_long)rows << 32);
    }

    WAIT_VIF_DMA();
    imr = GsPutIMR(GsGetIMR() | GS_FINISH_MASK);
    WRITE_HW64(GS_CSR, GS_FINISH);
    WRITE_HW(D1_QWC, sizeof(*sp) / 16);
    setMadr(D1_MADR, sp);
    WRITE_HW(D1_CHCR, DMA_SEND);
    WAIT_VIF_DMA();
    while (!(READ_HW64(GS_CSR) & GS_FINISH)) {
        if (count++ > DMA_TIMEOUT) {
            scePrintf("sceGsExecStoreImage: GS does not terminate\r\n");
            PUSH_Q(VIF1_FIFO, *(u_long128 *)init_mp3);
            return -1;
        }
    }

    WRITE_HW(VIF1_STAT, VIF1_REVERSE);
    WRITE_HW64(GS_BUSDIR, 1);
    if (dma) {
        WRITE_HW(D1_QWC, dma);
        setMadr(D1_MADR, dstaddr);
        WRITE_HW(D1_CHCR, DMA_STR);
        while (READ_HW(D1_CHCR) & DMA_STR) {
            if (count++ > DMA_TIMEOUT) {
                scePrintf("sceGsExecStoreImage: DMA Ch.1 (GS->MEM) does not terminate\r\n");
                resetTransfer();
                return -1;
            }
        }
    }
    for (i = 0; i < whole; ++i) {
        WAIT_DATA();
        dstaddr[dma + i] = POP_Q(VIF1_FIFO);
    }
    if (tail) {
        WAIT_DATA();
        last.q = POP_Q(VIF1_FIFO);
        for (i = 0; i < tail; ++i)
            ((u_char *)&dstaddr[dma + whole])[i] = last.c[i];
        for (i = 0; i < discard; ++i) {
            WAIT_DATA();
            /* Drain the padding rows through the same scratch quadword. */
            last.q = POP_Q(VIF1_FIFO);
        }
    }
    WRITE_HW(VIF1_STAT, 0);
    WRITE_HW64(GS_BUSDIR, 0);
    GsPutIMR(imr);
    WRITE_HW64(GS_CSR, GS_FINISH);
    PUSH_Q(VIF1_FIFO, *(u_long128 *)init_mp3);
    return 0;
}

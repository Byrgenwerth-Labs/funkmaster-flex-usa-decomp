/* csc.c - IPU colour conversion, from MPEG macroblocks to RGB32. */
#include "libmpeg.h"
#include "kernel.h"

enum {
    FROM_IPU = 3, TO_IPU = 4, MAX_QWC = 0xffff, QWORD_BYTES = 16,
    INPUT_QWC = sizeof(sceIpuRAW8) / QWORD_BYTES,
    OUTPUT_QWC = sizeof(sceIpuRGB32) / QWORD_BYTES,
    MAX_BLOCKS = MAX_QWC / OUTPUT_QWC
};
#define IPU_CSC    0x70000000
#define IPU_ECD    0x4000
#define IPU_RESET  0x40000000
#define IPU_BUSY   0x80000000U

/* Read asynchronously updated words on each poll. Our helper keeps the
 * EE compiler from caching a status read across loop iterations. */
static int readStatus(const int *status)
{
    return *status;
}

/* Our helper issues the start write after programming MADR and QWC. Keeping the
 * launch separate stops the scheduler moving it before either parameter. */
static void startDma(int *control, int command)
{
    *control = command;
}

/* Convert a single DMA block and give the application background time. */
static void _doCSC(MpegDecoder *dec, sceIpuRGB32 *rgb, int blocks)
{
    sceMpegCbData cb;
    int qwc = blocks * OUTPUT_QWC;
    int intr;

    while (readStatus(&IPU_CTRL) & IPU_BUSY)
        ;
    intr = DIntr();
    D3_MADR = DMA_ADDR(rgb);
    D3_QWC = qwc;
    startDma(&D3_CHCR, DMA_START);
    if (intr)
        EIntr();
    _sendIpuCommand(dec, IPU_CSC | blocks);
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(dec->mp, &cb);
    while (readStatus(&D3_CHCR) & DMA_START)
        ;
    while (readStatus(&IPU_CTRL) & IPU_BUSY)
        ;
}

/* Channel 3 interrupt: issue the next full or partial output transfer.
 * The original interrupt exits use the EE sync and ei instructions. */
static int _ch3dmaCSC(int channel, CscOutput *out)
{
    D_STAT = 1 << FROM_IPU;
    out->completed++;
    if (D3_QWC || (D3_CHCR & DMA_START)) {
        out->error = 1;
        __asm__("sync\n\tei");
        return 0;
    }
    if (out->completed < out->transfers - 1) {
        D3_MADR = out->next;
        D3_QWC = MAX_BLOCKS * OUTPUT_QWC;
        startDma(&D3_CHCR, DMA_START);
        IPU_CMD = IPU_CSC | MAX_BLOCKS;
        out->next = DMA_ADDR(out->next + MAX_BLOCKS * OUTPUT_QWC * QWORD_BYTES);
    } else if (out->completed == out->transfers - 1) {
        out->blocks -= out->completed * MAX_BLOCKS;
        D3_MADR = out->next;
        D3_QWC = out->blocks * OUTPUT_QWC;
        startDma(&D3_CHCR, DMA_START);
        IPU_CMD = IPU_CSC | out->blocks;
    }
    __asm__("sync\n\tei");
    return 0;
}

/* Split a large image across successive channel 3 interrupts. */
static void _doCSC2(MpegDecoder *dec, sceIpuRGB32 *rgb, int blocks)
{
    sceMpegCbData cb;
    CscOutput out;
    int id, intr;

    out.blocks = blocks;
    out.next = DMA_ADDR(rgb + MAX_BLOCKS);
    out.error = 0;
    out.completed = 0;
    out.transfers = blocks / MAX_BLOCKS + 1;
    while (readStatus(&IPU_CTRL) & IPU_BUSY)
        ;
    id = AddDmacHandler2(FROM_IPU, _ch3dmaCSC, 0, &out);
    D_STAT = 1 << FROM_IPU;
    EnableDmac(FROM_IPU);
    intr = DIntr();
    D3_MADR = DMA_ADDR(rgb);
    D3_QWC = MAX_BLOCKS * OUTPUT_QWC;
    startDma(&D3_CHCR, DMA_START);
    if (intr)
        EIntr();
    IPU_CMD = IPU_CSC | MAX_BLOCKS;
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(dec->mp, &cb);
    while (readStatus(&out.completed) < out.transfers)
        ;
    if (out.error)
        _Error(dec, "CSC handler error\n");
    while (readStatus(&IPU_CTRL) & IPU_BUSY)
        ;
    DisableDmac(FROM_IPU);
    RemoveDmacHandler(FROM_IPU, id);
}

/* Channel 4 interrupt: continue feeding the IPU until all input is sent.
 * Both interrupt exits have the original EE sync and ei instructions. */
static int _ch4dma(int channel, CscInput *in)
{
    D_STAT = 1 << TO_IPU;
    if (!in->remaining) {
        __asm__("sync\n\tei");
        return 1;
    }
    if (in->remaining > MAX_QWC) {
        D4_MADR = in->next;
        D4_QWC = MAX_QWC;
        startDma(&D4_CHCR, DMA_TO_IPU);
        in->remaining -= MAX_QWC;
        in->next = DMA_ADDR(in->next + MAX_QWC * QWORD_BYTES);
    } else {
        D4_MADR = in->next;
        D4_QWC = in->remaining;
        startDma(&D4_CHCR, DMA_TO_IPU);
        in->remaining = 0;
    }
    __asm__("sync\n\tei");
    return 0;
}

/* Suspend normal decoding, convert the reference image and restart DMA. */
void _csc_storeRefImage(MpegDecoder *dec, MpegRefImage *ref)
{
    sceMpegCbData cb;
    CscInput in;
    int id, intr;
    int blocks = ref->mb_width * ref->mb_height;

    cb.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(dec->mp, &cb);
    if (IPU_CTRL & IPU_ECD)
        IPU_CTRL = IPU_RESET;
    while (readStatus(&IPU_CTRL) & IPU_BUSY)
        ;
    _sendIpuCommand(dec, IPU_BCLR);
    while (readStatus(&IPU_CTRL) & IPU_BUSY)
        ;

    in.next = DMA_ADDR(ref->data);
    in.remaining = blocks * INPUT_QWC;
    if (in.remaining > MAX_QWC) {
        id = AddDmacHandler2(TO_IPU, _ch4dma, 0, &in);
        D_STAT = 1 << TO_IPU;
        EnableDmac(TO_IPU);
        intr = DIntr();
        D4_MADR = in.next;
        D4_QWC = MAX_QWC;
        startDma(&D4_CHCR, DMA_TO_IPU);
        if (intr)
            EIntr();
        in.next = DMA_ADDR(in.next + MAX_QWC * QWORD_BYTES);
        in.remaining -= MAX_QWC;
        if (blocks <= MAX_BLOCKS)
            _doCSC(dec, dec->rgb, blocks);
        else
            _doCSC2(dec, dec->rgb, blocks);
        DisableDmac(TO_IPU);
        RemoveDmacHandler(TO_IPU, id);
    } else {
        intr = DIntr();
        D4_MADR = DMA_ADDR(ref->data);
        D4_QWC = in.remaining;
        startDma(&D4_CHCR, DMA_TO_IPU);
        if (intr)
            EIntr();
        in.remaining = 0;
        if (blocks <= MAX_BLOCKS)
            _doCSC(dec, dec->rgb, blocks);
        else
            _doCSC2(dec, dec->rgb, blocks);
    }
    cb.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(dec->mp, &cb);
}

/* csc.c - IPU colour conversion, from MPEG macroblocks to RGB32.
 * Hardware accesses use the EE register helpers in libmpeg.h. */
#include "libmpeg.h"
#include "kernel.h"

enum {
    FROM_IPU = 3, TO_IPU = 4, MAX_QWC = 0xffff, QWORD_BYTES = 16,
    INPUT_QWC = sizeof(sceIpuRAW8) / QWORD_BYTES,
    OUTPUT_QWC = sizeof(sceIpuRGB32) / QWORD_BYTES,
    MAX_BLOCKS = MAX_QWC / (int)OUTPUT_QWC  /* signed block count */
};
#define IPU_CSC    0x70000000
#define IPU_ECD    0x4000
#define IPU_RESET  0x40000000

/* The BUSY bit is the sign bit of IPU_CTRL. */
static inline void waitIpuReady(void)
{
    while ((int)readEEReg(IPU_CTRL) < 0)
        ;
}

/* Convert a single DMA block and give the application background time. */
static void _doCSC(MpegDecoder *dec, sceIpuRGB32 *rgb, int blocks)
{
    sceMpegCbData cb;
    int qwc = blocks * OUTPUT_QWC;
    int intr;

    waitIpuReady();
    intr = DIntr();
    WRITE_EE_REG(D3_MADR, DMA_ADDR(rgb));
    WRITE_EE_REG(D3_QWC, qwc);
    WRITE_EE_REG(D3_CHCR, DMA_START);
    if (intr)
        EIntr();
    _sendIpuCommand(dec, IPU_CSC | blocks);
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(dec->mp, &cb);
    while ((readEEReg(D3_CHCR) >> DMA_START_BIT) & 1)
        ;
    waitIpuReady();
}

/* Channel 3 interrupt: issue the next full or partial output transfer.
 * The original interrupt exits use the EE sync and ei instructions. */
static int _ch3dmaCSC(int channel, CscOutput *out)
{
    WRITE_EE_REG(D_STAT, 1 << FROM_IPU);
    out->completed++;
    if (readEEReg(D3_QWC) || (readEEReg(D3_CHCR) & DMA_START)) {
        out->error = 1;
        ExitHandler();
        return 0;
    }
    if (out->completed < out->transfers - 1) {
        WRITE_EE_REG(D3_MADR, out->next);
        WRITE_EE_REG(D3_QWC, MAX_BLOCKS * OUTPUT_QWC);
        WRITE_EE_REG(D3_CHCR, DMA_START);
        WRITE_EE_REG(IPU_CMD, IPU_CSC | MAX_BLOCKS);
        out->next = DMA_ADDR(out->next + MAX_BLOCKS * OUTPUT_QWC * QWORD_BYTES);
    } else if (out->completed == out->transfers - 1) {
        out->blocks -= out->completed * MAX_BLOCKS;
        WRITE_EE_REG(D3_MADR, out->next);
        WRITE_EE_REG(D3_QWC, out->blocks * OUTPUT_QWC);
        WRITE_EE_REG(D3_CHCR, DMA_START);
        WRITE_EE_REG(IPU_CMD, IPU_CSC | out->blocks);
    }
    ExitHandler();
    return 0;
}

/* Split a large image across successive channel 3 interrupts.
 * A compiler barrier makes the wait reload the interrupt count. */
static void _doCSC2(MpegDecoder *dec, sceIpuRGB32 *rgb, int blocks)
{
    sceMpegCbData cb;
    CscOutput out;
    int transfers, error;
    int id, intr;

    out.blocks = blocks;
    out.next = DMA_ADDR(rgb + MAX_BLOCKS);
    out.error = 0;
    out.completed = 0;
    out.transfers = blocks / MAX_BLOCKS + 1;
    waitIpuReady();
    id = AddDmacHandler2(FROM_IPU, _ch3dmaCSC, 0, &out);
    WRITE_EE_REG(D_STAT, 1 << FROM_IPU);
    EnableDmac(FROM_IPU);
    intr = DIntr();
    WRITE_EE_REG(D3_MADR, DMA_ADDR(rgb));
    WRITE_EE_REG(D3_QWC, MAX_BLOCKS * OUTPUT_QWC);
    WRITE_EE_REG(D3_CHCR, DMA_START);
    if (intr)
        EIntr();
    WRITE_EE_REG(IPU_CMD, IPU_CSC | MAX_BLOCKS);
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(dec->mp, &cb);
    /* The EE code samples the error flag and goal after the callback.
     * Only the completion count is read again while waiting. */
    error = out.error;
    transfers = out.transfers;
    do {
    } while (out.completed < transfers);
    if (error)
        _Error(dec, "CSC handler error\n");
    waitIpuReady();
    DisableDmac(FROM_IPU);
    RemoveDmacHandler(FROM_IPU, id);
}

/* Channel 4 interrupt: continue feeding the IPU until all input is sent.
 * Both interrupt exits have the original EE sync and ei instructions. */
static int _ch4dma(int channel, CscInput *in)
{
    WRITE_EE_REG(D_STAT, 1 << TO_IPU);
    if (!in->remaining) {
        ExitHandler();
        return 1;
    }
    if (in->remaining > MAX_QWC) {
        WRITE_EE_REG(D4_MADR, in->next);
        WRITE_EE_REG(D4_QWC, MAX_QWC);
        WRITE_EE_REG(D4_CHCR, DMA_TO_IPU);
        in->remaining -= MAX_QWC;
        in->next = DMA_ADDR(in->next + MAX_QWC * QWORD_BYTES);
    } else {
        WRITE_EE_REG(D4_MADR, in->next);
        WRITE_EE_REG(D4_QWC, in->remaining);
        WRITE_EE_REG(D4_CHCR, DMA_TO_IPU);
        in->remaining = 0;
    }
    ExitHandler();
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
    if (readEEReg(IPU_CTRL) & IPU_ECD)
        WRITE_EE_REG(IPU_CTRL, IPU_RESET);
    waitIpuReady();
    _sendIpuCommand(dec, IPU_BCLR);
    waitIpuReady();

    in.next = DMA_ADDR(ref->data);
    in.remaining = blocks * INPUT_QWC;
    if (in.remaining > MAX_QWC) {
        id = AddDmacHandler2(TO_IPU, _ch4dma, 0, &in);
        WRITE_EE_REG(D_STAT, 1 << TO_IPU);
        EnableDmac(TO_IPU);
        intr = DIntr();
        WRITE_EE_REG(D4_MADR, in.next);
        WRITE_EE_REG(D4_QWC, MAX_QWC);
        WRITE_EE_REG(D4_CHCR, DMA_TO_IPU);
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
        WRITE_EE_REG(D4_MADR, DMA_ADDR(ref->data));
        WRITE_EE_REG(D4_QWC, in.remaining);
        WRITE_EE_REG(D4_CHCR, DMA_TO_IPU);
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

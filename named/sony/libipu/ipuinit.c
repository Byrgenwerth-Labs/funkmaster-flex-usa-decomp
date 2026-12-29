/* IPU startup. Original ipuinit.c. */
#include "ipu.h"

static char __ps2_libinfo__[16] = "PsIIlibipu  2800";

/* Default intra matrix in scan order, followed by one flat quadword. */
static u_char iqval[80] __attribute__((aligned(16))) = {
     8,16,16,19,16,19,22,22,22,22,22,22,26,24,26,27,
    27,27,26,26,26,26,27,27,27,29,29,29,34,34,34,29,
    29,29,27,27,29,29,32,32,34,34,37,38,37,35,35,34,
    35,38,38,40,40,40,48,48,46,46,56,56,58,69,69,83,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16
};

static u_short vqval[16] __attribute__((aligned(16))) = {
    0x0000,0x0421,0x0842,0x03e0,0x1084,0x14a5,0x18c6,0x1ce7,
    0x001f,0x2529,0x294a,0x7c00,0x318c,0x35ad,0x7fff,0x39ce
};

/* Suspend DMA around the channel control register update. */
static void setD4_CHCR(u_int control)
{
    int enabled = DIntr();
    WRITE_HW(D_ENABLEW, *D_ENABLER | DMA_SUSPEND);
    WRITE_HW(D4_CHCR, control);
    WRITE_HW(D_ENABLEW, *D_ENABLER & ~DMA_SUSPEND);
    if (enabled)
        EIntr();
}

#define IPU_WAIT() while ((int)READ_HW(IPU_CTRL) < 0) { }

/* Reset the IPU, load both quantization matrices and the vector palette.
   FIFO transfers use EE quadword instructions and hardware register reads. */
void sceIpuInit(void)
{
    u_long128 *iq, *vq;
    setD4_CHCR(DMA_TO_IPU);
    WRITE_HW(IPU_CTRL, IPU_RESET);
    IPU_WAIT();
    WRITE_HW(IPU_CMD, IPU_BCLR);
    IPU_WAIT();
    iq = (u_long128 *)iqval;
    PUSH_Q(IPU_IN, iq[0]);
    PUSH_Q(IPU_IN, iq[1]);
    PUSH_Q(IPU_IN, iq[2]);
    PUSH_Q(IPU_IN, iq[3]);
    PUSH_Q(IPU_IN, iq[4]);
    PUSH_Q(IPU_IN, iq[4]);
    PUSH_Q(IPU_IN, iq[4]);
    PUSH_Q(IPU_IN, iq[4]);
    WRITE_HW(IPU_CMD, IPU_SETIQ_INTRA);
    IPU_WAIT();
    WRITE_HW(IPU_CMD, IPU_SETIQ_NONINTRA);
    IPU_WAIT();
    vq = (u_long128 *)vqval;
    PUSH_Q(IPU_IN, vq[0]);
    PUSH_Q(IPU_IN, vq[1]);
    WRITE_HW(IPU_CMD, IPU_SETVQ);
    IPU_WAIT();
    WRITE_HW(IPU_CMD, IPU_SETTH);
    IPU_WAIT();
    WRITE_HW(IPU_CTRL, IPU_RESET);
    IPU_WAIT();
    WRITE_HW(IPU_CMD, IPU_BCLR);
    IPU_WAIT();
}

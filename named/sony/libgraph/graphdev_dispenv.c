/* Default display registers. Original graphdev.c. File suffix ours to preserve object boundaries. */
#include "graph.h"

enum { ROM_DATE = 20010608, READ_ONLY = 1, TV_DOTS = 2560, EDTV_WIDTH = 720,
       PMODE_CIRCUIT2 = 0x66, SMODE_INTERLACED_FIELD = 1, SMODE_PROGRESSIVE = 2,
       SMODE_INTERLACED_FRAME = 3, ROM_DATE_OFFSET = 9,
       NTSC_Y = 50, PAL_Y = 72, EDTV_Y = 35 };
/* Horizontal origins are added to the low field of the 64-bit DISPLAY word. */
#define NTSC_X 636UL
#define PAL_X  656UL
#define EDTV_X 232UL
#define DISPLAY_ORIGIN_MASK 0xfff
#define GS_SET_DISPLAY(dx,dy,mh,dw,dh) \
    (((u_long)(mh) << 23) | ((u_long)(dw) << 32) | \
     (((u_long)(dx) & DISPLAY_ORIGIN_MASK) | ((u_long)(dh) << 44)) | (((u_long)(dy) & DISPLAY_ORIGIN_MASK) << 12))

/* Check the ROM date suffix for support of per-model display offsets. */
static int checkModelVersion(void)
{
    char version[256], *p;
    int fd = sceOpen("rom0:ROMVER", READ_ONLY);
    int i = 0;
    if (fd < 0)
        return -1;
    p = version;
    while (i < sizeof(version)) {
        sceRead(fd, p, 1);
        if (!*p++)
            break;
        i++;
    }
    sceClose(fd);
    return atoi(version + (i - ROM_DATE_OFFSET)) > ROM_DATE;
}

/* EE system call 128. Obtain the CRT origin adjustments. */
static void _GetGsDxDyOffset(int mode, int *dx1, int *dy1, int *dx2, int *dy2)
{
    __asm__("addiu $3,$0,128\n\tsyscall");
}

/* Set up read circuit 2 for the selected TV mode and frame-buffer format. */
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy)
{
    sceGsGParam *gp = sceGsGetGParam();
    int offx, offy, offx2, offy2, mag;
    if (gp->sceGsOutMode != GS_NTSC && gp->sceGsOutMode != GS_PAL && checkModelVersion()) {
        _GetGsDxDyOffset(gp->sceGsOutMode, &offx, &offy, &offx2, &offy2);
    } else {
        offx = offy = offx2 = offy2 = 0;
    }
    *(u_long *)&disp->pmode = PMODE_CIRCUIT2;
    if (gp->sceGsInterMode) {
        if (gp->sceGsFFMode)
            *(u_long *)&disp->smode2 = SMODE_INTERLACED_FRAME;
        else
            *(u_long *)&disp->smode2 = SMODE_INTERLACED_FIELD;
    } else {
        *(u_long *)&disp->smode2 = SMODE_PROGRESSIVE;
    }
    *(u_long *)&disp->dispfb = ((u_long)(psm & 15) << 15) | ((u_long)(((w + 63) >> 6) & 63) << 9);
    if (gp->sceGsOutMode == GS_NTSC) {
        if (gp->sceGsInterMode == GS_INTERLACE) {
            mag = (TV_DOTS + w - 1) / w;
            *(u_long *)&disp->display = GS_SET_DISPLAY(NTSC_X + offx + dx * mag, dy + offy + NTSC_Y,
                                                       mag - 1, mag * w - 1, gp->sceGsFFMode ? h * 2 - 1 : h - 1);
        } else {
            mag = (TV_DOTS + w - 1) / w;
            *(u_long *)&disp->display = GS_SET_DISPLAY(NTSC_X + offx + dx * mag, dy + offy + NTSC_Y / 2,
                                                       mag - 1, mag * w - 1, h - 1);
        }
    } else if (gp->sceGsOutMode == GS_PAL) {
        if (gp->sceGsInterMode == GS_INTERLACE) {
            mag = (TV_DOTS + w - 1) / w;
            *(u_long *)&disp->display = GS_SET_DISPLAY(PAL_X + offx + dx * mag, dy + offy + PAL_Y,
                                                       mag - 1, mag * w - 1, gp->sceGsFFMode ? h * 2 - 1 : h - 1);
        } else {
            mag = (TV_DOTS + w - 1) / w;
            *(u_long *)&disp->display = GS_SET_DISPLAY(PAL_X + offx + dx * mag, dy + offy + PAL_Y / 2,
                                                       mag - 1, mag * w - 1, h - 1);
        }
    } else if (gp->sceGsOutMode == GS_480P) {
        *(u_long *)&disp->display = GS_SET_DISPLAY(EDTV_X + dx * 2 + offx + (EDTV_WIDTH - w) / 2 * 2,
                                                   dy + offy + EDTV_Y, 1, w * 2 - 1, h - 1);
    } else {
        scePrintf("sceGsDefDispEnv:Not support displaymode for 0x%x!!\n", gp->sceGsOutMode);
    }
    *(u_long *)&disp->bgcolor = 0;
}

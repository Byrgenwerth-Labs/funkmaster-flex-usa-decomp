// FX_MoveRG2BA, video.c -- open: it doesn't match yet
//
// 16 of 210 instructions differ, all of them in the loop over the strips. The same instructions are there, in another
// order: the original works out the last vertex (`or v1,a1,t8`, original line 287) before the right edge of the
// texture (`sll v0,t2,4`, line 276), and so v0 and v1 change places.
//
// What the original shows: iU0 and iU1 are set in lines 275 and 276, but the 8 is only added in lines 284 and 286,
// where the words are written. iX1 is counted up in a register of its own, iU0, iU1 and iX0 are not. So the source is
// probably `(u_long) (iU0 + 8) | ((u_long) (iV0 + 8) << 16)`. With that, though, the compiler counts iU0 and iU1 up
// as well (90 differ), and what keeps it from doing so in the original isn't found.
//
// Tried, about 170 forms: the 8 added in both places, in a local, before the shift; iV0 to iY1 as constants, locals,
// `const` locals and set inside the loop; shifts and multiplications, by numbers and by locals; the edges worked out
// from each other; iX1 only in the word itself; other loops; both steps at the end in the other order; initial values
// for the locals.

#include "common.h"

/*
================
FX_MoveRG2BA

Copies the red and green of one 16-bit texture into the blue and alpha of another, in strips of 8 pixels. That turns the
transparency movie, a grey picture, into the alpha of the movie
================
*/
int FX_MoveRG2BA(int iDstFBP, int iSrcFBP)
{
    int iU0;
    int iU1;
    int iX0;
    int iX;
    int iU;
    int i;
    int iStripWidth;
    // The locals from here on are our names: they leave no record, but the original's instructions only come out with
    // them
    int iTBW = 5;    // our name
    int iTW = 9;    // our name
    int iTH = 9;    // our name
    int iV0;    // our name
    int iV1;    // our name
    int iX1;    // our name
    int iY0;    // our name
    int iY1;    // our name
    int iNumStrips;    // our name
    sceGifTag GifTag;
    sceDmaTag *g_p_GSDmaPacket;
    int nSize;    // our name

    iStripWidth = 8;
    g_p_GSDmaPacket = g_p_GSDmaBuffer;
    g_p_GSDmaPacket += 2;

    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEXFLUSH;
    *((u_long *) g_p_GSDmaPacket)++ = (u_long) (iDstFBP >> 5) | ((u_long) iTBW << 16) | ((u_long) 2 << 24)
            | ((u_long) 0x3FFF << 32);
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_FRAME_2;

    *((u_long *) g_p_GSDmaPacket)++ = 0x130000000L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_ZBUF_2;
    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_XYOFFSET_2;
    *((u_long *) g_p_GSDmaPacket)++ = 0x01FF0000013F0000L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_SCISSOR_2;

    *((u_long *) g_p_GSDmaPacket)++ = 0x8000000000L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEXA;
    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEX1_2;
    *((u_long *) g_p_GSDmaPacket)++ = (u_long) iSrcFBP | ((u_long) iTBW << 14) | ((u_long) 2 << 20)
            | ((u_long) iTW << 26) | ((u_long) iTH << 30) | ((u_long) 1 << 34) | ((u_long) 1 << 35);
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEX0_2;

    *((u_long *) g_p_GSDmaPacket)++ = 1;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_PRMODECONT;
    *((u_long *) g_p_GSDmaPacket)++ = 0;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_TEST_2;
    *((u_long *) g_p_GSDmaPacket)++ = 0x316;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_PRIM;

    *((u_long *) g_p_GSDmaPacket)++ = 0x3F80000040808080L;
    *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_RGBAQ;

    iNumStrips = 320 / iStripWidth;

    iX = iStripWidth;
    iU = 0;
    iV0 = 8;
    iV1 = 8200;
    iY0 = 0;
    iY1 = 8192;

    for (i = 0; i < iNumStrips; i += 2) {
        iU0 = iU << 4;
        iU1 = (iU + iStripWidth) << 4;
        iU0 += 8;
        iU1 += 8;
        iX0 = iX << 4;
        iX1 = (iX + iStripWidth) << 4;

        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iU0 | ((u_long) iV0 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_UV;
        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iX0 | ((u_long) iY0 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_XYZ2;
        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iU1 | ((u_long) iV1 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_UV;
        *((u_long *) g_p_GSDmaPacket)++ = (u_long) iX1 | ((u_long) iY1 << 16);
        *((u_long *) g_p_GSDmaPacket)++ = SCE_GS_XYZ2;
        iU += 2 * iStripWidth;
        iX += 2 * iStripWidth;
    }

    nSize = g_p_GSDmaPacket - g_p_GSDmaBuffer;

    g_p_GSDmaBuffer[0].id = 0x10;
    g_p_GSDmaBuffer[0].next = NULL;
    g_p_GSDmaBuffer[0].qwc = nSize - 1;
    g_p_GSDmaBuffer[0].mark = 0;
    g_p_GSDmaPacket = &g_p_GSDmaBuffer[1];

    memset(&GifTag, 0, sizeof(GifTag));
    GifTag.NLOOP = nSize - 2;
    GifTag.EOP = 1;
    GifTag.PRE = 0;
    GifTag.FLG = 0;
    GifTag.NREG = 1;
    GifTag.REGS0 = 14;
    *(sceGifTag *) g_p_GSDmaPacket = GifTag;

    DBGsceDmaSend2(dmaGIF, g_p_GSDmaBuffer, 311, "video.c");
    sceGsSyncPath(0, 0);

    return 0;
}

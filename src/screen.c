// screen.c -- the frame buffers and the GS registers that hold for a whole frame
//
// The game draws into a buffer of 640 by 512 pixels in 32 bits. SetDrawEnv copies it, with a filter against flicker,
// to the one of 16 bits that is shown.

#include "common.h"

// Hardware registers. The names are those of Sony's manuals
#define T1_COUNT   ((volatile u_int *) 0x10000800)
#define T1_MODE    ((volatile u_int *) 0x10000810)
#define GS_CSR     ((volatile u_long *) 0x12001000)
#define SCE_GS_SCANMSK      0x22
#define SCE_GS_SCISSOR_1    0x40
#define SCE_GS_ALPHA_1      0x42
#define SCE_GS_DTHE         0x45
#define SCE_GS_TEST_1       0x47

static int GrabVRAM(char *pFileName);
static int GrabPreviewWindow(char *pFileName);
static int GrabZBUF(char *pFileName);

static int g_nPrevMode = 0;
static int g_bDoBlt = 0;
int g_bShowFSIcon = 0;
int g_nTrackPos = 0;
void (*g_pFSInfo)() = NULL;
static SPRITE_LIST_TEX *g_pFSIcon = NULL;
int g_nDumpNum = 0;
int g_nDumpNumZ = 0;
int g_bGrabScreen = 0;
int g_bGrabZ = 0;
int g_bGrabPreview = 0;
static char *g_pScrBuf = NULL;

static u_long g_DrawNorm[40] = {
    0x1000000000008013L, 14, 0xA0000, 76, 167772592, 78, 0x700000006C00L, 24, 0x1FF0000027F0000L, 64, 1, 26, 1, 70,
    0, 69, 0x70000, 71, 0xA0000, 77, 167772592, 79, 0x700000006C00L, 25, 0x1FF0000027F0000L, 65, 0x70000, 72,
    0x30000, 71, 6, 0, 0x3F80000000000000L, 1, 0, 5, 0x90009400, 5, 0x70000, 71
};

static u_long g_DrawFlip[34] = {
    0x1000000000008010L, 14, 168427680, 76, 167772592, 78, 0x700000006C00L, 24, 0x1FF0000027F0000L, 64, 1, 26, 1,
    70, 1, 69, 0x30000, 71, 6, 0, 0x3F80000000000000L, 1, 0, 5, 0x90009400, 5, 0x6071716060717160L, 68, 196637, 71,
    0x80000000A8L, 66, 1, 69
};

static u_long g_PushReg[5][2] = {
    { 0x1000000000008004L, 14 },
    { 0xA0A0A000A0A0000L, 80 },
    { 0, 81 },
    { 0x20000000280L, 82 },
    { 2, 83 }
};

int frame_cnt;
sceDmaChan *dmaGIF;
int g_nLastScissor[4];
sceGsDispEnv g_DispNorm;
sceGsDispEnv g_DispFlip;
int field;

static void SetDrawEnv(void);
static void PushScreenForFX(void);

/*
================
InitDrawImage
================
*/
void InitDrawImage(void)
{
    dmaGIF = sceDmaGetChan(2);

    FlushCache(0);

    *T1_MODE = 131;

    while (!sceGsSyncV(0)) {
    }
}

/*
================
ClearVRAM

Clears the GS memory in 16 pieces
================
*/
void ClearVRAM(void)
{
    int i;
    sceGsLoadImage Tex;
    u_long128 *pBlank;
    int nSize = 0x40000;

    pBlank = memalign(64, nSize);
    if (pBlank) {
        memset(pBlank, 0, nSize);

        for (i = 0; i < 16; i++) {
            sceGsSetDefLoadImage(&Tex, i * 1024, 8, 0, 0, 0, 512, 128);
            FlushCache(0);
            sceGsExecLoadImage(&Tex, pBlank);
            sceGsSyncPath(0, 0);
        }

        free(pBlank);
    }
}

/*
================
InitGraphics
================
*/
void InitGraphics(char mode)
{
    sceGsSyncV(0);

    sceGsResetGraph(0, 1, 2, 0);

    sceGsSyncV(0);
    ResetDisplayDelta();
    sceGsSyncV(0);

    sceGsSyncV(0);
    if (mode == 0) {
        ClearVRAM();
    }
    InitDrawImage();
}

/*
================
ScreenSetDoClear

Turns the sprite that clears the picture into nothing, or back into a sprite
================
*/
void ScreenSetDoClear(int bDoClear)
{
    ((sceGsPrim *) &g_DrawNorm[30])->PRIM = bDoClear ? 6 : 0;
    FlushCache(0);
}

/*
================
GetDrawNormalFrame

The frame buffer that g_DrawNorm sets up for one of the two contexts
================
*/
sceGsFrame *GetDrawNormalFrame(int iCtx)
{
    if (iCtx == 0) {
        return (sceGsFrame *) &g_DrawNorm[2];
    } else {
        return (sceGsFrame *) &g_DrawNorm[18];
    }
}

/*
================
ResetDisplayDelta

Moves the picture to the place that is chosen in the options
================
*/
void ResetDisplayDelta(void)
{
    g_DispNorm.display.DX = options.screen_x + 680;
    g_DispNorm.display.DY = options.screen_y + 56;
}

/*
================
SetAlphaBlend

Sets blending and tests to what most of the game needs
================
*/
void SetAlphaBlend(int pixel)
{
    sceGifPacket a_pkt;

    sceGsSyncPath(0, 0);
    sceGifPkInit(&a_pkt, g_pGifPacket);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008005L);
    sceGifPkAddGsData(&a_pkt, 14);

    sceGifPkAddGsData(&a_pkt, 68);
    sceGifPkAddGsData(&a_pkt, 66);

    sceGifPkAddGsData(&a_pkt, 0);
    sceGifPkAddGsData(&a_pkt, 73);

    sceGifPkAddGsData(&a_pkt, 1);
    sceGifPkAddGsData(&a_pkt, 74);

    sceGifPkAddGsData(&a_pkt, 0x7F00008000L);
    sceGifPkAddGsData(&a_pkt, 59);

    sceGifPkAddGsData(&a_pkt, 327709);
    sceGifPkAddGsData(&a_pkt, 71);

    sceGifPkTerminate(&a_pkt);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) a_pkt.pBase & 0xFFFFFFF), sceGifPkSize(&a_pkt), 254, "screen.c");
}

/*
================
FeedBackRect

Draws a part of the screen's memory as a texture
================
*/
void FeedBackRect(int addr, int x0, int y0, int x1, int y1, unsigned char r, unsigned char g, unsigned char b, int u0,
        int v0, int u1, int v1, int Zval, int a0, int a1)
{
    sceGifPacket gif_pkt_spr;

    sceGsSyncPath(0, 0);
    sceGifPkInit(&gif_pkt_spr, g_pGifPacket);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x84E9800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE5353160);

    sceGifPkAddGsData(&gif_pkt_spr, 470);

    sceGifPkAddGsData(&gif_pkt_spr, addr | 0x28000 | ((long) g_nPrevMode << 20) | 0x2000000668000000L);

    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24) | 0x3F80000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 28672) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 28672) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 0xB0110C5);

    sceGifPkTerminate(&gif_pkt_spr);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0xFFFFFFF), sceGifPkSize(&gif_pkt_spr),
            306, "screen.c");
}

/*
================
SetGsRegister
================
*/
void SetGsRegister(u_long gsregister, u_long value)
{
    sceGifPacket a_pkt;

    sceGsSyncPath(0, 0);
    sceGifPkInit(&a_pkt, g_pGifPacket);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008001L);
    sceGifPkAddGsData(&a_pkt, 14);

    sceGifPkAddGsData(&a_pkt, value);
    sceGifPkAddGsData(&a_pkt, gsregister);

    sceGifPkTerminate(&a_pkt);

    DBGsceDmaSendN2(dmaGIF, (void *) ((int) a_pkt.pBase & 0xFFFFFFF), sceGifPkSize(&a_pkt), 332, "screen.c");
}

/*
================
ClearHalfFrameForFX
================
*/
void ClearHalfFrameForFX(void)
{
    g_bDoBlt = 1;
}

/*
================
PushScreenForFX

Copies the picture so that the video effects can use it
================
*/
static void PushScreenForFX(void)
{
    DBGsceDmaSendN2(dmaGIF, g_PushReg, 5, 348, "screen.c");
    sceGsSyncPath(0, 0);
}

/*
================
PushVRAMForFMV

Saves the part of the GS memory that a film overwrites, in four pieces
================
*/
void PushVRAMForFMV(void)
{
    unsigned int i;
    unsigned int nAct;
    sceGsStoreImage Tex;

    g_pScrBuf = NMF_alloc(0x140080, 3, &g_pScrBuf);
    nAct = (int) (g_pScrBuf + 127) & ~0x7FU;

    for (i = 0; i < 4; i++) {
        sceGsSetDefStoreImage(&Tex, 0x1E00, 10, 0, 0, i * 128, 640, 128);
        FlushCache(0);
        sceGsExecStoreImage(&Tex, (u_long128 *) (i * 0x50000 + nAct));
        sceGsSyncPath(0, 0);
        FlushCache(0);
    }
}

/*
================
PopVRAMForFMV
================
*/
void PopVRAMForFMV(void)
{
    unsigned int i;
    unsigned int nAct = (int) (g_pScrBuf + 127) & ~0x7FU;
    sceGsLoadImage Tex;

    for (i = 0; i < 4; i++) {
        sceGsSetDefLoadImage(&Tex, 0x1E00, 10, 0, 0, i * 128, 640, 128);
        FlushCache(0);
        sceGsExecLoadImage(&Tex, (u_long128 *) (i * 0x50000 + nAct));
        sceGsSyncPath(0, 0);
        FlushCache(0);
    }

    NMF_free(g_pScrBuf);
    g_pScrBuf = NULL;
}

/*
================
FullScreenDetails

The icon and the text over the full screen
================
*/
void FullScreenDetails(void)
{
    if (g_bShowFSIcon || g_pFSInfo) {
        if (!g_pFSIcon && g_bShowFSIcon) {
            int nX;
            int nY;

            BF_IconGetSize(ICON_FULLSCREEN_ICON, &nX, &nY);
            g_pFSIcon = BF_IconPrintUnManaged(ICON_FULLSCREEN_ICON, 630 - nX, 470 - nY, -1, 0x20FFFFFF, 0);
        }

        if (g_pFSIcon) {
            render_sprite_list_tex(g_pFSIcon);
        }
        BF_SetCachedPrint();
        if (g_pFSInfo) {
            g_pFSInfo(g_nTrackPos);
            g_pFSInfo = NULL;
        }
        BF_PrintCached();
    }
}

/*
================
SetDrawEnv

Copies the last picture to the buffer that is shown, three times with a small shift
================
*/
static void SetDrawEnv(void)
{
    static int bDone = 0;

    if (bDone == 0) {
        sceGsSetDefDispEnv(&g_DispNorm, 0, 640, 512, 0, 0);

        memcpy(&g_DispFlip, &g_DispNorm, sizeof(g_DispFlip));
        ResetDisplayDelta();

        g_DispNorm.dispfb.FBP = 160;
        g_DispNorm.dispfb.PSM = 10;
        g_DispFlip.dispfb.FBP = 160;
        g_DispFlip.dispfb.PSM = 10;

        bDone = 1;
    }

    GetDrawNormalFrame(0)->PSM = g_bPrevGlobalFX ? 10 : 0;
    GetDrawNormalFrame(1)->PSM = g_bPrevGlobalFX ? 10 : 0;

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceGsPutDispEnv(&g_DispFlip);
    DBGsceDmaSendN2(dmaGIF, g_DrawFlip, 17, 452, "screen.c");
    sceGsSyncPath(0, 0);

    FeedBackRect(0, 0, 0, 10224, 7152, 64, 64, 64, 0, 0, 10224, 7152, 0, 128, 128);

    SetGsRegister(SCE_GS_ALPHA_1, 0x2000000068L);

    FeedBackRect(0, 0, 16, 10224, 7168, 128, 128, 128, 0, 0, 10224, 7152, 0, 128, 128);

    FeedBackRect(0, 0, -16, 10224, 7136, 128, 128, 128, 0, 0, 10224, 7152, 0, 128, 128);

    SetGsRegister(SCE_GS_DTHE, 1);

    if ((int) GetDrawNormalFrame(0)->PSM == 10 && GetDrawNormalFrame(0)->PSM != g_nPrevMode) {
        ClearHalfFrameForFX();
    }
    g_nPrevMode = GetDrawNormalFrame(0)->PSM;
}

/*
================
FrameBegin
================
*/
void FrameBegin(void)
{
    *T1_COUNT = 0;

    field = !(*GS_CSR & 0x2000);

    sceGsSyncPath(0, 0);
    FlushCache(0);

    sceGsSyncPath(0, 0);
    SetGsRegister(34, 0);
    SetDrawEnv();

    sceGsPutDispEnv(&g_DispNorm);
    DBGsceDmaSendN2(dmaGIF, g_DrawNorm, 20, 541, "screen.c");
    sceGsSyncPath(0, 0);
    SetAlphaBlend(0);

    frame_cnt++;
}

/*
================
FrameEnd

Prepares the picture for the global video effects, and writes screenshots when a debugger asks for them
================
*/
void FrameEnd(void)
{
    char Buffer[128];    // unused in the original as well: the debug info lists it and the stack frame has room for it

    sceGsSyncPath(0, 0);
    g_bPrevGlobalFX = g_bDoGlobalFX;

    if (g_bDoGlobalFX) {
        if ((int) GetDrawNormalFrame(0)->PSM == 10) {
            if (g_bDoBlt) {
                PushScreenForFX();
                g_bDoBlt = 0;
            }

            FX_load_video_preview(1);
        }

        if ((int) GetDrawNormalFrame(0)->PSM == 10) {
            PushScreenForFX();
        }
        g_bDoGlobalFX = 0;
    }

    FullScreenDetails();

    if (g_bGrabScreen) {
        sprintf(Buffer, "vram%03d.raw", g_nDumpNum++);

        if (GrabVRAM(Buffer) >= 0) {
            g_bGrabScreen = 0;
        }
    }
    if (g_bGrabPreview) {
        GrabPreviewWindow("preview.raw");
        g_bGrabPreview = 0;
    }

    if (g_bGrabZ) {
        sprintf(Buffer, "zbuf%03d.raw", g_nDumpNumZ++);

        if (GrabZBUF(Buffer) >= 0) {
            g_bGrabZ = 0;
        }
    }
}

/*
================
SetScissor
================
*/
void SetScissor(int x1, int y1, int x2, int y2)
{
    x1 = MAX(0, x1);
    y1 = MAX(0, y1);
    x2 = MIN(639, x2);
    y2 = MIN(511, y2);

    g_nLastScissor[0] = x1;
    g_nLastScissor[1] = x2;
    g_nLastScissor[2] = y1;
    g_nLastScissor[3] = y2;

    SetGsRegister(SCE_GS_SCISSOR_1, x1 | ((long) x2 << 16) | ((long) y1 << 32) | ((long) y2 << 48));
}

/*
================
GrabVRAM
================
*/
static int GrabVRAM(char *pFileName)
{
    return 1;
}

/*
================
GrabPreviewWindow

Does nothing here. In Music 3000 it writes the preview window to a file
================
*/
static int GrabPreviewWindow(char *pFileName)
{
    return 1;
}

/*
================
GrabZBUF
================
*/
static int GrabZBUF(char *pFileName)
{
    return 1;
}

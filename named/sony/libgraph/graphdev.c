/* graphdev.c (.mdebug 113). */
#include "graph.h"

/* Use assembly stores to program the display registers selected by the GS version. */
void sceGsPutDispEnv(sceGsDispEnv *disp)
{
    if (sceGsGetGParam()->sceGsVersion == GS_VERSION_1) {
        WRITE64(GS_PMODE, *(u_long *)&disp->pmode);
        WRITE64(GS_DISPFB1, *(u_long *)&disp->dispfb);
        WRITE64(GS_DISPLAY1, *(u_long *)&disp->display);
        WRITE64(GS_EARLY_BGCOLOR, *(u_long *)&disp->bgcolor);
    } else {
        WRITE64(GS_PMODE, *(u_long *)&disp->pmode);
        WRITE64(GS_SMODE2, *(u_long *)&disp->smode2);
        WRITE64(GS_DISPFB2, *(u_long *)&disp->dispfb);
        WRITE64(GS_DISPLAY2, *(u_long *)&disp->display);
        WRITE64(GS_BGCOLOR, *(u_long *)&disp->bgcolor);
    }
}

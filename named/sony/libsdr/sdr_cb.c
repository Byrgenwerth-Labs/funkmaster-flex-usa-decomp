/* sdr_cb.c - EE callback server for the sound driver. */
#include "kernel.h"
#include "libsdr.h"

#define SDR_CALLBACK_ID 0x80000704
enum { SDR_CALL = 1, SDR_TRANS_HANDLER = 0x8160, SDR_SPU2_HANDLER = 0x8170,
       SDR_CB_INIT = 0xe620, SDR_CB_QUIT = 0xe630 };
enum { TRANS0 = 0x100, TRANS1 = 0x200, SPU2 = 0x400 };

static int _sce_sdr_cb_thid = -1;
static unsigned char stack[4096] __attribute__((aligned(64)));
static unsigned char gEECBData[64] __attribute__((aligned(64)));
static sceSifQueueData _sce_sdr_qd;
static sceSifServeData _sce_sdr_sd;

static void _sdrCBThread(void *arg);
static void *_sdrCB(int function, SdCallbackData *data, int size);

/* Clear the callbacks and start the sound RPC server thread. */
int sceSdRemoteCallbackInit(int priority)
{
    struct ThreadParam thread;

    if (_sce_sdr_cb_thid >= 0)
        return -1;
    _sce_sdr_transIntr0Hdr = 0;
    _sce_sdr_transIntr1Hdr = 0;
    _sce_sdr_spu2IntrHdr = 0;
    _sce_sdr_transIntr0Arg = 0;
    _sce_sdr_transIntr1Arg = 0;
    _sce_sdr_spu2IntrArg = 0;
    _sce_sdr_transIntr0Gp = 0;
    _sce_sdr_transIntr1Gp = 0;
    _sce_sdr_spu2IntrGp = 0;
    sceSdRemote(SDR_CALL, SDR_CB_INIT);
    thread.entry = _sdrCBThread;
    thread.stack = stack;
    thread.stackSize = sizeof(stack);
    thread.initPriority = priority;
    thread.gpReg = _gp;
    _sce_sdr_cb_thid = CreateThread(&thread);
    if (_sce_sdr_cb_thid < 0)
        return -1;

    /* Guess: the ID kept across StartThread at sp+0x20 occupies the
     * option field of the ThreadParam passed to CreateThread. */
    thread.option = _sce_sdr_cb_thid;
    if (StartThread(thread.option, 0) < 0) {
        scePrintf("Can't start thread for streaming.\n");
        return -1;
    }
    return thread.option;
}

/* Disable callbacks, remove the RPC server and destroy its thread. */
int sceSdRemoteCallbackQuit(void)
{
    int result = 0;

    if (_sce_sdr_cb_thid < 0)
        return -1;
    sceSdRemote(SDR_CALL, SDR_SPU2_HANDLER, 0, 0);
    sceSdRemote(SDR_CALL, SDR_TRANS_HANDLER, 0, 0, 0);
    sceSdRemote(SDR_CALL, SDR_TRANS_HANDLER, 1, 0, 0);
    sceSdRemote(SDR_CALL, SDR_CB_QUIT);
    _sce_sdr_transIntr0Hdr = 0;
    _sce_sdr_transIntr1Hdr = 0;
    _sce_sdr_spu2IntrHdr = 0;
    _sce_sdr_transIntr0Arg = 0;
    _sce_sdr_transIntr1Arg = 0;
    _sce_sdr_spu2IntrArg = 0;
    _sce_sdr_transIntr0Gp = 0;
    _sce_sdr_transIntr1Gp = 0;
    _sce_sdr_spu2IntrGp = 0;
    if (!sceSifRemoveRpc(&_sce_sdr_sd, &_sce_sdr_qd))
        result = -1;
    if (!sceSifRemoveRpcQueue(&_sce_sdr_qd))
        result = -1;
    if (TerminateThread(_sce_sdr_cb_thid) < 0)
        result = -1;
    if (DeleteThread(_sce_sdr_cb_thid) < 0)
        result = -1;
    _sce_sdr_cb_thid = -1;
    return result;
}

/* Register a queue for this thread and service incoming sound events. */
static void _sdrCBThread(void *arg)
{
    sceSifInitRpc(0);
    sceSifSetRpcQueue(&_sce_sdr_qd, GetThreadId());
    sceSifRegisterRpc(&_sce_sdr_sd, SDR_CALLBACK_ID, _sdrCB, gEECBData, 0, 0, &_sce_sdr_qd);
    sceSifRpcLoop(&_sce_sdr_qd);
}

/* Dispatch each signalled interrupt under the handler's EE gp register. */
static void *_sdrCB(int function, SdCallbackData *data, int size)
{
    void *oldgp;

    if ((data->events & TRANS0) && _sce_sdr_transIntr0Hdr) {
        oldgp = swap_gp(_sce_sdr_transIntr0Gp);
        _sce_sdr_transIntr0Hdr(0, _sce_sdr_transIntr0Arg);
        set_gp(oldgp);
    }
    if ((data->events & TRANS1) && _sce_sdr_transIntr1Hdr) {
        oldgp = swap_gp(_sce_sdr_transIntr1Gp);
        _sce_sdr_transIntr1Hdr(1, _sce_sdr_transIntr1Arg);
        set_gp(oldgp);
    }
    if ((data->events & SPU2) && _sce_sdr_spu2IntrHdr) {
        oldgp = swap_gp(_sce_sdr_spu2IntrGp);
        _sce_sdr_spu2IntrHdr(data->core, _sce_sdr_spu2IntrArg);
        set_gp(oldgp);
    }
    return 0;
}

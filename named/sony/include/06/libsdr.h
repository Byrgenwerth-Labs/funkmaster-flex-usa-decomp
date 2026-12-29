#ifndef LIBSDR_H
#define LIBSDR_H

/* EE kernel and SIF RPC layouts from the project headers. */
struct ThreadParam {
    int status;
    void (*entry)();
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority, currentPriority;
    unsigned int attr, option;
    int waitType, waitId, wakeupCount;
};
extern char _gp[];
int CreateThread(struct ThreadParam *param);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int DeleteThread(int id);
int GetThreadId(void);
int scePrintf(const char *format, ...);

typedef struct _sif_client_data sceSifClientData;
typedef void *(*sceSifRpcFunc)();
typedef struct _sif_serve_data {
    unsigned int command;
    sceSifRpcFunc func;
    void *buff;
    int size;
    sceSifRpcFunc cfunc;
    void *cbuff;
    int csize;
    sceSifClientData *client;
    void *paddr;
    unsigned int fno;
    void *receive;
    int rsize, rmode;
    unsigned int rid;
    struct _sif_serve_data *link, *next;
    struct _sif_queue_data *base;
} sceSifServeData;
typedef struct _sif_queue_data {
    int key, active;
    sceSifServeData *link, *start, *end;
    struct _sif_queue_data *next;
} sceSifQueueData;

void sceSifInitRpc(unsigned int mode);
sceSifQueueData *sceSifSetRpcQueue(sceSifQueueData *queue, int key);
void sceSifRegisterRpc(sceSifServeData *serve, unsigned int id, sceSifRpcFunc function,
                       void *buf, sceSifRpcFunc cancel, void *cancel_buf, sceSifQueueData *queue);
void sceSifRpcLoop(sceSifQueueData *queue);
sceSifServeData *sceSifRemoveRpc(sceSifServeData *serve, sceSifQueueData *queue);
sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *queue);
int sceSdRemote(int mode, unsigned int command, ...);

/* Our names for the callbacks and the used prefix of the RPC payload. */
typedef int (*SdIntrHandler)(int channel, void *arg);
typedef struct {
    unsigned int events;
    int core;
} SdCallbackData;
extern SdIntrHandler _sce_sdr_transIntr0Hdr;
extern SdIntrHandler _sce_sdr_transIntr1Hdr;
extern SdIntrHandler _sce_sdr_spu2IntrHdr;
extern void *_sce_sdr_transIntr0Arg;
extern void *_sce_sdr_transIntr1Arg;
extern void *_sce_sdr_spu2IntrArg;
extern void *_sce_sdr_transIntr0Gp;
extern void *_sce_sdr_transIntr1Gp;
extern void *_sce_sdr_spu2IntrGp;
#endif

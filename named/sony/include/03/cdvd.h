/* File name ours. N-command interface. */
#ifndef CDVD_H
#define CDVD_H
#include "sif.h"
enum { CD_NOT_READY = 6, CD_CHECK_SEEK = 9, CD_CB_SEEK = 4,
       CD_RPC_SEEK = 5, CD_NOWAIT = 1 };
extern u_int _sceCd_ncmdsdata[1024];
extern int sceCdCbfunc_num, _sceCd_c_cb_sem, _sceCd_ncmd_semid;
extern sceSifClientData _sceCd_cd_ncmd;
int sceCdNcmdDiskReady(void);
int _sceCd_ncmd_prechk(int);
void _sceCd_cd_callback(void *);
int SignalSema(int);
#endif

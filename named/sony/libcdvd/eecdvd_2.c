/* Original eecdvd.c. */
#include "cdvd.h"

/* Start an asynchronous seek and release the command lock on RPC failure. */
int sceCdSeek(u_int lbn)
{
    u_int *send = _sceCd_ncmdsdata;
    if (sceCdNcmdDiskReady() == CD_NOT_READY || !_sceCd_ncmd_prechk(CD_CHECK_SEEK))
        return 0;
    *send = lbn;
    sceSifWriteBackDCache(send, sizeof(lbn));
    sceCdCbfunc_num = CD_CB_SEEK;
    _sceCd_c_cb_sem = 1;
    if (sceSifCallRpc(&_sceCd_cd_ncmd, CD_RPC_SEEK, CD_NOWAIT,
                      send, sizeof(lbn), 0, 0,
                      _sceCd_cd_callback, &sceCdCbfunc_num) < 0) {
        sceCdCbfunc_num = 0;
        _sceCd_c_cb_sem = 0;
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    return 1;
}

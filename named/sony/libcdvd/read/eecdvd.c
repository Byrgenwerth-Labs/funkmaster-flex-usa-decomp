/* ../eecdvd.c (.mdebug 120). */
#include "cdvd.h"

/* Submit an asynchronous sector read and arrange for partial cache-line repair. */
int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode)
{
    CdReadRequest *request = (CdReadRequest *)_sceCd_ncmdsdata;
    u_int bytes;

    if (!(_sceCd_ee_read_mode & CD_NO_READY_CHECK) && sceCdNcmdDiskReady() == CD_NOT_READY) {
        return 0;
    }
    if (!_sceCd_ncmd_prechk(CD_READ)) {
        return 0;
    }
    request->lbn = lbn;
    request->sectors = sectors;
    request->buffer = buf;
    request->mode.trycount = mode->trycount;
    request->mode.spindlctrl = mode->spindlctrl;
    request->mode.datapattern = mode->datapattern;
    request->edges = &_sceCd_rd_intr_data;
    request->position = _sceCd_Read_cur_pos;

    switch (mode->datapattern) {
    case SCECdSecS2328:
        bytes = sectors * CD_SECTOR_2328;
        break;
    case SCECdSecS2340:
        bytes = sectors * CD_SECTOR_2340;
        break;
    case SCECdSecS2048:
    default:
        bytes = sectors * CD_SECTOR_SIZE;
        break;
    }
    _sceCd_Read_cur_pos[0] = 0;
    if (!(_sceCd_ee_read_mode & CD_NO_BUFFER_FLUSH)) {
        sceSifWriteBackDCache(buf, bytes);
    }
    sceSifWriteBackDCache(&_sceCd_rd_intr_data, sizeof(_sceCd_rd_intr_data));
    sceSifWriteBackDCache(request, sizeof(*request));
    sceSifWriteBackDCache(_sceCd_Read_cur_pos, sizeof(u_int));
    if (SCE_CD_debug > 0) {
        scePrintf("call cdread cmd\n");
    }
    sceCdCbfunc_num = CD_CB_READ;
    _sceCd_c_cb_sem = 1;
    if (sceSifCallRpc(&_sceCd_cd_ncmd, CD_READ_RPC, SIF_RPC_M_NOWAIT, request,
                      sizeof(*request), NULL, 0, _sceCd_cd_read_intr, &_sceCd_rd_intr_data) < 0) {
        sceCdCbfunc_num = 0;
        _sceCd_c_cb_sem = 0;
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("cdread end\n");
    }
    return 1;
}

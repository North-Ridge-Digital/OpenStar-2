// fileplayerimpl.cpp -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\fileplayerimpl.cpp.
// Addresses: libtsii-jr.dll. Evidence: decomp_native/libtsii-jr/by_module/FilePlayerImpl.c.

#include "stdafx.h"
#include "fileplayerimpl.h"
#include "boardimpl.h"

namespace tsii {

// 0x1001CA20
FilePlayerImpl::FilePlayerImpl(Mode mode, BoardImpl* b)
{
    (void)mode;
    board = b;
}

// 0x1001CB00
FilePlayerImpl::~FilePlayerImpl()
{
}

// 0x1001CB60. Asks the pipeline to load (not yet play) a file; one-way.
// strncpy leaves filePath unterminated for paths of 256 characters or more (as the original).
void FilePlayerImpl::loadFile(const char* path, FilePlayerFmt fmt, FilePlayerEnc enc,
                              int bcstPgm, FilePlayerFlags flags, unsigned int id)
{
    TwcShmRpcRq rq;
    board->RpcWaitConnect();
    rq.base.fc = TwcShmRpcFc_PlayFile;
    rq.base.rqType = TwcShmRpcMsgType_Rqst;
    rq.playFile.flags = (TwcShmRpcFilePlayerFlags)(flags | TwcShmRpcFilePlayerFlags_Load);
    rq.playFile.id = id;
    strncpy(rq.playFile.filePath, path, sizeof(rq.playFile.filePath));
    rq.playFile.fmt = (TwcShmRpcFilePlayerFmt)fmt;
    rq.playFile.enc = (TwcShmRpcFilePlayerEnc)enc;
    rq.playFile.bcstPgm = bcstPgm;
    board->RpcSendRq(&rq, sizeof(TwcShmRpcPlayFileRqInfo), true);
}

} // namespace tsii

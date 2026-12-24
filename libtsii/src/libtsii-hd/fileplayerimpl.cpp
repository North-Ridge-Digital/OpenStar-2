// fileplayerimpl.cpp -- original: i2hd\libtsii\libtsii-hd\fileplayerimpl.cpp.

#include "stdafx.h"
#include "fileplayerimpl.h"
#include "boardimpl.h"

namespace tsii {

// 0x1001A780. The board pointer is not kept.
FilePlayerImpl::FilePlayerImpl(Mode mode, BoardImpl* board_)
{
    (void)mode;
    (void)board_;
}

// 0x1001A850
FilePlayerImpl::~FilePlayerImpl()
{
}

// 0x1001A8B0: does nothing on the HD card.
void FilePlayerImpl::loadFile(const char* path, FilePlayerFmt fmt, FilePlayerEnc enc,
                              int bcstPgm, FilePlayerFlags flags, unsigned int id)
{
    (void)path; (void)fmt; (void)enc; (void)bcstPgm; (void)flags; (void)id;
}

} // namespace tsii

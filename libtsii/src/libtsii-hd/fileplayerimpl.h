// fileplayerimpl.h -- original: i2hd\libtsii\libtsii-hd\fileplayerimpl.h. PDB UDT (4 bytes: no data).
#pragma once

#include "fileplayer.h"

namespace tsii {

class BoardImpl;

// The HD card has no file player (BoardInfoImpl::useFilePlayer() is false); loadFile is a no-op.
class FilePlayerImpl : public FilePlayer
{
    friend class Board;
public:
    virtual ~FilePlayerImpl();
    virtual void loadFile(const char* path, FilePlayerFmt fmt, FilePlayerEnc enc,
                          int bcstPgm, FilePlayerFlags flags, unsigned int id);

private:
    FilePlayerImpl(Mode mode, BoardImpl* board_);
};

} // namespace tsii

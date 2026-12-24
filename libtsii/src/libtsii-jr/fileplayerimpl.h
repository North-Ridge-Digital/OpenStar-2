// fileplayerimpl.h -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\fileplayerimpl.h. PDB UDT (8 bytes).
#pragma once

#include "fileplayer.h"

namespace tsii {

class BoardImpl;

class FilePlayerImpl : public FilePlayer
{
    friend class Board;
public:
    virtual ~FilePlayerImpl();
    virtual void loadFile(const char* path, FilePlayerFmt fmt, FilePlayerEnc enc,
                          int bcstPgm, FilePlayerFlags flags, unsigned int id);

private:
    FilePlayerImpl(Mode mode, BoardImpl* b);

    BoardImpl* board;   // +4
};

} // namespace tsii

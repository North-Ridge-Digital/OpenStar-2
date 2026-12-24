// fileplayer.h -- original: workspace\i2\libtsii\libtsiinet\fileplayer.h
#pragma once

#include "board.h"

namespace TWC { namespace Tsii {

// Literal order: see permissions.h.
public enum class FilePlayerFmt
{
    FilePlayerFmt_Hd      = 3,
    FilePlayerFmt_Sd720   = 2,
    FilePlayerFmt_Sd704   = 1,
    FilePlayerFmt_Default = 0
};

public enum class FilePlayerEnc
{
    FilePlayerEnc_H264    = 2,
    FilePlayerEnc_Mpeg2   = 1,
    FilePlayerEnc_Default = 0
};

public enum class FilePlayerFlags
{
    FilePlayerFlag_      = 2,
    FilePlayerFlag_UseId = 1
};

public ref class FilePlayer
{
public:
    FilePlayer(Board^ b);
    ~FilePlayer();

    void loadFile(System::String^ filePath, FilePlayerFmt fmt, FilePlayerEnc enc, int bcstPgm);
    void loadFile(System::String^ filePath, FilePlayerFmt fmt, FilePlayerEnc enc, int bcstPgm,
                  FilePlayerFlags flags, unsigned int id);
    void loadFileById(System::String^ filePath, FilePlayerFmt fmt, FilePlayerEnc enc, int bcstPgm, unsigned int id);

private:
    tsii::FilePlayer* fp;
};

}} // namespace TWC::Tsii

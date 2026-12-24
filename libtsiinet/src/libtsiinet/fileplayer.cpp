// fileplayer.cpp -- original: workspace\i2\libtsii\libtsiinet\FilePlayer.cpp
// Bodies from the original IL of TWC.Tsii.FilePlayer.
#include "stdafx.h"
#include "fileplayer.h"

using namespace System;
using namespace System::Runtime::InteropServices;

namespace TWC { namespace Tsii {

FilePlayer::FilePlayer(Board^ b)
{
    fp = b->GetFilePlayer();
}

FilePlayer::~FilePlayer()
{
}

void FilePlayer::loadFile(String^ filePath, FilePlayerFmt fmt, FilePlayerEnc enc, int bcstPgm)
{
    loadFile(filePath, fmt, enc, bcstPgm, (FilePlayerFlags)0, 0);
}

void FilePlayer::loadFile(String^ filePath, FilePlayerFmt fmt, FilePlayerEnc enc, int bcstPgm,
                          FilePlayerFlags flags, unsigned int id)
{
    IntPtr ansi = Marshal::StringToHGlobalAnsi(filePath);
    const char* path = (const char*)ansi.ToPointer();
    fp->loadFile(path, (tsii::FilePlayerFmt)fmt, (tsii::FilePlayerEnc)enc, bcstPgm,
                 (tsii::FilePlayerFlags)flags, id);                         // vft +4
    Marshal::FreeHGlobal(ansi);
}

void FilePlayer::loadFileById(String^ filePath, FilePlayerFmt fmt, FilePlayerEnc enc, int bcstPgm, unsigned int id)
{
    loadFile(filePath, fmt, enc, bcstPgm, FilePlayerFlags::FilePlayerFlag_UseId, id);
}

}} // namespace TWC::Tsii

// board.h -- original: workspace\i2\libtsii\libtsiinet\board.h
#pragma once

#include "permissions.h"
#include "videotimecode.h"
#include "performancestats.h"

namespace TWC { namespace Tsii {

// Managed mirror of tsii::TimeSource. INFERRED: declared here (the PDB has no separate header).
// Literal order: see permissions.h.
public enum class TimeSource
{
    RenderTime = 1,
    VideoTime  = 0
};

// Wraps the tsii::Board singleton. The destructor is empty: the native board is never released
// (the original behaves the same; Dispose only suppresses finalization).
public ref class Board
{
public:
    static void setPlatform(System::String^ plat);

    Board(Permissions p);
    ~Board();

    bool UploadFirmware(System::String^ buff, unsigned int offset, unsigned int length);
    bool DownloadFirmware(System::String^ buff, unsigned int offset, unsigned int length);
    System::String^ GetFirmwareVersion();
    void SignalAtTimeCode(VideoTimeCode tc, System::IntPtr handle, TimeSource tSrc);
    void SignalInFrames(unsigned int frames, System::IntPtr wh, TimeSource tSrc);
    void CancelTimeCode(VideoTimeCode tc, System::IntPtr handle, TimeSource tSrc);
    void QueryTimeCode(VideoTimeCode% vizTimeCode, VideoTimeCode% currentTimeCode);
    void QueryPerformance(PerformanceStats% ps);
    void PersistentConfigAdd(System::String^ key, System::String^ value);
    void PersistentConfigRemove(System::String^ key, System::String^ value);
    void PersistentConfigUpdate(System::String^ key, System::String^ value);
    void PersistentConfigInit(System::String^ key, System::String^ value);
    void PersistentConfigComplete();
    void ListenForHealthEvents(System::IntPtr handle);
    void UpdateTime(unsigned int currTime, bool isDst);
    System::String^ GetHealth();

internal:
    tsii::Blender*        GetBlender(Permissions p);
    tsii::Switcher*       GetSwitcher(Permissions p);
    tsii::OfflineDecoder* GetOfflineDecoder(Permissions p);
    tsii::BoardInfo*      GetBoardInfo();
    tsii::FilePlayer*     GetFilePlayer();

private:
    tsii::Board* _board;
};

// INFERRED: declared in board.h/board.cpp (libtsiinet.pdb lists no boardinfo source file).
public ref class BoardInfo
{
public:
    BoardInfo(Board^ b);
    ~BoardInfo();

    void getFrameDimensions(int% width, int% height);
    int getNumAudioChannels();
    bool isHD();
    bool isSD();
    bool useFilePlayer();

internal:
    tsii::BoardInfo* bi;
};

}} // namespace TWC::Tsii

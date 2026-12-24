// board.cpp -- original: workspace\i2\libtsii\libtsiinet\board.cpp
// Bodies from the original IL of TWC.Tsii.Board (decomp_raw/libtsiinet/TWC.Tsii/Board.cs):
// every call goes through the tsii::Board vtable slot noted on the line.
#include "stdafx.h"
#include "board.h"
#include "util.h"

using namespace System;
using namespace System::Runtime::InteropServices;

namespace TWC { namespace Tsii {

// The ANSI copy is never freed (no FreeHGlobal in the original).
void Board::setPlatform(String^ plat)
{
    const char* p = (const char*)Marshal::StringToHGlobalAnsi(plat).ToPointer();
    tsii::Board::setPlatform(p);
}

Board::Board(Permissions p)
{
    printf("Board()\n");
    _board = tsii::Board::open(Util::toNative(p));
}

Board::~Board()
{
}

// The firmware image arrives as a String; its UTF-16 buffer is pinned and handed over as bytes.
bool Board::UploadFirmware(String^ buff, unsigned int offset, unsigned int length)
{
    pin_ptr<const wchar_t> p = PtrToStringChars(buff);
    return _board->uploadFirmware((unsigned char*)p, offset, length);       // vft +4
}

bool Board::DownloadFirmware(String^ buff, unsigned int offset, unsigned int length)
{
    pin_ptr<const wchar_t> p = PtrToStringChars(buff);
    return _board->downloadFirmware((unsigned char*)p, offset, length);     // vft +8
}

String^ Board::GetFirmwareVersion()
{
    String^ result = nullptr;
    std::string version = _board->getFirmwareVersion();                     // vft +36
    result = gcnew String(version.c_str());
    return result;
}

// Only these two calls are guarded; a tsii::Exception thrown by value (libtsii-hd and the
// dispatcher) becomes a System::Exception. libtsii-jr throws tsii::Exception*, which this
// handler does not match.
void Board::SignalAtTimeCode(VideoTimeCode tc, IntPtr handle, TimeSource tSrc)
{
    tsii::VideoTimeCode vtc;
    vtc.hour = tc.hour;
    vtc.minute = tc.minute;
    vtc.second = tc.second;
    vtc.frame = tc.frame;
    void* h = handle.ToPointer();
    try
    {
        _board->signalAtTimeCode(vtc, h, (tsii::TimeSource)tSrc);           // vft +12
    }
    catch (tsii::Exception& e)
    {
        throw gcnew System::Exception(gcnew String(e.what()));
    }
}

void Board::SignalInFrames(unsigned int frames, IntPtr wh, TimeSource tSrc)
{
    _board->signalInFrames(frames, wh.ToPointer(), (tsii::TimeSource)tSrc);  // vft +16
}

void Board::CancelTimeCode(VideoTimeCode tc, IntPtr handle, TimeSource tSrc)
{
    tsii::VideoTimeCode vtc;
    vtc.hour = tc.hour;
    vtc.minute = tc.minute;
    vtc.second = tc.second;
    vtc.frame = tc.frame;
    void* h = handle.ToPointer();
    try
    {
        _board->cancelTimeCode(vtc, h, (tsii::TimeSource)tSrc);             // vft +20
    }
    catch (tsii::Exception& e)
    {
        throw gcnew System::Exception(gcnew String(e.what()));
    }
}

void Board::QueryTimeCode(VideoTimeCode% vizTimeCode, VideoTimeCode% currentTimeCode)
{
    tsii::VideoTimeCode viz, cur;
    _board->queryTimeCode(viz, cur);                                        // vft +24
    vizTimeCode.hour = viz.hour;
    vizTimeCode.minute = viz.minute;
    vizTimeCode.second = viz.second;
    vizTimeCode.frame = viz.frame;
    currentTimeCode.hour = cur.hour;
    currentTimeCode.minute = cur.minute;
    currentTimeCode.second = cur.second;
    currentTimeCode.frame = cur.frame;
}

void Board::QueryPerformance(PerformanceStats% ps)
{
    tsii::PerformanceStats stats;
    _board->queryPerformance(stats);                                        // vft +28
    ps.roundTripRenderTime = stats.roundTripRenderTime;
    ps.idleTime = stats.idleTime;
    ps.timerTickResolution = stats.timerTickResolution;
    ps.renderedFrameCount = stats.renderedFrameCount;
    ps.freeFrameCount = stats.freeFrameCount;
    ps.renderTime.hour = stats.renderTime.hour;
    ps.renderTime.minute = stats.renderTime.minute;
    ps.renderTime.second = stats.renderTime.second;
    ps.renderTime.frame = stats.renderTime.frame;
    ps.videoTime.hour = stats.videoTime.hour;
    ps.videoTime.minute = stats.videoTime.minute;
    ps.videoTime.second = stats.videoTime.second;
    ps.videoTime.frame = stats.videoTime.frame;
}

// The bool results of the persistentConfig* calls are discarded.
void Board::PersistentConfigAdd(String^ key, String^ value)
{
    std::string k = msclr::interop::marshal_as<std::string>(key);
    std::string v = msclr::interop::marshal_as<std::string>(value);
    _board->persistentConfigAdd(k, v);                                      // vft +40
}

void Board::PersistentConfigRemove(String^ key, String^ value)
{
    std::string k = msclr::interop::marshal_as<std::string>(key);
    std::string v = msclr::interop::marshal_as<std::string>(value);
    _board->persistentConfigRemove(k, v);                                   // vft +44
}

void Board::PersistentConfigUpdate(String^ key, String^ value)
{
    std::string k = msclr::interop::marshal_as<std::string>(key);
    std::string v = msclr::interop::marshal_as<std::string>(value);
    _board->persistentConfigUpdate(k, v);                                   // vft +48
}

void Board::PersistentConfigInit(String^ key, String^ value)
{
    std::string k = msclr::interop::marshal_as<std::string>(key);
    std::string v = msclr::interop::marshal_as<std::string>(value);
    _board->persistentConfigInit(k, v);                                     // vft +52
}

void Board::PersistentConfigComplete()
{
    _board->persistentConfigComplete();                                     // vft +56
}

void Board::ListenForHealthEvents(IntPtr handle)
{
    _board->listenForHealthEvents(handle.ToPointer());                      // vft +64
}

void Board::UpdateTime(unsigned int currTime, bool isDst)
{
    _board->updateTime(currTime, isDst);                                    // vft +68
}

String^ Board::GetHealth()
{
    String^ result = nullptr;
    std::string health = _board->getHealth();                               // vft +60
    result = gcnew String(health.c_str());
    return result;
}

tsii::Blender* Board::GetBlender(Permissions p)
{
    return tsii::Board::getBlender(Util::toNative(p));
}

tsii::Switcher* Board::GetSwitcher(Permissions p)
{
    return tsii::Board::getSwitcher(Util::toNative(p));
}

tsii::OfflineDecoder* Board::GetOfflineDecoder(Permissions p)
{
    return tsii::Board::getOfflineDecoder(Util::toNative(p));
}

tsii::BoardInfo* Board::GetBoardInfo()
{
    return tsii::Board::getBoardInfo();
}

// Always Control (constant 1 in the original IL).
tsii::FilePlayer* Board::GetFilePlayer()
{
    return tsii::Board::getFilePlayer(tsii::Control);
}

// ---- BoardInfo (TWC.Tsii.BoardInfo) ----

BoardInfo::BoardInfo(Board^ b)
{
    bi = b->GetBoardInfo();
}

BoardInfo::~BoardInfo()
{
}

void BoardInfo::getFrameDimensions(int% width, int% height)
{
    int w, h;
    bi->getFrameDimensions(w, h);                                           // vft +0
    width = w;
    height = h;
}

int BoardInfo::getNumAudioChannels()
{
    return bi->getNumAudioChannels();                                       // vft +4
}

bool BoardInfo::isHD()
{
    return bi->isHD();                                                      // vft +8
}

bool BoardInfo::isSD()
{
    return bi->isSD();                                                      // vft +12
}

bool BoardInfo::useFilePlayer()
{
    return bi->useFilePlayer();                                             // vft +16
}

}} // namespace TWC::Tsii

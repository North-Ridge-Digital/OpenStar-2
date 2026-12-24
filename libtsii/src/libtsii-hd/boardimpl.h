// boardimpl.h -- original: i2hd\libtsii\libtsii-hd\boardimpl.h.
// PDB UDTs tsii::BoardImpl (sizeof 10816) and tsii::BoardInfoImpl (sizeof 4, exported).
#pragma once

#include "board.h"
#include "tsii_ioctl.h"

namespace tsii {

// Board backed by \\.\TS_II_BUS\Board. Asynchronous requests (signalAtTimeCode,
// listenForHealthEvents) live in ovlList until the driver completes them.
class BoardImpl : public Board
{
    friend class Board;     // Board::open is the only creator (constructor is private)
public:
    virtual ~BoardImpl();
    virtual bool uploadFirmware(unsigned char* buff, unsigned long offset, unsigned long length);
    virtual bool downloadFirmware(unsigned char* buff, unsigned long offset, unsigned long length);
    virtual void signalAtTimeCode(VideoTimeCode vtc, void* h, TimeSource src);
    virtual void signalInFrames(unsigned int frames, void* h, TimeSource src);
    virtual void cancelTimeCode(VideoTimeCode vtc, void* h, TimeSource src);
    virtual void queryTimeCode(VideoTimeCode& vizTimeCode, VideoTimeCode& currentTimeCode);
    virtual void queryPerformance(PerformanceStats& ps);
    virtual bool status(void* statusBuffer);
    virtual std::string getFirmwareVersion();
    virtual bool persistentConfigAdd(std::string key, std::string value);
    virtual bool persistentConfigRemove(std::string key, std::string value);
    virtual bool persistentConfigUpdate(std::string key, std::string value);
    virtual bool persistentConfigInit(std::string key, std::string value);
    virtual void persistentConfigComplete();
    virtual std::string getHealth();
    virtual void listenForHealthEvents(void* h);
    virtual void updateTime(unsigned int time, bool isDst);

private:
    BoardImpl(Mode mode);
    virtual std::string getBoardInfo();     // vft +72 (only in BoardImpl)
    void GetOverlappedEntry(OVERLAPPED** olp);
    void AcquireLock();
    void ReleaseLock();

    Mode mode_;                                 // +4
    HANDLE handle_;                             // +8
    FlashFirmwareParams fwData_;                // +12
    KeyValueParams kvp_;                        // +20
    GetHealthParams ghp_;                       // +532
    PersistentConfigBlockParams pCfgBlock_;     // +540 (unused)
    OVERLAPPED ovlList[512];                    // +548
    CRITICAL_SECTION ovlLock;                   // +10788
    int ovlCount;                               // +10812 (unused)
};

// Fixed 1080i / 6-channel description of the HD card. The constructors are compiler-generated
// (emitted in board.obj: 0x10015610, copy 0x10015670, operator= 0x100156E0).
class DLLEXPORT BoardInfoImpl : public BoardInfo
{
public:
#if defined(_MSC_VER) && _MSC_VER >= 1900
    // See VideoTimeCode (timecode.h): keeps v143 from exporting implicit move members.
    BoardInfoImpl() = default;
    BoardInfoImpl(const BoardInfoImpl&) = default;
    BoardInfoImpl& operator=(const BoardInfoImpl&) = default;
#endif
    virtual void getFrameDimensions(int& width, int& height);
    virtual int  getNumAudioChannels();
    virtual bool isHD();
    virtual bool isSD();
    virtual bool useFilePlayer();
};

} // namespace tsii

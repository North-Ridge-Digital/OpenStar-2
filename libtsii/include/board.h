// board.h -- original: i2\libtsii\include\board.h (PDB source list).
// Class shapes from the PDB UDTs tsii::Board (type 0x5252 in libtsii.pdb) and tsii::BoardInfo
// (0x5217); vtable slot offsets are the PDB "vftable offset" values quoted on each method.
//
// Board is both the abstract interface of the card and the factory for the other components.
// The static factories are implemented three times:
//   libtsii.dll    -- forwards to the platform DLL it loads (src/libtsii/board.cpp)
//   libtsii-hd.dll -- creates the TS_II_BUS driver implementations (src/libtsii-hd/board.cpp)
//   libtsii-jr.dll -- creates the shared-memory/pipe implementations (src/libtsii-jr/board.cpp)
// setPlatform exists only in libtsii.dll (it is not exported by -hd/-jr), so it is declared only
// when building or consuming the dispatcher (LIBTSII_BACKEND is defined by the -hd/-jr projects).
#pragma once

#include <string>
#include "dllimportexport.h"
#include "mode.h"
#include "timecode.h"
#include "performancestats.h"

namespace tsii {

class Blender;
class Switcher;
class OfflineDecoder;
class BoardInfo;
class FilePlayer;

// Static description of the board's video/audio format. No destructor is declared (the PDB
// lists only the two constructors and the compiler-generated operator=, and no ??1BoardInfo
// is exported), so deleting through BoardInfo* does not run a derived destructor.
class DLLEXPORT BoardInfo
{
public:
#if defined(_MSC_VER) && _MSC_VER >= 1900
    // See VideoTimeCode (timecode.h): keeps v143 from exporting implicit move members.
    BoardInfo() = default;
    BoardInfo(const BoardInfo&) = default;
    BoardInfo& operator=(const BoardInfo&) = default;
#endif
    virtual void getFrameDimensions(int& width, int& height) = 0;   // vft +0
    virtual int  getNumAudioChannels() = 0;                         // vft +4
    virtual bool isHD() = 0;                                        // vft +8
    virtual bool isSD() = 0;                                        // vft +12
    virtual bool useFilePlayer() = 0;                               // vft +16
};

class DLLEXPORT Board
{
public:
#ifndef LIBTSII_BACKEND
    // libtsii.dll 0x100128A0: overrides the platform otherwise read from TSII_PLATFORM or
    // I2AppConfig.xml. Must be called before the first factory call to have any effect.
    static void setPlatform(const char* platform);
#endif
    static Board*          open(Mode mode);
    static Blender*        getBlender(Mode mode);
    static Switcher*       getSwitcher(Mode mode);
    static OfflineDecoder* getOfflineDecoder(Mode mode);
    static BoardInfo*      getBoardInfo();
    static FilePlayer*     getFilePlayer(Mode mode);

    // libtsii.dll 0x10011D10, -hd 0x10011EA0, -jr 0x10016310 (empty body, emitted inline).
    virtual ~Board() {}                                                                     // vft +0
    virtual bool uploadFirmware(unsigned char* buff, unsigned long offset, unsigned long length) = 0;   // +4
    virtual bool downloadFirmware(unsigned char* buff, unsigned long offset, unsigned long length) = 0; // +8
    virtual void signalAtTimeCode(VideoTimeCode vtc, void* eventHandle, TimeSource src) = 0;  // +12
    virtual void signalInFrames(unsigned int frames, void* eventHandle, TimeSource src) = 0;  // +16
    virtual void cancelTimeCode(VideoTimeCode vtc, void* eventHandle, TimeSource src) = 0;    // +20
    virtual void queryTimeCode(VideoTimeCode& vizTime, VideoTimeCode& currentTime) = 0;      // +24
    virtual void queryPerformance(PerformanceStats& stats) = 0;                               // +28
    virtual bool status(void* statusBuffer) = 0;                                              // +32
    virtual std::string getFirmwareVersion() = 0;                                             // +36
    virtual bool persistentConfigAdd(std::string key, std::string value) = 0;                 // +40
    virtual bool persistentConfigRemove(std::string key, std::string value) = 0;              // +44
    virtual bool persistentConfigUpdate(std::string key, std::string value) = 0;              // +48
    virtual bool persistentConfigInit(std::string key, std::string value) = 0;                // +52
    virtual void persistentConfigComplete() = 0;                                              // +56
    virtual std::string getHealth() = 0;                                                      // +60
    virtual void listenForHealthEvents(void* eventHandle) = 0;                                // +64
    virtual void updateTime(unsigned int time, bool isDst) = 0;                               // +68
};

} // namespace tsii

// boardimpl.h -- original: i2jr\pc\src\i2jr_libtsii\libtsii-jr\boardimpl.h.
// PDB UDTs tsii::BoardImpl (200 bytes), tsii::BoardImpl::ReplyInfo, tsii::BoardInfoImpl (exported).
//
// The JR "board" is the I2JPipeline process. Timer and file/program requests go over the
// "TwcLibTsiiPipeline" named pipe as TwcShmRpcRq messages; time codes and video format are read
// directly from the TwcVizGst shared memory block.
#pragma once

#include "board.h"
#include "twcshm/twcshmipc.h"
#include "twcshm/twcshmrpc.h"
#include "twcshm/twcvizgst.h"

namespace tsii {

class BoardImpl : public Board
{
    friend class Board;
    friend class BoardInfoImpl;
    friend class SwitcherImpl;
    friend class FilePlayerImpl;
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
    // Where RpcRx deposits the reply of a synchronous request (pointed to by rq.base.clientId).
    struct ReplyInfo
    {
        TwcShmRpcRqLe_s* rply;
        int rplyLen;
        TwcShmEvent* evt;
    };

    BoardImpl(Mode mode);
    int  RpcWaitConnect();
    static void __cdecl RpcConnect(unsigned char* client_data, TwcShmPipeClient_s* client);
    static void __cdecl RpcDisconnect(unsigned char* client_data, TwcShmPipeClient_s* client);
    static void __cdecl RpcRx(unsigned char* client_data, TwcShmPipeClient_s* client, unsigned char* data, int dataLen);
    static int  __cdecl RpcAllMatchFn(unsigned char* userData, TwcShmRpcRqLe_s* rq);
    void RpcSendRq(TwcShmRpcRq* rqUser, int rqLen, bool oneWay);
    int  RpcSendReceiveRq(TwcShmRpcRq* rqUser, int rqLen, int maxMs, TwcShmRpcRqLe_s** rply);

    _TwcVizGstClient vizGstClient;      // +4   (Board::getBlender hands &vizGstClient to BlenderImpl)
    TwcShmPipeClient_s spClient;        // +84
    TwcLocalMutex lock;                 // +148
    TwcShmRqPool rqPool;                // +180
    TwcShmRpcActiveRqMgr rqActv;        // +192
};

// Format of the pipeline's video, read from shared memory on every call.
class DLLEXPORT BoardInfoImpl : public BoardInfo
{
public:
    BoardInfoImpl();
#if defined(_MSC_VER) && _MSC_VER >= 1900
    // See VideoTimeCode (timecode.h): keeps v143 from exporting implicit move members.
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

// main.cpp - tsii.x entry point (translation unit 0x10007214..0x1000c130).
//
// Started by /twc/run as "/twc/tsii.x &" when the card sits in a PCIe slot
// (/proc/irq/63/PPC440SP(E)-ADMA exists) and as "/twc/tsii.x -s &" (standalone) otherwise.
// The same binary runs on the decoder (TSTORM2, BOARD_TYPE=0) and the encoder (MISTRAL,
// BOARD_TYPE=1). Configuration comes from the environment that /twc/run exports from
// /mnt/data/tstorm_env (TSTORM_* keys) and from the options -b <boardType> and -s.
//
// File name INFERRED (the unit has no __FILE__ string). Function names other than main
// are INFERRED; their behaviour is from the addresses cited.
#include <sched.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <functional>
#include <boost/bind.hpp>
#include <boost/shared_ptr.hpp>
#include "Msg.h"
#include "MsgDispatcher.h"
#include "MsgChannel.h"
#include "FrameBuffer.h"
#include "FpgaAccess.h"
#include "OnlineDecoderMgr.h"
#include "OfflineDecoderMgr.h"
#include "PipelineMgr.h"
#include "BrdConfigMgr.h"
#include "NielsenMgr.h"
#include "tsii_types.h"
#include "tsii_msg_structures.h"

using namespace tsii;

/* 0x10007214 discardMsg(boost::shared_ptr<tsii::Msg>) -- standalone mode: DSP statistics
 * (STATS_OPCODE/DSP_STATISTICS) have no host to go to and are dropped here. */
static void discardMsg(boost::shared_ptr<Msg> msg)
{
}

/* 0x100075c8 routeDecoderMsgs(boost::shared_ptr<tsii::MsgDispatcher>, tsii::MsgChannel*, tsii::MsgChannel*)
 * Messages the managers produce for the host (written to /dev/ts2pcie, i.e. the upstream
 * MSGQ of ts2_pcie) or for the FPGA module (written to /dev/ts2fpga). */
static void routeDecoderMsgs(boost::shared_ptr<MsgDispatcher> dispatcher, MsgChannel* host, MsgChannel* fpga)
{
    dispatcher->registerHandler(TSII_MSG_TYPE(PPC_OPCODE, PPC_FRAME_FREE_CMD),                 /* 0x2808 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(BLENDER_OPCODE, BLENDER_FRAME_FREE_CMD),         /* 0x0402 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(PPC_OPCODE, PPC_OFL_DECODER_PKT_FREE_CMD),       /* 0x2908 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(BLENDER_OPCODE, BLENDER_VITC_CMD),               /* 0x0702 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(FPGA_OPCODE, FPGA_FRAME_SEND_CMD),               /* 0x3307 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), fpga));
    dispatcher->registerHandler(TSII_MSG_TYPE(PACKET_OPCODE, PACKET_UPSTR_IP_PKT_CMD),         /* 0x3c06 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(HEALTH_OPCODE, KVP_CMD),                         /* 0x010b */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(HEALTH_OPCODE, HEALTH_STAT_DONE),                /* 0x000b */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(FPGA_OPCODE, FPGA_SET_DFLTS_CMD),                /* 0x3407 */
                                std::bind1st(std::mem_fun(&MsgChannel::write), fpga));
}

/* 0x10007de8 routeEncoderMsgs(boost::shared_ptr<tsii::MsgDispatcher>, tsii::MsgChannel*)
 * The encoder (MISTRAL) only reports health/config key-value pairs to the host. */
static void routeEncoderMsgs(boost::shared_ptr<MsgDispatcher> dispatcher, MsgChannel* host)
{
    dispatcher->registerHandler(TSII_MSG_TYPE(HEALTH_OPCODE, KVP_CMD),                         /* 0x010b */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
    dispatcher->registerHandler(TSII_MSG_TYPE(HEALTH_OPCODE, HEALTH_STAT_DONE),                /* 0x000b */
                                std::bind1st(std::mem_fun(&MsgChannel::write), host));
}

/* 0x10007fe4 openDevice(std::string const&) -- O_RDWR; throws a std::string on failure */
static int openDevice(const std::string& name)
{
    int fd = open(name.c_str(), O_RDWR);
    if (fd == -1)
        throw std::string("couldn't open device '") + name + "'";
    return fd;
}

/* 0x10008204 main */
int main(int argc, char* argv[])
{
    // Defaults (0x10008238..0x100082d0); the PIDs are the transport-stream PIDs of the
    // offline (host-spooled MPEG) and online (ASI / UDP) decoders.
    int offlDecAudPid = 482;
    int offlDecVidPid = 481;
    int offlDecPcrPid = 481;
    int onlDecAudPid = 210;
    int onlDecVidPid = 208;
    int onlDecPcrPid = 208;
    int onlDecDatPid = 1561;
    int onlDecDpiPid = 220;
    uint8_t dfltBkgVidSrc = 2;               /* TSII_ONLINE_DECODER_INPUT_SOURCE */
    int boardType = 0;                       /* 0 = decoder (TSTORM2), 1 = encoder (MISTRAL) */
    int sdDecoder = 0;                       /* BOARD_ID "SD Decoder" */
    int standAlone = 0;                      /* -s */
    const char* ipInput = "udp:224.1.1.101:1234";  /* only printed; ts_rec does the receiving */
    int onlineInput = 1;                     /* INFERRED: 1 = ASI, 2 = IP (UDP_IN set) */
    const char* dfltNielsenSid = "FD,9003,ZC";
    int dfltNielsenMode = 3;
    int useNielsen = 0;

    char* env = getenv("BOARD_TYPE");
    if (env != NULL)
    {
        boardType = atoi(env);
        std::cout << "setting boardType to " << boardType << std::endl;
    }
    char* boardId = getenv("BOARD_ID");
    if (boardId != NULL && strncmp(boardId, "SD Decoder", 10) == 0)
        sdDecoder = 1;

    if (boardType == 0)
    {
        if ((env = getenv("TSTORM_OFFL_DEC_AUD_PID")) != NULL)
        {
            offlDecAudPid = atoi(env);
            std::cout << "setting offlDecAudPid to " << offlDecAudPid << std::endl;
        }
        if ((env = getenv("TSTORM_OFFL_DEC_VID_PID")) != NULL)
        {
            offlDecVidPid = atoi(env);
            std::cout << "setting offlDecVidPid to " << offlDecVidPid << std::endl;
        }
        if ((env = getenv("TSTORM_OFFL_DEC_PCR_PID")) != NULL)
        {
            offlDecPcrPid = atoi(env);
            std::cout << "setting offlDecPcrPid to " << offlDecPcrPid << std::endl;
        }
        if ((env = getenv("TSTORM_ONL_DEC_AUD_PID")) != NULL)
        {
            onlDecAudPid = atoi(env);
            std::cout << "setting onlDecAudPid to " << onlDecAudPid << std::endl;
        }
        if ((env = getenv("TSTORM_ONL_DEC_VID_PID")) != NULL)
        {
            onlDecVidPid = atoi(env);
            std::cout << "setting onlDecVidPid to " << onlDecVidPid << std::endl;
        }
        if ((env = getenv("TSTORM_ONL_DEC_PCR_PID")) != NULL)
        {
            onlDecPcrPid = atoi(env);
            std::cout << "setting onlDecPcrPid to " << onlDecPcrPid << std::endl;
        }
        if ((env = getenv("TSTORM_ONL_DEC_DAT_PID")) != NULL)
        {
            onlDecDatPid = atoi(env);
            std::cout << "setting onlDecDatPid to " << onlDecDatPid << std::endl;
        }
        if ((env = getenv("TSTORM_ONL_DEC_DPI_PID")) != NULL)
        {
            onlDecDpiPid = atoi(env);
            std::cout << "setting onlDecDpiPid to " << onlDecDpiPid << std::endl;
        }
        if ((env = getenv("TSTORM_DFLT_BKG_VID_SRC")) != NULL)
        {
            dfltBkgVidSrc = atoi(env);
            // printed as a character (operator<<(ostream&, unsigned char))
            std::cout << "setting dfltBkgVidSrc to " << dfltBkgVidSrc << std::endl;
        }
        if ((env = getenv("UDP_IN")) != NULL)
        {
            ipInput = env;
            std::cout << "setting IP input to " << ipInput << std::endl;
            onlineInput = 2;
        }
        if ((env = getenv("TSTORM_DFLT_NIELSEN_SID")) != NULL)
        {
            dfltNielsenSid = env;
            std::cout << "setting dfltNielsenSid to " << env << std::endl;
        }
        if ((env = getenv("TSTORM_DFLT_NIELSEN_MODE")) != NULL)
        {
            dfltNielsenMode = atoi(env);
            std::cout << "setting dfltNielsenMode to " << dfltNielsenMode << std::endl;
        }
        if ((env = getenv("TSTORM_NIELSEN_ENABLE")) != NULL)
        {
            useNielsen = atoi(env);
            std::cout << "setting useNielsen to " << useNielsen << std::endl;
        }
    }

    int opt;
    while ((opt = getopt(argc, argv, "sb:")) != -1)
    {
        switch (opt)
        {
        case 's':
            standAlone = 1;
            break;
        case 'b':
            boardType = atoi(optarg);
            break;
        case '?':
            if (optopt == 'b')
            {
                std::cout << "Board type option -b requires an arg. (0=decoder, 1=encoder)" << std::endl;
                break;
            }
            /* fall through */
        default:
            std::cout << "Unknown option " << optopt << std::endl;
        }
    }

    int pcieFd = -1;
    int fpgaFd = -1;

    // INFERRED meaning: per-board decoder parameters handed to the two decoder managers
    // (see OnlineDecoderMgr.h / OfflineDecoderMgr.h).
    int onlineDecArg;
    int offlineDecArg;
    if (sdDecoder)
    {
        onlineDecArg = 15;
        offlineDecArg = 24;
        if (standAlone == 1)
            offlineDecArg = 9;
    }
    else
    {
        onlineDecArg = 7;
        offlineDecArg = 23;
    }

    try
    {
        if (boardType == 0)
        {
            sched_param sp;
            memset(&sp, 0, sizeof(sp));
            sp.sched_priority = 71;
            if (sched_setscheduler(0, SCHED_RR, &sp) != 0)
                std::cout << "Unable to set priority of tsii app" << std::endl;

            int decodeDelay;   /* INFERRED name: 2800, or 850 with the Nielsen card */
            {
                FpgaAccess fpga;
                // FPGA register 0x18 bit 0: Nielsen daughter card present (/twc/run reads
                // the same bit with "fpga_peek 18").
                if (useNielsen != 0 && (fpga.read(0x18) & 1) == 0)
                {
                    std::cout << "Nielsen Card not present." << std::endl;
                    useNielsen = 0;
                }
                fpga.write(0x16, dfltBkgVidSrc == 1 ? (useNielsen != 0 ? 0x230 : 0x630) : 0);
                decodeDelay = 2800;
                if (useNielsen != 0)
                    decodeDelay = 850;
                fpga.write(0x09, useNielsen != 0 ? 0x11 : 0);
            }

            if (standAlone == 1)
            {
                // No host: only the online decoder (ASI input) runs; DSP statistics are dropped.
                boost::shared_ptr<MsgDispatcher> dispatcher(new MsgDispatcher);
                dispatcher->registerHandler(TSII_MSG_TYPE(STATS_OPCODE, DSP_STATISTICS), discardMsg);  /* 0x080d */
                OnlineDecoderMgr* onlineDecoder =
                    new OnlineDecoderMgr(dispatcher, 1, onlDecAudPid, onlDecVidPid, onlDecPcrPid,
                                         onlDecDatPid, onlDecDpiPid, decodeDelay, onlineDecArg);
                if (sdDecoder)
                    new OfflineDecoderMgr(dispatcher, onlDecAudPid, onlDecVidPid, onlDecPcrPid,
                                          decodeDelay, offlineDecArg);
                onlineDecoder->join();
            }
            else
            {
                pcieFd = openDevice("/dev/ts2pcie");
                fpgaFd = openDevice(sdDecoder ? "/dev/i2sd_dec_fpga" : "/dev/ts2fpga");
                FrameBuffer::map(pcieFd);

                boost::shared_ptr<MsgDispatcher> dispatcher(new MsgDispatcher);
                MsgChannel hostChannel(pcieFd, dispatcher);
                MsgChannel fpgaChannel(fpgaFd, dispatcher);
                routeDecoderMsgs(dispatcher, &hostChannel, &fpgaChannel);

                new PipelineMgr(dispatcher, dfltBkgVidSrc);
                OnlineDecoderMgr* onlineDecoder =
                    new OnlineDecoderMgr(dispatcher, onlineInput, onlDecAudPid, onlDecVidPid, onlDecPcrPid,
                                         onlDecDatPid, onlDecDpiPid, decodeDelay, onlineDecArg);
                OfflineDecoderMgr* offlineDecoder =
                    new OfflineDecoderMgr(dispatcher, offlDecAudPid, offlDecVidPid, offlDecPcrPid,
                                          decodeDelay, offlineDecArg);
                BrdConfigMgr* brdConfig = new BrdConfigMgr(dispatcher, 0);
                NielsenMgr* nielsen = new NielsenMgr(dispatcher, dfltNielsenSid, dfltNielsenMode, brdConfig);

                if (useNielsen & 4)
                {
                    // Debug aid (TSTORM_NIELSEN_ENABLE bit 2): inject a NIELSEN_SET_TIME
                    // command as if from the host: time 0x4C30B001 (2010-07-04 15:20:01 UTC),
                    // isDST 1.
                    boost::shared_ptr<Msg> msg = Msg::create(TSII_MSG_TYPE(NIELSEN_OPCODE, NIELSEN_SET_CMD),  /* 0x460c */
                                                             sizeof(TsiiNielsenCmd));
                    TsiiNielsenCmd* cmd = (TsiiNielsenCmd*)msg->buff();
                    cmd->cmd = NIELSEN_SET_TIME;
                    cmd->arg1 = 0x4C30B001;
                    cmd->arg2 = 1;
                    cmd->reserved = 0;
                    dispatcher->dispatch(msg);
                }

                nielsen->join();
                brdConfig->join();
                onlineDecoder->join();
                offlineDecoder->join();
                hostChannel.join();
                fpgaChannel.join();
                FrameBuffer::unmap();
            }
        }
        else
        {
            // Encoder (MISTRAL): host link and board configuration/health only; the
            // encoding itself is TWCEncServer on the DM6467s.
            pcieFd = openDevice("/dev/ts2pcie");
            boost::shared_ptr<MsgDispatcher> dispatcher(new MsgDispatcher);
            MsgChannel hostChannel(pcieFd, dispatcher);
            routeEncoderMsgs(dispatcher, &hostChannel);
            BrdConfigMgr* brdConfig = new BrdConfigMgr(dispatcher, boardType);
            brdConfig->join();
            hostChannel.join();
        }
    }
    catch (std::string& e)
    {
        std::cout << e.c_str() << std::endl;
    }
    catch (std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }

    if (pcieFd != -1)
        close(pcieFd);
    if (fpgaFd != -1)
        close(fpgaFd);
    return 0;
}

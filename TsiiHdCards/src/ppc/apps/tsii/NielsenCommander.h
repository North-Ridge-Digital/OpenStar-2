/*
 * NielsenCommander.h - serial command protocol to the Nielsen watermark encoder DSPs
 * ("ADSP"s) on the decoder card's Nielsen daughter board.
 *
 * Link: /dev/ttyS1, raw 8N1, 115200 baud (cfsetspeed code 0x11 = B115200 on PowerPC),
 * non-blocking. The single UART is muxed to one of numDsps_ (3) DSPs by FPGA register
 * 0x0A (selectDsp). Each DSP is first given address 1 << (i + 1) (2, 4, 8) by a
 * broadcast to address 0xE.
 *
 * Frame (ASCII hex, all bytes as two upper-case hex digits):
 *   '/'  HH(addr << 4 | cmd)  [extended: HH(addr << 4 | cmd >> 8) HH(cmd & 0xff)]
 *        args...  HH(checksum)  '\r'
 *   checksum = ~(0xAA + sum of the binary bytes after '/', folded by -255 while > 255)
 * Commands: 0x000 get mode (reply  /AAMMCC\r), 0x001 set mode (1 arg byte),
 *           0x003 set time (4 bytes BE), 0x005 set SID (type, sid16 BE, 2 check chars),
 *           0xF03 assign address (broadcast to 0xE, arg = new address).
 * After each frame: tcdrain, usleep(rspDelayUs_ = 20000), one read() of up to 100 bytes;
 * the reply must be '/' ... HH(checksum) '\r' with an even number of hex digits.
 *
 * Class layout (size 0xFC, operator new in NielsenMgr's constructor):
 *   +0 bool verbose, +4 rspDelayUs_, +8 sidType_, +12 sid_, +16 chk_[2], +20 mode_,
 *   +24 numDsps_, +28 FpgaAccess* fpga_, +32 fd_, +36 txBuf_[100], +136 rxBuf_[100],
 *   +236 txLen_, +240 rxLen_, +244 rspStart_, +248 rspLen_.
 *
 * The out-of-line members live in the optimised unit NielsenCommander.cpp
 * (0x1003f824..0x10040604). The inline members below were emitted out of line in the
 * -O0 NielsenMgr unit; their addresses are given per function. All member names except
 * SetSidInfo (from the string "NielsenCommander::SetSidInfo: Bad SID string") are
 * INFERRED.
 */
#ifndef TSII_NIELSENCOMMANDER_H
#define TSII_NIELSENCOMMANDER_H

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "FpgaAccess.h"

class NielsenCommander
{
public:
    NielsenCommander(FpgaAccess* fpga);
    ~NielsenCommander();

    int Open(const char* device);
    void Close();

    /* Parses "TYPE,SID,CC" (e.g. "FD,9003,ZC"): sidType_ = TYPE == "PC" ? 1 : 2,
     * sid_ = atoi(SID), chk_ = first two characters of CC. */
    void SetSidInfo(const char* sidString);

    static int Checksum(const uint8_t* data, int len);
    static int HexChecksum(const char* hex, int len);

    /* 0x100302fc NielsenCommander::SetDefaultMode(int) */
    void SetDefaultMode(int mode)
    {
        mode_ = mode;
    }

    /* 0x1003131c NielsenCommander::SelectDsp(unsigned short) -- FPGA reg 0x0A = UART mux */
    void SelectDsp(uint16_t dsp)
    {
        fpga_->write(0x0A, dsp);
    }

    /* 0x10031370 NielsenCommander::PutHex(unsigned char) */
    void PutHex(uint8_t b)
    {
        char hex[3];
        sprintf(hex, "%02X", b);
        txBuf_[txLen_++] = hex[0];
        txBuf_[txLen_++] = hex[1];
    }

    /* 0x10031418 NielsenCommander::StartCmd(unsigned char, int) */
    void StartCmd(uint8_t addr, int cmd)
    {
        txLen_ = 0;
        txBuf_[txLen_++] = '/';
        char hdr = addr << 4;
        if (cmd > 255)
        {
            hdr |= (char)(cmd >> 8);
            PutHex(hdr);
            PutHex(cmd);
        }
        else
        {
            PutHex((char)cmd | hdr);
        }
    }

    /* 0x10031510 NielsenCommander::PutHex32(unsigned int) */
    void PutHex32(uint32_t v)
    {
        PutHex(v >> 24);
        PutHex(v >> 16);
        PutHex(v >> 8);
        PutHex(v);
    }

    /* 0x100315a0 NielsenCommander::PutHex16(unsigned short) */
    void PutHex16(uint16_t v)
    {
        PutHex(v >> 8);
        PutHex(v);
    }

    /* 0x1003160c NielsenCommander::EndCmd() */
    void EndCmd()
    {
        PutHex(HexChecksum(txBuf_ + 1, txLen_ - 1));
        txBuf_[txLen_++] = '\r';
        txBuf_[txLen_] = 0;
    }

    /* 0x100316b4 NielsenCommander::CmdAssignAddr(unsigned char, unsigned char)
     * Only addr 1 would wait for a reply; it is always sent to the broadcast address 0xE. */
    int CmdAssignAddr(uint8_t addr, uint8_t newAddr)
    {
        StartCmd(addr, 0xF03);
        PutHex(newAddr);
        EndCmd();
        return Transact(addr == 1);
    }

    /* 0x1003173c NielsenCommander::CmdSetTime(unsigned char, unsigned int) */
    int CmdSetTime(uint8_t addr, uint32_t t)
    {
        StartCmd(addr, 3);
        PutHex32(t);
        EndCmd();
        return Transact(true);
    }

    /* 0x100317b0 NielsenCommander::SetTime(unsigned int) -- DSP 0 (address 2) only */
    int SetTime(uint32_t t)
    {
        SelectDsp(0);
        return CmdSetTime(2, t);
    }

    /* 0x10031808 NielsenCommander::CmdSetSid(unsigned char, unsigned char, unsigned short, const unsigned char*) */
    int CmdSetSid(uint8_t addr, uint8_t type, uint16_t sid, const uint8_t* chk)
    {
        StartCmd(addr, 5);
        PutHex(type);
        PutHex16(sid);
        PutHex(chk[0]);
        PutHex(chk[1]);
        EndCmd();
        return Transact(true);
    }

    /* 0x100318d0 NielsenCommander::SetSid() */
    int SetSid()
    {
        for (int i = 0; i < numDsps_; ++i)
        {
            SelectDsp(i);
            int rc = CmdSetSid(1 << (i + 1), sidType_, sid_, (const uint8_t*)chk_);
            if (rc != 0)
                return rc;
        }
        return 0;
    }

    /* 0x100319ac NielsenCommander::CmdSetMode(unsigned char, unsigned char) */
    int CmdSetMode(uint8_t addr, uint8_t mode)
    {
        StartCmd(addr, 1);
        PutHex(mode);
        EndCmd();
        return Transact(true);
    }

    /* 0x10031a24 NielsenCommander::SetMode(unsigned char) */
    int SetMode(uint8_t mode)
    {
        for (int i = 0; i < numDsps_; ++i)
        {
            SelectDsp(i);
            int rc = CmdSetMode(1 << (i + 1), mode);
            if (rc != 0)
                return rc;
        }
        return 0;
    }

    /* 0x10031ae4 NielsenCommander::InitDsps() */
    int InitDsps()
    {
        for (int i = 0; i < numDsps_; ++i)
        {
            SelectDsp(i);
            int rc = CmdAssignAddr(0xE, 1 << (i + 1));
            if (rc != 0)
                return rc;
        }
        int rc = SetSid();
        if (rc != 0)
            return rc;
        int rc2 = SetMode(mode_);
        if (rc2 != 0)
            return rc2;
        return 0;
    }

    /* 0x10031bf8 NielsenCommander::SetSidInfo(int, int, const char*) */
    void SetSidInfo(int type, int sid, const char* chk)
    {
        sidType_ = type;
        sid_ = sid;
        memcpy(chk_, chk, 2);
    }

    /* 0x10031c64 NielsenCommander::CmdGetMode(unsigned char, int*) */
    int CmdGetMode(uint8_t addr, int* mode)
    {
        StartCmd(addr, 0);
        EndCmd();
        if (Transact(true) < 0)
            return -1;
        sscanf(rxBuf_ + rspStart_ + 2, "%02X", mode);
        return 0;
    }

    /* 0x10031d1c NielsenCommander::GetMode()
     * Returns the mode common to all DSPs, -1 on a transaction failure, -2 if the DSPs
     * disagree. */
    int GetMode()
    {
        int first;
        int mode[1];
        for (int i = 0; i < numDsps_; ++i)
        {
            SelectDsp(i);
            if (CmdGetMode(1 << (i + 1), mode) != 0)
                return -1;
            if (i == 0)
                first = mode[0];
            else if (first != mode[0])
                return -2;
        }
        return first;
    }

    bool verbose;           /* +0   NielTx/NielRx tracing (NielsenMgr sets false) */

private:
    int CheckResponse();
    int Transact(bool wantResponse);

    int rspDelayUs_;        /* +4   20000 */
    int sidType_;           /* +8   1 = "PC", 2 = anything else */
    int sid_;               /* +12  9003 */
    char chk_[2];           /* +16  "ZC" */
    int mode_;              /* +20  3 */
    int numDsps_;           /* +24  3 */
    FpgaAccess* fpga_;      /* +28  */
    int fd_;                /* +32  -1 when closed */
    char txBuf_[100];       /* +36  */
    char rxBuf_[100];       /* +136 */
    int txLen_;             /* +236 */
    int rxLen_;             /* +240 */
    int rspStart_;          /* +244 */
    int rspLen_;            /* +248 */
};

#endif /* TSII_NIELSENCOMMANDER_H */

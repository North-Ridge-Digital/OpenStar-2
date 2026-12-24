/*
 * NielsenCommander.cpp - out-of-line members of NielsenCommander (optimised unit
 * 0x1003f824..0x10040604; built with OPTFLAGS, see the Makefile). Protocol summary and
 * class layout: NielsenCommander.h.
 *
 * Constructor/destructor variants: the -O2 build emitted both C1/C2 and D1/D2 bodies.
 * C1 0x1003fcd8 and D1 0x1003fbe0 are the ones NielsenMgr calls; the destructor bodies
 * are single branches to Close().
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <string>
#include "NielsenCommander.h"

/* 0x1003f824 NielsenCommander::Checksum(const unsigned char*, int)
 * INFERRED: nothing in tsii.x calls it (HexChecksum is the live variant). */
int NielsenCommander::Checksum(const uint8_t* data, int len)
{
    int sum = 0xAA;
    for (int i = 0; i < len; ++i)
        sum += data[i];
    while (sum > 255)
        sum -= 255;
    return ~sum & 0xFF;
}

/* 0x1003f874 NielsenCommander::HexChecksum(const char*, int)
 * Same checksum over len hex digits (len / 2 bytes). */
int NielsenCommander::HexChecksum(const char* hex, int len)
{
    int sum = 0xAA;
    for (int i = 0; i < len / 2; ++i)
    {
        unsigned int b;
        sscanf(hex, "%02X", &b);
        hex += 2;
        sum += b;
    }
    while (sum > 255)
        sum -= 255;
    return ~sum & 0xFF;
}

/* 0x1003f924 NielsenCommander::CheckResponse()
 * 0 = good, -1 = read error, -2 = no '\r', -3 = bad length, -4 = checksum mismatch.
 * Note: rxBuf_[0] is overwritten with '/' whatever was received. */
int NielsenCommander::CheckResponse()
{
    if (rxLen_ == 0)
        return 0;
    if (rxLen_ < 0)
        return -1;

    rxBuf_[0] = '/';
    rspStart_ = 1;
    for (int i = 1; i < rxLen_; ++i)
    {
        if (rxBuf_[i] == '\r')
        {
            rspLen_ = i - 1;
            if (rspLen_ <= 1 || (rspLen_ & 1) != 0)
                return -3;
            int chk = HexChecksum(rxBuf_ + rspStart_, rspLen_ - 2);
            unsigned int rxChk;
            sscanf(rxBuf_ + rspStart_ + rspLen_ - 2, "%02X", &rxChk);
            if (chk == (int)rxChk)
                return 0;
            return -4;
        }
    }
    return -2;
}

/* 0x1003fa44 NielsenCommander::Transact(bool) */
int NielsenCommander::Transact(bool wantResponse)
{
    rxLen_ = 0;
    if (verbose)
        printf("NielTx: %s\n", txBuf_);
    if (write(fd_, txBuf_, txLen_) != txLen_)
        return -1;

    int rc = 0;
    tcdrain(fd_);
    usleep(rspDelayUs_);
    if (wantResponse)
    {
        rxLen_ = read(fd_, rxBuf_, 100);
        if (rxLen_ <= 0)
        {
            rc = -1;
            if (verbose)
                puts("NielRx: No Response!");
        }
        else
        {
            rc = CheckResponse();
            if (verbose)
            {
                rxBuf_[rxLen_] = 0;     /* rxLen_ == 100 writes into txLen_ (original) */
                printf("NielRx: %s\n", rxBuf_);
                if (rc != 0)
                    printf("        RspCheck:  %d\n", rc);
            }
        }
    }
    return rc;
}

/* 0x1003fba0 NielsenCommander::Close() */
void NielsenCommander::Close()
{
    if (fd_ >= 0)
    {
        close(fd_);
        fd_ = -1;
    }
}

/* 0x1003fbe0, 0x1003fbe4 NielsenCommander::~NielsenCommander() [D1, D2] */
NielsenCommander::~NielsenCommander()
{
    Close();
}

/* 0x1003fbe8 NielsenCommander::Open(const char*) */
int NielsenCommander::Open(const char* device)
{
    Close();
    fd_ = open(device, O_RDWR);
    if (fd_ < 0)
        return -1;

    tcflush(fd_, TCIOFLUSH);
    struct termios tio;
    if (tcgetattr(fd_, &tio) != 0)
        return -1;
    cfmakeraw(&tio);
    if (cfsetspeed(&tio, B115200) != 0)     /* 0x11 in the PowerPC termbits */
        return -1;
    /* The -O2 code is c_cflag & 0x7fff60ff | 0x8b00 (PowerPC values). */
    tio.c_cflag &= ~(PARENB | CSTOPB | CSIZE | CRTSCTS);
    tio.c_cflag |= CS8 | CREAD | CLOCAL;
    if (tcsetattr(fd_, TCSANOW, &tio) != 0)
        return -1;
    if (fcntl(fd_, F_SETFL, O_NONBLOCK) != 0)
        return -1;
    return 0;
}

/* 0x1003fcd8, 0x1003fd1c NielsenCommander::NielsenCommander(FpgaAccess*) [C1, C2] */
NielsenCommander::NielsenCommander(FpgaAccess* fpga)
    : verbose(false),
      rspDelayUs_(20000),
      sidType_(1),
      sid_(9003),
      mode_(3),
      numDsps_(3),
      fpga_(fpga),
      fd_(-1)
{
    chk_[0] = 'Z';
    chk_[1] = 'C';
}

/* 0x1003fd60 NielsenCommander::SetSidInfo(const char*) */
void NielsenCommander::SetSidInfo(const char* sidString)
{
    std::string str(sidString);
    std::string type;
    int p1 = str.find(",");
    if (p1 < 0)
    {
        puts("NielsenCommander::SetSidInfo: Bad SID string");
        return;
    }
    type = str.substr(0, p1);

    std::string sid;
    int p2 = str.find(",", p1 + 1);
    if (p2 < 0)
    {
        puts("NielsenCommander::SetSidInfo: Bad SID string");
        return;
    }
    sid = str.substr(p1 + 1, p2 - p1 - 1);

    std::string chk;
    chk = str.substr(p2 + 1);

    sidType_ = (type.compare("PC") != 0) + 1;
    sid_ = atoi(sid.c_str());
    chk_[0] = chk.data()[0];
    chk_[1] = chk.data()[1];
}

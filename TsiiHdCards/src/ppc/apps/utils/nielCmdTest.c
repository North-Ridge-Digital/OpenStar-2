/*
 * nielCmdTest.c - command-line test of the Nielsen (audience-measurement) DSPs of the
 * decoder board: sends commands of the DSPs' ASCII-hex serial protocol over /dev/ttyS1
 * (115200 8N1 raw, non-blocking), routing the UART to DSP 0..2 with FPGA register 0x0A.
 *
 *   nielCmdTest cmd [cmd ...]        (commands run in order; see usage())
 *     -n <1 or 3>  number of DSPs (default 3)
 *     -c <hex>     send "/<hex><checksum>\r" and read the response
 *     -1           assign addresses: to each DSP i, broadcast cmd 0xEF03 + (1 << (i+1))
 *     -2           assign SIDs: cmd 5 = 01 232B 5A 43 (type 1, SID 9003, "ZC")
 *     -3           set mode: cmd 1 = 03
 *     -4           set time of DSP 0 (address 2): cmd 3 = 9D2A8741
 *     -si T,N,ZZ   SID info for -i: T "PC" -> type 1, anything else 2; N decimal SID;
 *                  ZZ two characters (default FD... in the usage, really 1/9003/"ZC")
 *     -i           one-time init (-1, then -2 and -3 with the -si values), then set time
 *     -s           status of each DSP: encode mode (cmd 0), time (2), SID (4), decoder
 *                  SID (6), revision info (0xF01)
 *     -m           start the NielsenManager thread (init, then sets the time whenever
 *                  asked); after the last argument the program then sends it a time
 *                  counting up from 0x9D2A8741 once a second, forever
 *     -d <dsp>     route the UART to DSP 0..2
 *     -l0, -l1     logging (Tx/Rx lines, FPGA writes) off / on (default on)
 *     -w <us>      wait between a command and reading its response (default 20000)
 * An unknown argument prints "Bad arg" and the usage and goes on with the next one.
 * Exit status -1 without arguments or if /dev/ttyS1 does not open, else 0.
 *
 * Frame: '/', then hex bytes: first (dsp address << 4) | cmd (address 1 << (dsp+1),
 * 0xE = broadcast; a command > 0xFF takes two bytes), then the parameters, then a
 * checksum: 0xAA plus the bytes, folded to 8 bits by subtracting 255, inverted; then
 * '\r'. A response is checked the same way (rx[0] is overwritten with '/'; its payload
 * after the 2-character header is parsed by -s).
 *
 * Reconstructed from /twc/utils/nielCmdTest (decoder and encoder copies byte-identical;
 * 20256 bytes, sha256 7cbd0375e63f...). The original is C++ (std::string, exceptions),
 * stripped: the class names NielsenCommander and NielsenManager are the original's (from
 * its messages); all function names are INFERRED. The methods are written as functions
 * taking the object (same calling convention); compiled as C++ (gnu++98, COW
 * std::string, see utils.mk). gcc 4.2 inlined the small command helpers at some call
 * sites and not at others; the *_i helpers below are those inline copies. The FPGA
 * register functions are fpga_mem.h.
 *
 * Devices: /dev/ttyS1, /dev/mem (FPGA). Not called by any script on the cards.
 */
#define FPGA_MEM_C_API      /* C-style FpgaRegIo functions (stripped original) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <termios.h>
#include <unistd.h>
#include <string>

#include "fpga_mem.h"

#define NIEL_DEV            "/dev/ttyS1"
#define FPGA_REG_DSP_SEL    0x0A
#define NIEL_BUF_SIZE       100
#define NIEL_BROADCAST      0xE
#define NIEL_DSP_ADDR(i)    (1 << ((i) + 1))
#define NIEL_TEST_TIME      0x9D2A8741

/* Nielsen DSP commands (names INFERRED from the -s messages) */
#define NIEL_CMD_GET_ENCODE_MODE    0x000
#define NIEL_CMD_SET_MODE           0x001
#define NIEL_CMD_GET_TIME           0x002
#define NIEL_CMD_SET_TIME           0x003
#define NIEL_CMD_GET_SID            0x004
#define NIEL_CMD_SET_SID            0x005
#define NIEL_CMD_GET_DEC_SID        0x006
#define NIEL_CMD_GET_REVISION       0xF01
#define NIEL_CMD_ASSIGN_ADDRESS     0xF03

struct NielsenCommander         /* 252 bytes */
{
    bool verbose;
    int rx_wait_us;
    int sid_type;               /* 1 "PC", 2 other */
    int sid;
    char sid_zc[2];
    int mode;
    int n_dsps;
    struct FpgaRegIo *fpga;
    int fd;
    char tx[NIEL_BUF_SIZE];
    char rx[NIEL_BUF_SIZE];
    int tx_len;
    int rx_len;
    int rx_pos;                 /* start of the response payload in rx */
    int rx_payload_len;

    inline __attribute__((always_inline)) ~NielsenCommander();
};

struct NielsenManager           /* 108 bytes */
{
    bool verbose;
    struct NielsenCommander *cmdr;
    pthread_t thread;
    bool run;
    bool need_init;
    bool init_done;
    bool waiting;
    bool wake;
    int time;
    int last_time;
    int last_set_time;
    pthread_mutex_t lock;
    pthread_cond_t cond;
    int set_interval;           /* seconds */
};

int NielsenCommander_Close(struct NielsenCommander *c);
void NielsenManager_Init(struct NielsenManager *m, struct NielsenCommander *cmdr);
int NielsenManager_Start(struct NielsenManager *m);
void NielsenManager_SetTime(struct NielsenManager *m, int t, int force);

/* The destructor: the original has it out of line as two "b Close" stubs (0x100025b4,
 * 0x100025b8; not functions in the IDA list, calls to them count as calls to Close) */
inline NielsenCommander::~NielsenCommander()
{
    NielsenCommander_Close(this);
}

/* FpgaRegIo: route the UART to DSP n (inline in the original) */
static inline __attribute__((always_inline)) void fpga_set_dsp(struct FpgaRegIo *f, int n)
{
    FPGA_REG(f->base, FPGA_REG_DSP_SEL) = n;
    if (f->verbose)
        printf("FPGA Reg %02X <= %04X\n", FPGA_REG_DSP_SEL, (unsigned short)n);
}

/* append one byte as two hex characters (inline in the original) */
static inline __attribute__((always_inline)) void add_byte(struct NielsenCommander *c, int b)
{
    char hex[20];

    sprintf(hex, "%02X", b);
    c->tx[c->tx_len++] = hex[0];
    c->tx[c->tx_len++] = hex[1];
}

/* nielCmdTest 0x10000de0 */
void usage(const char *prog)
{
    printf("usage: %s cmd cmd ...\n", prog);
    puts("Commands:");
    puts("-n <1 or 3>  // Set N DSPs.");
    puts("-c <hex>     // Send command.");
    puts("-1           // Assign adddresses.");
    puts("-2           // Assign SID's.");
    puts("-3           // Set mode.");
    puts("-4           // Set time (DSP1).");
    puts("-si          // Set SID Info (FD,9003,ZC)");
    puts("-i           // One-time init.");
    puts("-s           // Get status.");
    puts("-m           // Test NielsenManager.");
    puts("-d <dsp>     // Steer uart (0..2).");
    puts("-l0          // Disable logging.");
    puts("-l1          // Enable logging.");
    puts("-w <us>      // Set rx wait in us.");
}

static inline __attribute__((always_inline))
void start_cmd_i(struct NielsenCommander *c, int addr, int cmd)
{
    int b;

    c->tx[0] = '/';
    c->tx_len = 1;
    if (cmd > 0xFF)
    {
        add_byte(c, ((addr << 4) & 0xF0) | ((cmd >> 8) & 0xFF));
        b = cmd & 0xFF;
    }
    else
        b = (unsigned char)((addr << 4) | cmd);
    add_byte(c, b);
}

/* nielCmdTest 0x10002070 */
void NielsenCommander_StartCmd(struct NielsenCommander *c, int addr, int cmd)
{
    start_cmd_i(c, addr, cmd);
}

/* nielCmdTest 0x10002248: frame checksum over len hex characters */
int NielsenCommander_Checksum(const char *hex, int len)
{
    int sum = 0xAA;
    int n;
    int v;

    for (n = len / 2; n > 0; n--)
    {
        sscanf(hex, "%02X", &v);
        hex += 2;
        sum += v;
    }
    while (sum > 255)
        sum -= 255;
    return (unsigned char)~sum;
}

static inline __attribute__((always_inline)) void end_cmd_i(struct NielsenCommander *c)
{
    add_byte(c, NielsenCommander_Checksum(c->tx + 1, c->tx_len - 1));
    c->tx[c->tx_len++] = '\r';
    c->tx[c->tx_len] = '\0';
}

/* nielCmdTest 0x10002168 */
void NielsenCommander_EndCmd(struct NielsenCommander *c)
{
    end_cmd_i(c);
}

/* nielCmdTest 0x100022f8: 0 ok (or nothing received), -1 read error, -2 no '\r',
 * -3 bad length, -4 bad checksum */
int NielsenCommander_CheckRsp(struct NielsenCommander *c)
{
    int i;
    int sum;
    int v;

    if (c->rx_len == 0)
        return 0;
    if (c->rx_len < 0)
        return -1;
    c->rx[0] = '/';
    c->rx_pos = 1;
    for (i = 1; i < c->rx_len; i++)
    {
        if (c->rx[i] == '\r')
        {
            c->rx_payload_len = i - 1;
            if (c->rx_payload_len <= 1 || (c->rx_payload_len & 1))
                return -3;
            sum = NielsenCommander_Checksum(c->rx + c->rx_pos, c->rx_payload_len - 2);
            sscanf(c->rx + c->rx_pos + c->rx_payload_len - 2, "%02X", &v);
            return sum == v ? 0 : -4;
        }
    }
    return -2;
}

/* nielCmdTest 0x10002418: send tx; with want_rsp read and check the response */
int NielsenCommander_Send(struct NielsenCommander *c, int want_rsp)
{
    int rc;

    c->rx_len = 0;
    if (c->verbose)
        printf("NielTx: %s\n", c->tx);
    if (write(c->fd, c->tx, c->tx_len) != c->tx_len)
        return -1;
    tcdrain(c->fd);
    usleep(c->rx_wait_us);
    if (!want_rsp)
        return 0;
    c->rx_len = read(c->fd, c->rx, NIEL_BUF_SIZE);
    if (c->rx_len <= 0)
    {
        if (c->verbose)
            puts("NielRx: No Response!");
        return -1;
    }
    rc = NielsenCommander_CheckRsp(c);
    if (c->verbose)
    {
        c->rx[c->rx_len] = '\0';
        printf("NielRx: %s\n", c->rx);
        if (rc != 0)
            printf("        RspCheck:  %d\n", rc);
    }
    return rc;
}

/* nielCmdTest 0x10002574 */
int NielsenCommander_Close(struct NielsenCommander *c)
{
    int rc = c->fd;

    if (c->fd >= 0)
    {
        rc = close(c->fd);
        c->fd = -1;
    }
    return rc;
}

/* nielCmdTest 0x100025bc: 115200 8N1 raw, non-blocking */
int NielsenCommander_Open(struct NielsenCommander *c, const char *dev)
{
    struct termios t;

    NielsenCommander_Close(c);
    c->fd = open(dev, O_RDWR);
    if (c->fd < 0)
        return -1;
    tcflush(c->fd, TCIOFLUSH);
    if (tcgetattr(c->fd, &t) != 0)
        return -1;
    cfmakeraw(&t);
    if (cfsetspeed(&t, B115200) != 0)
        return -1;
    t.c_cflag &= ~(PARENB | CSTOPB | CSIZE | CRTSCTS);
    t.c_cflag |= CS8 | CREAD | CLOCAL;
    if (tcsetattr(c->fd, TCSANOW, &t) != 0)
        return -1;
    return fcntl(c->fd, F_SETFL, O_NONBLOCK) == 0 ? 0 : -1;
}

/* nielCmdTest 0x100026ac (a second copy, the other constructor variant, follows it) */
void NielsenCommander_Init(struct NielsenCommander *c, struct FpgaRegIo *fpga)
{
    c->verbose = false;
    c->rx_wait_us = 20000;
    c->fd = -1;
    c->sid_type = 1;
    c->mode = 3;
    c->fpga = fpga;
    c->sid = 9003;
    c->sid_zc[0] = 'Z';
    c->sid_zc[1] = 'C';
    c->n_dsps = 3;
}

/* nielCmdTest 0x10002734: "-si T,N,ZZ" */
void NielsenCommander_SetSidInfo(struct NielsenCommander *c, const char *info)
{
    std::string s(info);
    std::string type;
    int p1, p2;

    p1 = s.find(",");
    if (p1 < 0)
    {
        puts("NielsenCommander::SetSidInfo: Bad SID string");
        return;
    }
    type = s.substr(0, p1);
    std::string num;
    p2 = s.find(",", p1 + 1);
    if (p2 < 0)
    {
        puts("NielsenCommander::SetSidInfo: Bad SID string");
        return;
    }
    num = s.substr(p1 + 1, p2 - (p1 + 1));
    std::string zc;
    zc = s.substr(p2 + 1);
    c->sid_type = type.compare("PC") != 0 ? 2 : 1;
    c->sid = strtol(num.c_str(), NULL, 10);
    c->sid_zc[0] = zc[0];
    c->sid_zc[1] = zc[1];
}

/* StartCmd/EndCmd, inline when inl (a constant) is set: gcc 4.2 inlined them into
 * NielsenManager_Run but called them in main's copies of InitDsps/SetTime */
static inline __attribute__((always_inline))
void start_cmd_x(struct NielsenCommander *c, int addr, int cmd, int inl)
{
    if (inl)
        start_cmd_i(c, addr, cmd);
    else
        NielsenCommander_StartCmd(c, addr, cmd);
}

static inline __attribute__((always_inline)) void end_cmd_x(struct NielsenCommander *c, int inl)
{
    if (inl)
        end_cmd_i(c);
    else
        NielsenCommander_EndCmd(c);
}

/* assign addresses, SIDs and mode to all DSPs (NielsenCommander::InitDsps, INFERRED;
 * inline in the original, in main and Run) */
static inline __attribute__((always_inline)) int init_dsps_i(struct NielsenCommander *c, int inl)
{
    int i;
    int rc;

    for (i = 0; i < c->n_dsps; i++)
    {
        fpga_set_dsp(c->fpga, i);
        start_cmd_x(c, NIEL_BROADCAST, NIEL_CMD_ASSIGN_ADDRESS, inl);
        add_byte(c, (unsigned char)NIEL_DSP_ADDR(i));
        end_cmd_x(c, inl);
        rc = NielsenCommander_Send(c, 0);
        if (rc != 0)
            return rc;
    }
    for (i = 0; i < c->n_dsps; i++)
    {
        fpga_set_dsp(c->fpga, i);
        start_cmd_x(c, NIEL_DSP_ADDR(i), NIEL_CMD_SET_SID, inl);
        add_byte(c, (unsigned char)c->sid_type);
        add_byte(c, (unsigned short)c->sid >> 8);
        add_byte(c, (unsigned char)c->sid);
        add_byte(c, (unsigned char)c->sid_zc[0]);
        add_byte(c, (unsigned char)c->sid_zc[1]);
        end_cmd_x(c, inl);
        rc = NielsenCommander_Send(c, 1);
        if (rc != 0)
            return rc;
    }
    for (i = 0; i < c->n_dsps; i++)
    {
        fpga_set_dsp(c->fpga, i);
        start_cmd_x(c, NIEL_DSP_ADDR(i), NIEL_CMD_SET_MODE, inl);
        add_byte(c, (unsigned char)c->mode);
        end_cmd_x(c, inl);
        rc = NielsenCommander_Send(c, 1);
        if (rc != 0)
            return rc;
    }
    return 0;
}

/* set the time of DSP 0 (NielsenCommander::SetTime, INFERRED; inline in the original) */
static inline __attribute__((always_inline))
int set_time_i(struct NielsenCommander *c, unsigned int t, int inl)
{
    fpga_set_dsp(c->fpga, 0);
    start_cmd_x(c, NIEL_DSP_ADDR(0), NIEL_CMD_SET_TIME, inl);
    add_byte(c, t >> 24);
    add_byte(c, (t >> 16) & 0xFF);
    add_byte(c, (t >> 8) & 0xFF);
    add_byte(c, t & 0xFF);
    end_cmd_i(c);
    return NielsenCommander_Send(c, 1);
}

/* nielCmdTest 0x10000ec0: main */
int main(int argc, char **argv)
{
    struct FpgaRegIo fpga;
    char *arg;
    const char *p;
    int i, n;
    int n_dsps;
    int started;
    int rc;
    unsigned int t;
    int mode, time, sid_type, sid, dec_sid_type, dec_sid, dec_sid_x;
    int rev[6];

    if (argc < 2)
    {
        usage(argv[0]);
        return -1;
    }
    fpga.base = 0;
    FpgaRegIo_Open(&fpga);
    fpga.verbose = 1;
    {
    struct NielsenCommander cmdr;
    NielsenCommander_Init(&cmdr, &fpga);
    if (NielsenCommander_Open(&cmdr, NIEL_DEV) != 0)
    {
        puts("Open failed");
        return -1;
    }
    cmdr.verbose = 1;
    struct NielsenManager mgr;
    NielsenManager_Init(&mgr, &cmdr);
    n_dsps = 3;
    started = 0;
    mgr.verbose = 1;

    for (i = 1; i < argc; i++)
    {
        arg = argv[i];
        if (strcmp(arg, "-n") == 0)
        {
            cmdr.n_dsps = strtol(argv[++i], NULL, 10);
            n_dsps = cmdr.n_dsps;
        }
        else if (strcmp(arg, "-c") == 0)
        {
            cmdr.tx[0] = '/';
            cmdr.tx_len = 1;
            for (p = argv[++i]; *p != '\0'; p++)
                cmdr.tx[cmdr.tx_len++] = *p;
            end_cmd_i(&cmdr);
            NielsenCommander_Send(&cmdr, 1);
        }
        else if (strcmp(arg, "-1") == 0)
        {
            for (n = 0; n < n_dsps; n++)
            {
                fpga_set_dsp(&fpga, n);
                NielsenCommander_StartCmd(&cmdr, NIEL_BROADCAST, NIEL_CMD_ASSIGN_ADDRESS);
                add_byte(&cmdr, (unsigned char)NIEL_DSP_ADDR(n));
                end_cmd_i(&cmdr);
                NielsenCommander_Send(&cmdr, 0);
            }
            fpga_set_dsp(&fpga, 0);
        }
        else if (strcmp(arg, "-2") == 0)
        {
            for (n = 0; n < n_dsps; n++)
            {
                fpga_set_dsp(&fpga, n);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_SET_SID);
                add_byte(&cmdr, 1);
                add_byte(&cmdr, 9003 >> 8);
                add_byte(&cmdr, 9003 & 0xFF);
                add_byte(&cmdr, 'Z');
                add_byte(&cmdr, 'C');
                NielsenCommander_EndCmd(&cmdr);
                NielsenCommander_Send(&cmdr, 1);
            }
            fpga_set_dsp(&fpga, 0);
        }
        else if (strcmp(arg, "-3") == 0)
        {
            for (n = 0; n < n_dsps; n++)
            {
                fpga_set_dsp(&fpga, n);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_SET_MODE);
                add_byte(&cmdr, 3);
                NielsenCommander_EndCmd(&cmdr);
                NielsenCommander_Send(&cmdr, 1);
            }
            fpga_set_dsp(&fpga, 0);
        }
        else if (strcmp(arg, "-4") == 0)
        {
            t = NIEL_TEST_TIME;
            fpga_set_dsp(&fpga, 0);
            NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(0), NIEL_CMD_SET_TIME);
            add_byte(&cmdr, t >> 24);
            add_byte(&cmdr, (t >> 16) & 0xFF);
            add_byte(&cmdr, (t >> 8) & 0xFF);
            add_byte(&cmdr, t & 0xFF);
            NielsenCommander_EndCmd(&cmdr);
            NielsenCommander_Send(&cmdr, 1);
            fpga_set_dsp(&fpga, 0);
        }
        else if (strcmp(arg, "-si") == 0)
            NielsenCommander_SetSidInfo(&cmdr, argv[++i]);
        else if (strcmp(arg, "-i") == 0)
        {
            rc = init_dsps_i(&cmdr, 0);
            printf("InitDsps returned %d\n", rc);
            rc = set_time_i(&cmdr, NIEL_TEST_TIME, 0);
            printf("SetTime returned %d\n", rc);
        }
        else if (strcmp(arg, "-s") == 0)
        {
            for (n = 0; n < n_dsps; n++)
            {
                fpga_set_dsp(&fpga, n);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_GET_ENCODE_MODE);
                end_cmd_i(&cmdr);
                if (NielsenCommander_Send(&cmdr, 1) < 0)
                    printf("TrGetEncodeMode returned %d\n", -1);
                else
                    sscanf(cmdr.rx + cmdr.rx_pos + 2, "%02X", &mode);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_GET_TIME);
                NielsenCommander_EndCmd(&cmdr);
                if (NielsenCommander_Send(&cmdr, 1) < 0)
                    printf("TrGetTime returned %d\n", -1);
                else
                    sscanf(cmdr.rx + cmdr.rx_pos + 2, "%08X", &time);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_GET_SID);
                NielsenCommander_EndCmd(&cmdr);
                if (NielsenCommander_Send(&cmdr, 1) < 0)
                    printf("TrGetSid returned %d\n", -1);
                else
                    sscanf(cmdr.rx + cmdr.rx_pos + 2, "%02X%04X", &sid_type, &sid);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_GET_DEC_SID);
                NielsenCommander_EndCmd(&cmdr);
                if (NielsenCommander_Send(&cmdr, 1) < 0)
                    printf("TrGetSid returned %d\n", -1);   /* sic: same text */
                else
                    sscanf(cmdr.rx + cmdr.rx_pos + 2, "%02X%04X%02X", &dec_sid_type, &dec_sid,
                           &dec_sid_x);
                NielsenCommander_StartCmd(&cmdr, NIEL_DSP_ADDR(n), NIEL_CMD_GET_REVISION);
                end_cmd_i(&cmdr);
                if (NielsenCommander_Send(&cmdr, 1) < 0)
                    printf("TrGetRevisionInfo returned %d\n", -1);
                else
                    sscanf(cmdr.rx + cmdr.rx_pos + 2, "%02X%02X%02X%02X%02X%02X", &rev[0],
                           &rev[1], &rev[2], &rev[3], &rev[4], &rev[5]);
                /* values of a failed request are left over from before */
                printf("mode=%d, time=%08X,SID=%d/%d, decSID=%d/%d(%d), rev=%d.%d/%d.%d/%d.%d\n",
                       mode, time, sid, sid_type, dec_sid, dec_sid_type, dec_sid_x,
                       rev[0], rev[1], rev[2], rev[3], rev[4], rev[5]);
            }
            fpga_set_dsp(&fpga, 0);
        }
        else if (strcmp(arg, "-m") == 0)
        {
            NielsenManager_Start(&mgr);
            started = 1;
        }
        else if (strcmp(arg, "-d") == 0)
            fpga_set_dsp(&fpga, (unsigned short)strtol(argv[++i], NULL, 10));
        else if (strcmp(arg, "-l0") == 0)
        {
            cmdr.verbose = 0;
            fpga.verbose = 0;
        }
        else if (strcmp(arg, "-l1") == 0)
        {
            cmdr.verbose = 1;
            fpga.verbose = 1;
        }
        else if (strcmp(arg, "-w") == 0)
            cmdr.rx_wait_us = strtol(argv[++i], NULL, 10);
        else
        {
            printf("Bad arg %s\n", arg);
            usage(argv[0]);
        }
    }

    if (started)
    {
        for (t = NIEL_TEST_TIME; ; t++)
        {
            sleep(1);
            NielsenManager_SetTime(&mgr, t, 0);
        }
    }
    NielsenCommander_Close(&cmdr);
    }
    return 0;
}

/* nielCmdTest 0x10003214: new time t; wake the thread to send it when it waits and t
 * jumped by more than 30 minutes or set_interval passed since the last setting */
void NielsenManager_SetTime(struct NielsenManager *m, int t, int force)
{
    pthread_mutex_lock(&m->lock);
    m->time = t;
    if (m->waiting
        && (force || t - m->last_set_time >= m->set_interval
            || t - m->last_time > 1800 || t - m->last_time < -1800))
    {
        m->wake = true;
        pthread_cond_signal(&m->cond);
    }
    pthread_mutex_unlock(&m->lock);
    m->last_time = t;
}

static void *NielsenManager_ThreadEntry(void *arg);

/* nielCmdTest 0x100032cc */
int NielsenManager_Start(struct NielsenManager *m)
{
    m->run = true;
    return pthread_create(&m->thread, NULL, NielsenManager_ThreadEntry, m);
}

/* nielCmdTest 0x10003308 (0x10003378 is the other constructor variant, identical) */
void NielsenManager_Init(struct NielsenManager *m, struct NielsenCommander *cmdr)
{
    m->need_init = true;
    m->set_interval = 60;
    m->waiting = false;
    m->cmdr = cmdr;
    m->last_time = 0;
    m->wake = false;
    m->verbose = false;
    m->init_done = false;
    pthread_mutex_init(&m->lock, NULL);
    pthread_cond_init(&m->cond, NULL);
}

/* nielCmdTest 0x100033e8: the manager thread */
void NielsenManager_Run(struct NielsenManager *m)
{
    int t;

    for (;;)
    {
        if (!m->run)
            pthread_exit(NULL);
        if (m->need_init)
        {
            if (init_dsps_i(m->cmdr, 1) != 0)
            {
                puts("Nielsen init failed");
                sleep(10);
                continue;
            }
            if (m->verbose)
                puts("Nielsen init OK");
            m->need_init = false;
            m->init_done = true;
        }
        pthread_mutex_lock(&m->lock);
        m->waiting = true;
        pthread_cond_wait(&m->cond, &m->lock);
        m->waiting = false;
        t = m->time;
        pthread_mutex_unlock(&m->lock);
        if (!m->need_init)
        {
            if (set_time_i(m->cmdr, t, 1) != 0)
            {
                if (m->verbose)
                    puts("Nielsen set time failed");
            }
            else
            {
                if (m->verbose)
                    puts("Nielsen set time OK");
                m->last_set_time = t;
            }
        }
    }
}

/* nielCmdTest 0x10003c50 */
static void *NielsenManager_ThreadEntry(void *arg)
{
    NielsenManager_Run((struct NielsenManager *)arg);
    return NULL;
}

/*
 * C runtime of the original (crtbegin/crtend, libc_nonshared), not reconstructed. The
 * original is stripped; the names below are for tools/exec_callcmp.py, which takes the
 * names of a stripped original's functions from address comments.
 */
#if 0
/* nielCmdTest 0x10000ce4 */
__do_global_dtors_aux()
/* nielCmdTest 0x10000d60 */
call___do_global_dtors_aux()
/* nielCmdTest 0x10000d7c */
frame_dummy()
/* nielCmdTest 0x10000dc4 */
call_frame_dummy()
/* nielCmdTest 0x10003c74 */
__libc_csu_fini()
/* nielCmdTest 0x10003c84 */
__libc_csu_init()
/* nielCmdTest 0x10003f1c */
__do_global_ctors_aux()
/* nielCmdTest 0x10003f6c */
call___do_global_ctors_aux()
#endif

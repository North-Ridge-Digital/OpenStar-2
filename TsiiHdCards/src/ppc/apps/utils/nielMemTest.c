/*
 * nielMemTest.c - serial terminal to the Nielsen DSPs of the decoder board,
 * driving their memory test: the DSP runs /twc/nielsen/AdspMemTest.bin (booted by
 * ti_uart_loader) and nielMemTest talks to it over /dev/ttyS1, which the FPGA muxes to
 * one of three DSPs.
 *
 *   nielMemTest [-g] [-t minutes] [device]
 *     device      serial port (default /dev/ttyS1); 230400 8N1, no flow control
 *     -g          start the test at once
 *     -t minutes  duration per DSP, sent as "go <n>\r" (default -1 = continuous)
 * The usage text calls it "neilMemTest" (sic) and omits -t's argument.
 *
 * It copies DSP output to stdout and keyboard input to the DSP. CTRL+T opens a menu:
 *   1 line status   2 DSP instance (1..3)   3 LED simulation (n/e/s)
 *   4 start test (1..9 minutes, c = continuous)   5 stop   8 exit   9 leave menu
 * A test runs DSP 0, 1, 2 in turn: "go <n>\r" to start, "stop\r" to stop. The DSP output
 * is searched for "ERROR at address " (failure: stop, LED error pattern) and
 * "Stopping tests." (this DSP passed: next DSP, after the last one the success pattern).
 * The patterns may be split over reads.
 *
 * Status LED (FPGA register 0x09 bit 0x10; mux_loop sets it every ~1 ms from the time):
 *   simulation 'e' (failure): 2 s of DSP-number blinks every 10 s, else 4 Hz
 *   simulation 's' (passed):  "breathing" software PWM, 2 s period
 *   testing, DSP output in the last 30 s: (dsp+1) 15 ms flashes every 2 s
 *   testing, silent for 30 s: as failure, but blinking at 8 Hz
 *   not testing: off
 * DSP select: FPGA register 0x0A (the register ti_uart_loader -n writes).
 *
 * Reconstructed from /twc/utils/nielMemTest (decoder and encoder copies byte-identical;
 * 20639 bytes, sha256 95a18e897954...). The original (C++, gcc 4.2) keeps its .symtab:
 * all function and global names are the original's. Compiled as C++ like the original
 * (see utils.mk); the FPGA register functions and FpgaRegIo are fpga_mem.h. Its terminal code follows an older serial terminal program (curr_state
 * holds settings that cannot be changed here: baud, data bits, parity, stop bits, flow
 * control, echo).
 *
 * Devices: the serial port (termios), stdin, /dev/mem (FPGA registers).
 * Caller: /twc/davinci/bootNielMemTest ("nielMemTest -g -t $TSTORM_DEC_NIEL_MEMTEST",
 * after ti_uart_loader -n 3), run by /twc/run when TSTORM_DEC_NIEL_MEMTEST is set.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <sys/select.h>

#include "fpga_mem.h"

#define CTRL_T              0x14
#define FPGA_REG_LED        0x09
#define FPGA_LED_NIELSEN    0x10
#define FPGA_REG_DSP_SEL    0x0A
#define STDIN_FD            0

/* serial settings ("curr_state" of the original, 12 bytes) */
struct line_state
{
    int baud;
    char databits;      /* '7', '8' */
    char parity;        /* 'n', 'e', 'o' */
    char stopbits;      /* '1', '2' */
    char flow;          /* 'n', 's', 'h' */
    char echo;          /* 'n', 'l', 'r' */
};

int led;                /* .sbss */
int pf;
const char *device;
int crnl_mapping;       /* set, never read */
char simulation;
int dsp;
int duration;
int go;
static int in_escape;   /* .bss */
static int help_state;
struct termios sots;
struct line_state curr_state;
struct termios pots;

char leaving[] = "\n\nLeaving menu\n\n";    /* .data */
char err[] = "\nInvalid option\n";

void mux_loop(int fd);
int set_led(int on);
void cook_buf(int fd, char *buf, int num);

/* nielMemTest 0x10000a20 */
void init_stdin(struct termios *t)
{
    t->c_iflag &= ~(IGNBRK | BRKINT);
    t->c_iflag |= IGNBRK;
    t->c_lflag &= ~(ICANON | ISIG);
    /* INFERRED: meant as c_cc[VMIN] = 1, c_cc[VTIME] = 0 with x86 numbering; on powerpc
     * c_cc[6] and c_cc[8] are VEOL and VEOL2 (init_comm uses VMIN/VTIME) */
    t->c_cc[6] = 1;
    t->c_cc[8] = 0;
    if (curr_state.echo == 'l')
        t->c_lflag |= ECHO | ECHONL | ECHOCTL;
    else
        t->c_lflag &= ~(ECHO | ECHONL | ECHOCTL);
}

/* nielMemTest 0x10000a78 */
void cleanup_termios(int sig)
{
    (void)sig;
    tcflush(pf, TCIFLUSH);
    tcsetattr(pf, TCSANOW, &pots);
    tcsetattr(STDIN_FD, TCSANOW, &sots);
    exit(0);
}

/* nielMemTest 0x10000ac8 */
void usage(const char *msg)
{
    fprintf(stderr, "%s\n", msg);
    fprintf(stderr, "Usage: neilMemTest [device] [options]\n\n"
            "\tdevice\t\tSpecifies which serial port device to use, on most systems this "
            "will be /dev/ttyS0 or /dev/ttyS1\n\n"
            "\t[options]\n\n"
            "\t-g Run the memory test.\n"
            "\t-t Duration, in minutes for each DSP.\n\n");
    exit(1);
}

/* nielMemTest 0x10000b10 */
int init_comm(void)
{
    struct termios t;

    tcgetattr(pf, &t);
    t.c_iflag = 0;
    t.c_oflag = 0;
    t.c_cflag = 0;
    t.c_lflag = 0;
    switch (curr_state.baud)
    {
    case 300:    t.c_cflag = B300;    break;
    case 1200:   t.c_cflag = B1200;   break;
    case 2400:   t.c_cflag = B2400;   break;
    case 4800:   t.c_cflag = B4800;   break;
    case 9600:   t.c_cflag = B9600;   break;
    case 19200:  t.c_cflag = B19200;  break;
    case 38400:  t.c_cflag = B38400;  break;
    case 57600:  t.c_cflag = B57600;  break;
    case 115200: t.c_cflag = B115200; break;
    case 230400: t.c_cflag = B230400; break;
    default:
        usage("ERROR: Baud rate must be 300, 1200, 2400, 4800, 9600, 19200, 38400, 57600, "
              "115200 or 230400");
    }
    switch (curr_state.databits)
    {
    case '7': t.c_cflag |= CS7; break;
    case '8': t.c_cflag |= CS8; break;
    default:  usage("ERROR: Only 7 or 8 databits are allowed");
    }
    switch (curr_state.stopbits)
    {
    case '1': break;
    case '2': t.c_cflag |= CSTOPB; break;
    default:  usage("ERROR: Stop bit must contain a value of 1 or 2");
    }
    switch (curr_state.flow)
    {
    case 'n': break;
    case 's': t.c_iflag |= IXON | IXOFF | IXANY; break;
    case 'h': t.c_cflag |= CRTSCTS; break;
    default:
        usage("ERROR: Flow control must be either h for hardware, s for software or n for none");
    }
    t.c_cflag |= CREAD | CLOCAL;
    switch (curr_state.parity)
    {
    case 'n': break;
    case 'o': t.c_iflag |= INPCK; t.c_cflag |= PARENB | PARODD; break;
    case 'e': t.c_iflag |= INPCK; t.c_cflag |= PARENB; break;
    default:  usage("Error: Parity must be set to n (none), e (even) or o (odd)");
    }
    switch (curr_state.echo)
    {
    case 'n': break;
    case 'r': t.c_lflag |= ECHO | ECHONL | ECHOCTL; break;
    case 'l': break;
    default:  usage("Error: Echo type must be l (local), r (remote) or n (none)");
    }
    crnl_mapping = 1;
    t.c_cc[VMIN] = 1;
    t.c_oflag = OPOST | ONLCR;
    t.c_cflag |= HUPCL;
    t.c_cc[VTIME] = 0;
    t.c_iflag |= ICRNL;
    return tcsetattr(pf, TCSANOW, &t);
}

/* nielMemTest 0x10000e24 */
void display_state(void)
{
    fprintf(stderr,
            "\n*******************************Line Status*************************************\n"
            "%s\tDSP %d\t%d bps %c%c%c\n"
            "*******************************************************************************\n\n",
            device, dsp + 1, curr_state.baud, curr_state.databits, curr_state.parity,
            curr_state.stopbits);
}

/* nielMemTest 0x10000e80: route the serial port to DSP n (0..2) */
int set_dsp_instance(int n)
{
    volatile void *regs;

    if (n == dsp)
        return 1;
    regs = FpagRegIo_Map();
    if (regs == NULL)
        return 0;
    FPGA_REG(regs, FPGA_REG_DSP_SEL) = n;
    FpagRegIo_UnMap();
    dsp = n;
    return 1;
}

/* nielMemTest 0x10000ee8: main */
int main(int argc, char **argv)
{
    struct termios t;
    struct termios st;
    struct sigaction sa;
    int c;

    curr_state.baud = 230400;
    device = "/dev/ttyS1";
    go = 0;
    dsp = -1;
    curr_state.echo = 'n';
    duration = -1;
    curr_state.stopbits = '1';
    curr_state.databits = '8';
    curr_state.flow = 'n';
    curr_state.parity = 'n';

    while ((c = getopt(argc, argv, "gt:")) > 0)
    {
        switch (c)
        {
        case 'g':
            go = 1;
            break;
        case 't':
            duration = strtol(optarg, NULL, 10);
            break;
        default:
            usage("Unknown option");
        }
    }
    if (optind < argc)
    {
        device = argv[optind++];
        if (optind < argc)
            usage("Too many command arguments");
    }

    pf = open(device, O_RDWR);
    if (pf < 0)
        usage("Cannot open device");
    tcgetattr(pf, &t);
    tcgetattr(pf, &t);          /* sic: twice */
    memcpy(&pots, &t, sizeof(pots));
    init_comm();
    set_dsp_instance(0);
    fprintf(stderr, "Press CTRL+T for menu options");
    display_state();

    tcgetattr(STDIN_FD, &st);
    memcpy(&sots, &st, sizeof(sots));
    init_stdin(&st);
    tcsetattr(STDIN_FD, TCSANOW, &st);

    sa.sa_handler = cleanup_termios;    /* sic: sa_mask and sa_flags left uninitialised */
    sigaction(SIGHUP, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGPIPE, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    mux_loop(pf);
    cleanup_termios(0);
    return 0;
}

/* nielMemTest 0x100011b8: the Nielsen status LED (led starts as 0 = off) */
int set_led(int on)
{
    volatile void *regs;

    if (on == led)
        return 1;
    regs = FpagRegIo_Map();
    if (regs == NULL)
        return 0;
    if (on)
        FPGA_REG(regs, FPGA_REG_LED) |= FPGA_LED_NIELSEN;
    else
        FPGA_REG(regs, FPGA_REG_LED) &= ~FPGA_LED_NIELSEN;
    FpagRegIo_UnMap();
    led = on;
    return 1;
}

/* nielMemTest 0x1000123c: select DSP n and start its test */
static void start_test(int fd, int n)
{
    char cmd[20];
    int len;

    sleep(1);
    set_dsp_instance(n);
    display_state();
    sleep(1);
    len = sprintf(cmd, "go %d\r", duration);
    write(fd, cmd, len);
    write(1, cmd, len);
    write(1, "\n", 1);
}

/* look for the next piece of *pattern in buf (the patterns may be split over reads):
 * the first position where buf continues it advances *pattern past the matched part */
static inline __attribute__((always_inline))
void match_pattern(const char **pattern, const char *buf, int n)
{
    int len = strlen(*pattern);
    int cmp;
    int i;

    for (i = 0; i < n; i++)
    {
        cmp = len <= n - i ? len : n - i;
        if (strncmp(&buf[i], *pattern, cmp) == 0)
        {
            *pattern += cmp;
            break;
        }
    }
}

/* nielMemTest 0x100012e8 */
void mux_loop(int fd)
{
    struct timespec ts;
    struct timeval tv = { 0, 1000 };
    fd_set ready;
    char buf[1024];
    const char *err_pat = "ERROR at address ";
    const char *stop_pat = "Stopping tests.";
    unsigned int now;
    unsigned int last_rx = 0;
    int testing = 0;
    int done = 0;
    int n;
    int t;
    int level;
    int on;

    set_led(0);
    do
    {
        clock_gettime(CLOCK_REALTIME, &ts);
        now = ts.tv_nsec / 1000000 + 1000 * ts.tv_sec;
        FD_ZERO(&ready);
        FD_SET(STDIN_FD, &ready);
        FD_SET(fd, &ready);
        select(fd + 1, &ready, NULL, NULL, &tv);

        if (FD_ISSET(fd, &ready))
        {
            n = read(fd, buf, sizeof(buf));
            if (n <= 0)
                done = 1;
            else
            {
                write(1, buf, n);
                match_pattern(&err_pat, buf, n);
                if (*err_pat == '\0')
                {
                    simulation = 'e';
                    go = 0;
                    strcpy(buf, "\r\nMemory Test Failed!\r\n\n");
                    write(1, buf, strlen(buf));
                    err_pat = "ERROR at address ";
                    testing = 0;
                }
                match_pattern(&stop_pat, buf, n);
                if (*stop_pat == '\0')
                {
                    simulation = 's';
                    if (!testing || dsp > 1)
                    {
                        go = 0;
                        strcpy(buf, "\r\nMemory Test Passed.\r\n\n");
                        testing = 0;
                        write(1, buf, strlen(buf));
                    }
                    else
                    {
                        simulation = 'n';
                        start_test(fd, dsp + 1);
                    }
                    stop_pat = "Stopping tests.";
                }
            }
            last_rx = now;
        }

        if (go && !testing)
        {
            strcpy(buf, "\rStarting Nielsen DSP Memory Test.\r\n\n");
            write(1, buf, strlen(buf));
            start_test(fd, 0);
            testing = 1;
        }
        if (!go && testing)
        {
            n = sprintf(buf, "stop\r");
            write(fd, buf, n);
            testing = 0;
        }

        if (FD_ISSET(STDIN_FD, &ready))
        {
            n = read(STDIN_FD, buf, sizeof(buf));
            if (n <= 0)
                done = 1;
            else
                cook_buf(fd, buf, n);
        }

        if (simulation == 'e')
        {
            t = now % 10000;
            if (t >= 2000)
            {
                set_led(now % 250 < 125);
                continue;
            }
            goto dsp_blinks;
        }
        if (simulation == 's')
        {
            t = now % 2000;
            if (t < 1000)
                level = t / 100;
            else
                level = (2000 - t) / 100;
            set_led(t % 10 > level);
            continue;
        }
        on = 0;
        if (!testing)
            goto led;
        if (now <= last_rx + 30000)
        {
            t = now % 2000;
            if (t < 300 * (dsp + 1))
                on = t % 300 < 15;
            goto led;
        }
        t = now % 10000;
        if (t >= 2000)
        {
            set_led(now % 125 < 63);
            continue;
        }
dsp_blinks:
        if (t <= 1000)
            continue;
        t = now % 1000;
        on = 0;
        if (t < 300 * (dsp + 1))
            on = t % 300 < 15;
led:
        set_led(on);
    } while (!done);
    set_led(0);
}

/* nielMemTest 0x100019ec */
static void reset_state(void)
{
    help_state = 0;
    in_escape = 0;
    write(1, leaving, strlen(leaving));
}

/* nielMemTest 0x10001a44: one key of the CTRL+T menu */
static void parse_help_state(int fd, char c)
{
    switch (help_state)
    {
    case 0:
        help_state = c - '0';
        switch (c)
        {
        case '1':
            display_state();
            break;
        case '2':
        {
            char menu[] = "\n*** Set DSP Instance ****\n 1 - DSP 1\n 2 - DSP 2\n 3 - DSP 3\n"
                          "*************************\nCommand: ";
            write(1, menu, strlen(menu));
            return;
        }
        case '3':
        {
            char menu[] = "\n** Set Simulation Mode **\n n - No Simulation\n e - Error Simulation\n"
                          " s - Success Simulation\n*************************\nCommand: ";
            write(1, menu, strlen(menu));
            return;
        }
        case '4':
        {
            char menu[] = "\n*** Start Memory Test ***\n 1 - 1 minute test\n 5 - 5 minute test\n"
                          " c - Continuous test\n*************************\nCommand: ";
            write(1, menu, strlen(menu));
            return;
        }
        case '5':
            go = 0;
            break;
        case '8':
            write(1, "\n", 1);
            set_led(0);
            cleanup_termios(0);
            /* fall through (not reached) */
        case '9':
            break;
        default:
            /* sic: help_state keeps c - '0' and the menu stays open */
            write(fd, &c, 1);
            return;
        }
        break;
    case 2:
        if ((unsigned char)(c - '1') > 2)
            goto invalid;
        set_dsp_instance(c - '1');
        display_state();
        break;
    case 3:
        if (c != 'e' && c != 'n' && c != 's')
            goto invalid;
        simulation = c;
        break;
    case 4:
        if (c >= '1' && c <= '9')
            duration = c - '0';
        else if (c == 'c')
            duration = -1;
        else
            goto invalid;
        go = 1;
        break;
    default:
        break;
    }
    reset_state();
    return;

invalid:
    write(1, err, strlen(err));
    reset_state();
}

/* nielMemTest 0x10001cbc: keyboard input -> serial port, CTRL+T -> menu */
void cook_buf(int fd, char *buf, int num)
{
    int current;

    if (in_escape)
    {
        num--;
        parse_help_state(fd, *buf++);
    }
    while (num > 0)
    {
        for (current = 0; current < num && buf[current] != CTRL_T; current++)
            ;
        if (current)
            write(fd, buf, current);
        if (current < num)
        {
            if (help_state == 0)
            {
                char menu[] = "**********Menu***********\n"
                              "1. Display Current Line Status\n"
                              "2. Set DSP instance\n"
                              "3. Set Simulation mode\n"
                              "4. Start Memory Test\n"
                              "5. Stop Memory Test\n"
                              "6. \n"
                              "7. \n"
                              "8. Exit\n"
                              "9. Leave Menu\n"
                              "*************************\n";
                write(1, menu, strlen(menu));
            }
            current++;
            if (current >= num)
            {
                in_escape = 1;
                return;
            }
            parse_help_state(fd, buf[current++]);
        }
        num -= current;
        buf += current;
    }
}

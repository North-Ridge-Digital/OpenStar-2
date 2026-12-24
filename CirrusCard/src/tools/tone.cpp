/*
 * tone - play an endless 1 kHz test tone on the card's audio output (OSS emulation).
 * Reconstruction of /twc/tone.arm (Cirrus i2Jr card, DM8148).
 *
 * Started in the background by /twc/factory_test.
 * 1. GPIO bank 0 (0x48032000): set bit 18 (GPIO_SETDATAOUT 0x194) and make it an output
 *    (GPIO_OE 0x134 bit cleared). INFERRED: GPIO0[18] is the audio/relay enable that
 *    bypass.arm also drives (bits 18/19).
 * 2. /dev/mixer: MIXER_WRITE(SOUND_MIXER_VOLUME) = 99.
 * 3. /dev/dsp: AFMT_S32_LE (0x1000), stereo, 48000 Hz.
 * 4. 4800 32-bit samples (2400 stereo frames = 50 ms): sin(n * 0.1308996939) with n = i/2,
 *    i.e. 2*pi/48 per frame = 1 kHz at 48 kHz, amplitude 0x7FFFFFFF / 10 (-20 dBFS); written
 *    forever until write() returns something other than 19200.
 * No <iostream> (no ios_base::Init in the original). Always returns -1.
 */
#include <stdio.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/soundcard.h>

#ifndef AFMT_S32_LE
#define AFMT_S32_LE 0x00001000      /* OSS 4 value; absent from the 2009q1 sysroot headers */
#endif

#define GPIO0_PHYS        0x48032000
#define GPIO_OE           0x134
#define GPIO_SETDATAOUT   0x194
#define TONE_GPIO_BIT     (1u << 18)
#define TONE_SAMPLES      4800

/* @0x8730 */
int main(int argc, char **argv)
{
    int fd;
    volatile unsigned int *gpio;
    int mixer;
    int dsp;
    int volume, fmt, stereo, speed;
    unsigned int i;
    int samples[TONE_SAMPLES];

    fd = open("/dev/mem", O_RDWR);
    if (fd < 0) {
        perror("open /dev/mem");
        return -1;
    }
    gpio = (volatile unsigned int *)mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, GPIO0_PHYS);
    if (gpio == (volatile unsigned int *)MAP_FAILED) {
        perror("mmap");
        return -1;
    }
    gpio[GPIO_SETDATAOUT / 4] = TONE_GPIO_BIT;
    gpio[GPIO_OE / 4] &= ~TONE_GPIO_BIT;

    mixer = open("/dev/mixer", O_RDWR);
    if (mixer < 0) {
        perror("open /dev/mixer");
        return -1;
    }
    volume = 99;
    if (ioctl(mixer, MIXER_WRITE(SOUND_MIXER_VOLUME), &volume) != 0) {   /* 0xC0044D00 */
        perror("ioctl set volume");
        return -1;
    }
    dsp = open("/dev/dsp", O_WRONLY);
    if (dsp < 0) {
        perror("open /dev/dsp");
        return -1;
    }
    fmt = AFMT_S32_LE;                                       /* 4096 */
    if (ioctl(dsp, SNDCTL_DSP_SETFMT, &fmt) != 0) {          /* 0xC0045005 */
        perror("ioctl SETFMT");
        return -1;
    }
    stereo = 1;
    if (ioctl(dsp, SNDCTL_DSP_STEREO, &stereo) != 0) {       /* 0xC0045003 */
        perror("ioctl STEREO");
        return -1;
    }
    speed = 48000;
    if (ioctl(dsp, SNDCTL_DSP_SPEED, &speed) != 0) {         /* 0xC0045002 */
        perror("ioctl SPEED");
        return -1;
    }
    puts("Entering loop");
    for (i = 0; i < TONE_SAMPLES; i++)
        samples[i] = (int)(sin((double)(i / 2) * 0.1308996939) * 2147483647.0 / 10.0);
    while (write(dsp, samples, sizeof(samples)) == sizeof(samples))
        fflush(stdout);
    perror("write sound");
    return -1;
}

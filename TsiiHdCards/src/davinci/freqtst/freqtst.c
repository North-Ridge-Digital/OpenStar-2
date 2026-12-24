/*
 * freqtst.c - drive DM6467 PWM0 with a fixed period / first-phase duration (bench test tool).
 *
 * Reconstructed from dsp.ramdisk.uImage(decoder):/twc/freqtst (4968 B, stripped, no DWARF).
 * Built in /home/todd/sv/he/branches/6.14.0/I2HD/decoder/freqtst with an XDC package
 * (freqtst_config, target gnu.targets.MVArm9, platform ti.platforms.evmDM6467) and
 * MontaVista GCC 3.4.3 at -O0.  Names are INFERRED; the logic, the strings, the ioctl numbers and
 * the stack order of the locals (ret, fd, mode, p1d, per) follow the binary.
 *
 * ioctl numbers are those of the TI PSP 1.30 davinci_pwm driver (davinci_pwm.h):
 *   1 PWMIOC_SET_MODE, 2 PWMIOC_SET_PERIOD, 3 PWMIOC_SET_DURATION, 5 PWMIOC_START, 6 PWMIOC_STOP.
 */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define PWMIOC_SET_MODE         1
#define PWMIOC_SET_PERIOD       2
#define PWMIOC_SET_DURATION     3
#define PWMIOC_START            5
#define PWMIOC_STOP             6
#define PWM_CONTINUOUS_MODE     1

int done = 0;   /* .bss 0x10bbc; never set: the loop below runs until the process is killed (INFERRED name) */

/* 0x8578..0x8768 */
int main(int argc, char **argv)
{
	int ret;
	int fd;
	int mode = PWM_CONTINUOUS_MODE;
	unsigned int p1d;
	unsigned int per;

	if (argc != 3) {
		printf("usage: %s p1d per\n", argv[0]);
		return -1;
	}
	p1d = atoi(argv[1]);
	per = atoi(argv[2]);
	if (p1d > per) {
		printf("p1d cannot be larger than per\n");
		printf("usage: %s p1d per\n", argv[0]);
		return -1;
	}
	fd = open("/dev/davinci_pwm0", O_RDWR);
	if (fd == -1) {
		printf("Could not open PWM driver\n");
		return -1;
	}
	printf("Configuring PWM with per = %d, p1d = %d\n", per, p1d);
	ret = ioctl(fd, PWMIOC_SET_MODE, &mode);
	if (ret != 0)
		printf("Could not set continuous mode\n");
	ret = ioctl(fd, PWMIOC_SET_PERIOD, &per);
	if (ret != 0)
		printf("Could not set period\n");
	ret = ioctl(fd, PWMIOC_SET_DURATION, &p1d);
	if (ret != 0)
		printf("Could not set duration\n");
	printf("Type CTRL-C to close driver\n");
	ret = ioctl(fd, PWMIOC_START);
	if (ret != 0)
		printf("Could not start\n");
	while (!done)
		;
	ret = ioctl(fd, PWMIOC_STOP);
	if (ret != 0)
		printf("Could not start\n");   /* sic: same message as for START in the binary */
	close(fd);
	return 0;
}

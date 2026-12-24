/*
 * pwm_test - factory test of the VCXO pull range through the PWM control voltage.
 * Reconstruction of /twc/pwm_test.arm (Cirrus i2Jr card, DM8148).
 *
 * The 27 MHz video clock is a VCXO whose control voltage is a filtered PWM output
 * (/sys/devices/platform/ti81xx_pwm.0/duty_cyc, 0..0x4000; 0x2000 = centre). Its frequency is
 * measured against the 20 MHz reference by sampling two DM timer counters (TCRR, +0x3C):
 *   VCXO counter  0x4804203C (TRM DMTIMER3 at 0x48042000, clocked from the VCXO, 27 MHz nominal;
 *                 the host samples the same TCRR through BAR1 offset 0x4203C for PCR messages)
 *   ref counter   0x4803E03C + id * 0x2000  (timer "id" from /sys/kernel/dmtimer, 20 MHz system
 *                 clock; INFERRED: the driver's id N is the timer at 0x4803E000 + N*0x2000)
 * Over 1 s: error_ppb = 1e9*dVCXO/27e6 - 1e9*dRef/20e6 (ns per second = ppb), printed /1000.
 * Steps duty 0, 0x800 ... 0x3800, 0x3FFE (9 steps, 300 ms each) and measures at duty 0 (low),
 * 0x2000 (mid) and 0x3FFE (up). Pass: |mid| <= 30 ppm, low < mid - 100 ppm, up > mid + 100 ppm.
 * Leaves duty at 0x2000. Exit 0 pass, -1 fail (factory_test flashes LED pattern 4).
 * Timer sysfs interface (kernel timer.ko): /sys/kernel/dmtimer/{request,release,id},
 * /sys/kernel/dmtimer.N/{clksrcN,counterN}.
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>

#define PWM_DUTY_FILE    "/sys/devices/platform/ti81xx_pwm.0/duty_cyc"
#define VCXO_TIMER_PHYS  0x48042000      /* mmap offset 1208229888 */
#define TIMER_TCRR       0x3C
#define VCXO_HZ          27000000ULL     /* 0x19BFCC0 */
#define REF_HZ           20000000ULL     /* 0x1312D00 */

static void *timer_map;                  /* 0x11188 - last mapping (first one leaks) */
static int mem_fd;                       /* 0x1118C */
static int timer_id;                     /* 0x11190 - dmtimer id of the reference timer */
static volatile unsigned int *vcxo_count;/* 0x11194 */
static volatile unsigned int *ref_count; /* 0x11198 */

/* @0x873C */
void timer_release(void)
{
    FILE *fp;

    /* defect: only the last of the two mappings is unmapped, with 0x1000 instead of getpagesize() */
    if (munmap(timer_map, 0x1000) == -1)
        puts("Unmap failed");
    close(mem_fd);
    fp = fopen("/sys/kernel/dmtimer/id", "w");
    if (fp != NULL) {
        fprintf(fp, "%d", timer_id);
        fclose(fp);
    }
    fp = fopen("/sys/kernel/dmtimer/release", "w");
    if (fp != NULL) {
        fprintf(fp, "%d", 0);
        fclose(fp);
    }
}

/* @0x87DC */
static int measure_ppb(void)
{
    unsigned int vcxo0 = *vcxo_count;
    unsigned int ref0 = *ref_count;

    usleep(1000000);
    return 1000000000LL * (*vcxo_count - vcxo0) / VCXO_HZ
         - 1000000000LL * (*ref_count - ref0) / REF_HZ;
}

/* @0x8858 */
void timer_setup(void)
{
    struct stat st;
    FILE *fp;
    char path[50];
    unsigned int hz;
    size_t page;
    unsigned int ref_addr;

    /* select timer 3 (the VCXO time-stamp timer that /twc/run requests) */
    if (stat("/sys/kernel/dmtimer.3", &st) == 0)
        fp = fopen("/sys/kernel/dmtimer/id", "w");
    else
        fp = fopen("/sys/kernel/dmtimer/request", "w");
    if (fp != NULL) {
        fprintf(fp, "%d", 3);
        fclose(fp);
    }
    fp = fopen("/sys/kernel/dmtimer/id", "r");
    if (fp != NULL) {
        fscanf(fp, "%d", &timer_id);
        printf("Setup Timer%d as VCXO timer.\n", timer_id);
        fclose(fp);
    }
    /* request any free timer as the reference */
    fp = fopen("/sys/kernel/dmtimer/request", "w");
    if (fp != NULL) {
        fprintf(fp, "%d", 0);
        fclose(fp);
    }
    fp = fopen("/sys/kernel/dmtimer/id", "r");
    if (fp != NULL) {
        fscanf(fp, "%d", &timer_id);
        printf("Timer%d is setup as the reference.\n", timer_id);
        fclose(fp);
    }
    sprintf(path, "/sys/kernel/dmtimer.%d/clksrc%d", timer_id, timer_id);
    fp = fopen(path, "w");
    if (fp != NULL) {
        fprintf(fp, "%d", 0);           /* clock source 0 = system clock (20 MHz) */
        fclose(fp);
    }
    fp = fopen(path, "r");
    if (fp != NULL) {
        fscanf(fp, "%u", &hz);
        printf("Timer%d is running at %uHz.\n", timer_id, hz);
        fclose(fp);
    }

    timer_map = NULL;
    vcxo_count = NULL;
    ref_count = NULL;
    mem_fd = open("/dev/mem", O_RDONLY | O_SYNC);
    if (mem_fd == -1) {
        puts("Open /dev/mem failed.");
        return;
    }
    page = getpagesize();
    timer_map = mmap(NULL, page, PROT_READ, MAP_SHARED, mem_fd, VCXO_TIMER_PHYS);
    if (timer_map == MAP_FAILED) {
        puts("Map failed.");
        return;
    }
    vcxo_count = (volatile unsigned int *)((char *)timer_map + TIMER_TCRR);
    usleep(10000);
    ref_addr = (timer_id << 13) + 0x4803E03C;      /* timer base 0x4803E000 + id*0x2000, +TCRR */
    timer_map = mmap(NULL, page, PROT_READ, MAP_SHARED, mem_fd, ref_addr & 0xFFFFF000);
    if (timer_map == MAP_FAILED) {
        puts("Map failed.");
        return;
    }
    ref_count = (volatile unsigned int *)((char *)timer_map + (ref_addr & 0xFFF));
    usleep(10000);
}

/* @0x8AFC */
int main(int argc, char **argv)
{
    int duty = 0;
    int low = 0, mid = 0, up = 0;
    int step;
    int result;
    FILE *fp;

    if (argc > 1) {
        printf("usage: pwm_test");
        return 0;
    }
    puts("Testing PWM....");
    timer_setup();
    usleep(1);
    for (step = 0; step <= 8; step++) {
        fp = fopen(PWM_DUTY_FILE, "w");
        if (fp != NULL) {
            if (step == 8)
                duty = 0x3FFE;
            else
                duty = step << 11;
            fprintf(fp, "%d", duty);
            fclose(fp);
        }
        usleep(300000);
        if (step == 0) {
            low = measure_ppb();
            printf("PWM Duty=%d,low=%dppm\n", duty, low / 1000);
        } else if (step == 4) {
            mid = measure_ppb();
            printf("PWM Duty=%d,mid=%dppm\n", duty, mid / 1000);
        } else if (step == 8) {
            up = measure_ppb();
            printf("PWM Duty=%d,up=%dppm\n", duty, up / 1000);
        }
    }
    if (mid > 30000 || mid < -30000) {
        puts("PWM offset failed.");
        result = -1;
    } else if (low - mid < -99999 && up - mid > 99999) {
        puts("PWM Test Passed.");
        result = 0;
    } else {
        puts("PWM pull range failed.");
        result = -1;
    }
    timer_release();
    fp = fopen(PWM_DUTY_FILE, "w");
    if (fp != NULL) {
        fprintf(fp, "%d", 0x2000);
        fclose(fp);
    }
    usleep(300000);
    return result;
}

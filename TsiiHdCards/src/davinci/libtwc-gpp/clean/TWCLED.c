/*
 * TWCLED.c (DaVinci ARM) - board LEDs driven as DM646x GPIOs through ts2_davinci's ioctl.
 * Hand reconstruction of captest 0x146bc..0x1483c (names from captest's symbol table; same code
 * in the encoder GPP apps).  No DSP counterpart, so struct and parameter names are INFERRED.
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "TWCLED.h"
#include "TWCMemory.h"

/* ts2_davinci.ko (src/davinci/ts2_davinci/pcidrv.c): _IOW('P', 2, {gpio, value}) */
#define TWC_PCI_IOC_SET_GPIO    0x40085002

struct twc_gpio_req {
    unsigned int gpio;
    int value;
};

/* 0x146bc..0x14764 (TWCMalloc __LINE__ 18) */
TWCLED_t *TWCLEDCreate(TWCLED_t *in)
{
    TWCLED_t *p = in;

    if (p == NULL) {
        p = TWCMalloc(sizeof(*p), 1, 1, "TWCLED.c", 18);
        if (p == NULL)
            return NULL;
    }
    p->state[0] = p->state[1] = 0;
    p->fd = 0;
    p->freeSelf = (in == NULL);
    p->fd = -1;
    p->fd = open("/dev/twc_pci", O_RDWR);
    if (p->fd < 0)
        perror("open");
    return p;
}

/* 0x14770..0x147f4 */
void TWCLEDSetState(TWCLED_t *p, unsigned int led, int on)
{
    struct twc_gpio_req req;

    if (on)
        p->state[led >> 5] |= 1u << (led & 31);
    else
        p->state[led >> 5] &= ~(1u << (led & 31));
    if (p->fd >= 0) {
        req.gpio = led;
        req.value = on;
        if (ioctl(p->fd, TWC_PCI_IOC_SET_GPIO, &req) < 0)
            perror("ioctl");
    }
}

/* 0x147f8..0x14818 */
void TWCLEDToggle(TWCLED_t *p, unsigned int led)
{
    TWCLEDSetState(p, led, (p->state[led >> 5] & (1u << (led & 31))) == 0);
}

/* 0x14818..0x1483c (TWCFree tail call; the fd is not closed in the original) */
void TWCLEDDestroy(TWCLED_t *p)
{
    if (p->freeSelf)
        TWCFree(p, "TWCLED.c", 63);
}

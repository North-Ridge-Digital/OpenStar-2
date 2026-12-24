/* TWCLED.h - INFERRED layout (TWCMalloc(16) in TWCLEDCreate). */
#ifndef TWCLED_H
#define TWCLED_H
typedef struct TWCLED_s {
    unsigned int state[2];   /* 0x00 one bit per GPIO 0..63 */
    int fd;                  /* 0x08 /dev/twc_pci */
    int freeSelf;            /* 0x0c */
} TWCLED_t;
TWCLED_t *TWCLEDCreate(TWCLED_t *in);
void TWCLEDSetState(TWCLED_t *p, unsigned int led, int on);
void TWCLEDToggle(TWCLED_t *p, unsigned int led);
void TWCLEDDestroy(TWCLED_t *p);
#endif

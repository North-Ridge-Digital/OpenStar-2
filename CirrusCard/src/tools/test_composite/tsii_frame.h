/* TsiiFrame - one host->card frame slot inside the twc_dma buffer.
 *
 * Reconstructed from test_composite.arm (composite_thread::call_in_loop 0xB208), which
 * locates frame N at frame_base + 0xB0000 * N and reads the fields below.  The assert string
 * "index < (0x05FC0000 / sizeof(TsiiFrame))" (0xDC84) fixes sizeof(TsiiFrame) to a value
 * that makes 0x05FC0000 / sizeof == 139 slots; the multiplier 720896 = 0xB0000 (0xB3A8)
 * gives the exact size.  0x05FC0000 is the size of the /dev/twc_dma mapping (pcie_test.arm
 * maps the same length).  The host-side DMA size for FRAME_OPCODE is also 0xB0000
 * (TsiiBusDriver docs/HARDWARE.md).
 *
 * Field names are INFERRED from use; unreferenced ranges are kept as reserved bytes.
 */
#ifndef TSII_FRAME_H
#define TSII_FRAME_H

#include <stdint.h>

#define TSII_VIDEO_BYTES   0xA8C00   /* 720 x 480 YUYV (2 bytes/pixel) = 691200, memcpy size at 0x9E78 */

typedef struct TsiiFrame {
    uint8_t  reserved0[0x10];        /* 0x00: not read by the card code in this binary */
    uint8_t  cc[4];                  /* 0x10: [0] valid, [2] CC byte 1, [3] CC byte 2 (0xAE80) */
    uint8_t  contact[4];             /* 0x14: [0] valid, [1] contact-closure state (0xAE4C) */
    uint8_t  reserved1[8];           /* 0x18 */
    uint32_t audio1_count;           /* 0x20: stereo frames in audio1 (0xB3D4 passes it to write_audio1) */
    uint32_t reserved2;              /* 0x24 */
    uint32_t audio2_count;           /* 0x28: frames in audio2 (write_audio2) */
    uint8_t  reserved3[0x200 - 0x2C];
    uint8_t  video[TSII_VIDEO_BYTES];/* 0x200: 720x480 YUYV picture (display_frame) */
    int32_t  audio1[3460];           /* 0xA8E00 (691712): interleaved 32-bit stereo samples */
    int32_t  audio2[3836];           /* 0xAC410 (705552): 32-bit stereo pairs, only [2*i] used */
} TsiiFrame;                         /* sizeof == 0xB0000 */

typedef char tsii_frame_size_check[(sizeof(TsiiFrame) == 0xB0000) ? 1 : -1];

#endif

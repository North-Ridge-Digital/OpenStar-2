/*
 * twc_dma.h - user-space ABI of /dev/twc_dma (twc_dma.ko, i2Jr "Cirrus" card).
 *
 * Reconstructed from twc_dma.ko (lib/modules/2.6.37, original source file name
 * "dma.c" per its STT_FILE symbol) and from dispatcher.arm, which uses it.
 *
 * Evidence:
 *   twc_dma_ioctl @0x078: cmd 0x40105401 (literal at 0x2FC) starts a transfer,
 *                         cmd 0x5402 (movw at 0x098) waits for it.
 *   0x40105401 = _IOW('T', 1, <16-byte struct>), 0x5402 = _IO('T', 2).
 *   copy_from_user(&xfer, arg, 16) @0x0E4; fields read at +0 (src low), +4 (src high),
 *   +8 (offset), +12 (size).
 *   dispatcher.arm perror strings "ioctl TWC_DMA_START_XFER" / "ioctl TWC_DMA_WAIT"
 *   confirm the two macro names.
 * INFERRED: the struct, field and macro-argument names (the binaries carry only the
 *           numbers and the two ioctl macro names); kept identical to what the
 *           reconstructed dispatcher (src/dispatcher/dispatcher.cpp) uses.
 *
 * Note: 'T' is the tty ioctl magic; 0x5402 is numerically TCSETS. Harmless on this
 * char device, but strace will decode it as a tty ioctl.
 */
#ifndef TWC_DMA_H
#define TWC_DMA_H

#ifdef __KERNEL__
#include <linux/types.h>
#include <linux/ioctl.h>
typedef __u64 twc_u64;
typedef __u32 twc_u32;
#else
#include <stdint.h>
#include <sys/ioctl.h>
typedef uint64_t twc_u64;
typedef uint32_t twc_u32;
#endif

/* One host->card transfer. 16 bytes, little endian. */
struct twc_dma_xfer {
	twc_u64 src;     /* +0  host PCIe bus address; must be 16-byte aligned;
	                  *     (src & 0x7FFFFF) + size must stay inside one 8 MB window */
	twc_u32 offset;  /* +8  byte offset into the card buffer (phys 0xA0440000);
	                  *     offset + size <= TWC_DMA_BUF_SIZE */
	twc_u32 size;    /* +12 bytes; multiple of TWC_DMA_ACNT (0x4000) */
};

#define TWC_DMA_START_XFER	_IOW('T', 1, struct twc_dma_xfer)	/* 0x40105401 */
#define TWC_DMA_WAIT		_IO('T', 2)				/* 0x00005402 */

/* Limits checked by TWC_DMA_START_XFER (twc_dma_ioctl @0x104..0x184). */
#define TWC_DMA_WINDOW_SIZE	0x00800000	/* PCIe outbound window (8 MB) */
#define TWC_DMA_BUF_SIZE	0x05FC0000	/* card buffer, also the mmap length used by dispatcher */
#define TWC_DMA_ACNT		0x4000		/* EDMA A-count; size granularity */

/* Physical address of the card buffer that mmap() of /dev/twc_dma maps (pfn 0xA0440). */
#define TWC_DMA_BUF_PHYS	0xA0440000UL

#endif /* TWC_DMA_H */

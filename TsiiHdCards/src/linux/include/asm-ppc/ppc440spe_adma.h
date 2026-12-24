/*
 * PPC440SPe DMA/XOR (RAID) engines: platform data and register offsets used by the
 * board-side setup in arch/ppc/platforms/4xx/ppc440spe.c.
 *
 * The cards' kernel carries AMCC's ADMA driver (drivers/dma/ppc440spe-adma.c,
 * CONFIG_AMCC_PPC440SPE_ADMA; third-party, identified, not reconstructed). Its
 * headers are not part of the evidence. This file holds only what the platform
 * code needs, with the values of the cards' kernel image (0xc02c81ac
 * ppc440spe_register_raid_devices, data 0xc02a3068..0xc02a337c).
 * File name and all macro names are INFERRED (AMCC 440SPe manual naming).
 */
#ifndef _PPC440SPE_ADMA_H
#define _PPC440SPE_ADMA_H

#include <linux/types.h>
#include <linux/dmaengine.h>

/* Engine IDs = platform device ids (0xc02a306c: 0, 0xc02a31ac: 2) */
#define PPC440SPE_DMA0_ID	0
#define PPC440SPE_DMA1_ID	1
#define PPC440SPE_XOR_ID	2

/*
 * Platform data (0xc02a3198 DMA0, 0xc02a32d8 XOR): hw_id, capability mask set at
 * boot, descriptor pool size (DMA0 0x4000, XOR 0x2000). 12 bytes; the 16-byte
 * stride in .data is the alignment of the following struct platform_device.
 */
struct ppc440spe_adma_platform_data {
	int hw_id;
	dma_cap_mask_t cap_mask;
	size_t pool_size;
};

/* Interrupts (resources at 0xc02a32f0 and 0xc02a3344) */
#define DMA0_CS_FIFO_NEED_SERVICE	20
#define DMA_ERROR			54
#define XOR_INTERRUPT			63

/* Register windows (ioremap arguments, 0xc02c8228..0xc02c8284) */
#define I2O_MMAP_BASE		0x400100000ULL
#define I2O_MMAP_SIZE		0xf4
#define DMA0_MMAP_BASE		0x400100100ULL
#define DMA1_MMAP_BASE		0x400100200ULL
#define DMA_MMAP_SIZE		0x80
#define XOR_MMAP_BASE		0x400200000ULL
#define XOR_MMAP_SIZE		0x224

/* I2O unit (little-endian registers) */
#define I2O_IOPIM		0x54	/* interrupt mask */
#define I2O_IFBAL		0xa4	/* FIFO base address, low */
#define I2O_IFBAH		0xa8	/* FIFO base address, high */
#define I2O_IFSIZ		0xac	/* FIFO sizes */
#define I2O_IFSIZ_VALUE		0x101ff01f
#define I2O_IOPIM_UNMASK	0x00000168

/* DMA0/DMA1 (little-endian registers) */
#define DMA_DSTS		0x10	/* status, write 1 to clear */
#define DMA_FSIZ		0x14	/* FIFO size/threshold (INFERRED) */
#define DMA_CFG			0x7c	/* configuration */
#define DMA_FSIZ_VALUE		0x0d880000
#define DMA_CFG_VALUE		0x000011fe

/* XOR core (big-endian) */
#define XOR_CRSR		0x200	/* command register set */
#define XOR_CRRR		0x204	/* command register reset */
#define XOR_IER			0x214	/* interrupt enable */
#define XOR_CRSR_XASR_BIT	0x80000000
#define XOR_CRSR_64BA_BIT	0x08000000
#define XOR_IER_VALUE		0x00034002

/* I2O base DCRs written after the FIFO setup (DCR numbers and values from the binary) */
#define DCRN_I2O0_IBAL		0x4f
#define DCRN_I2O0_IBAH		0x50
#define I2O0_IBAL_VALUE		0x10a68000
#define I2O0_IBAH_VALUE		0x00000008

/* PCIe port 0 reset state (SDR0 indirect register 0x3a0, bit 0x01000000) */
#define PESDR0_RCSSET		0x3a0
#define PESDRx_RCSSET_RSTGU	0x01000000

/* FIFO buffer: from the 32 KB kmalloc cache (INFERRED: requested size) */
#define DMA_FIFO_BUF_SIZE	0x8000

#endif /* _PPC440SPE_ADMA_H */

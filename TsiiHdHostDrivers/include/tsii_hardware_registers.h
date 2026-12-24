#ifndef _TSII_HARDWARE_REGISTERS_
#define _TSII_HARDWARE_REGISTERS_

// Thunderstorm II Bar Configuration
//
//                       BAR 2
// 02000000  +===========================+ End
//           |           UBOOT           |
//           |	        (256K)           |
// 01FC0000  +===========================+ End
//           |         UBOOT ENV         |
//           |	        (256K)           |
// 01F80000  +===========================+ End
//           |     PERSISTENT CONFIG     |
//           |	        (3.5MB)          |
// 01C00000  +===========================+ End
//           |	       PPC.uImage        |
//           |	         (12MB)          |
// 01000000  +===========================+ End	<-- FLASH BASE ADDRESS
//           |	                         |
//           |	        Not Used         |
//           |	                         |
// 00100000  +========== SPLIT ==========+ End
//           |       I2O Registers       |
//           |          (1 MB)           |
// 00000000  +===========================+ Start
//
//                      BAR 1
// XXXXXXXX  +===========================+
//           |           N/U             |
// XXXXXXXX  +===========================+ Base
// 
//                      BAR 0
// 0AC00000  +===========================+
//           |       Shared Memory       |
//           |   (Board Objects, etc.)   |
//           |           4 MB            |
//           |                           |
//           |           PIL             |
// 0A900000  +===========================+ Start
//           |           N/U             |
// 0A808000  +===========================+ End
//           |           HMC =           |
//           |    Host Message Channel   |
// 0A802000  +===========================+ Start/End
//           |           IMC =           |
//           |  Internal Message Channel |
// 0A801000  +===========================+ Start
//           |           N/U             |
// 0A800000  +===========================+ Base

// ======================================
// BAR Regsister Offsets
// ======================================

// PCIe I2O and Flash Region Offsets (BAR2)
#define HW_UBOOT_REGION_OFFSET            0x00FC0000
#define HW_UBOOT_REGION_LEN               0x00040000

#define HW_UBOOT_ENV_REGION_OFFSET        0x00F80000
#define HW_UBOOT_ENV_REGION_LEN           0x00040000

#define HW_PERSISTENT_CFG_REGION_OFFSET   0x00C00000
#define HW_PERSISTENT_CFG_REGION_LEN      0x00380000

#define HW_PPC_IMAGE_REGION_OFFSET        0x00000000
#define HW_PPC_IMAGE_REGION_LEN           0x00C00000	// 12 MB

// Flash is mapped in BAR2 starting at a 16 MB offset, 16 MB size
#define HW_FLASH_REGION_OFFSET            0x01000000
#define HW_FLASH_REGION_LEN               0x01000000

// I2O Registers are mapped to address offset 0
#define HW_I2O_REGION_OFFSET			0x0
#define HW_I2O_REGION_LEN				0x100000


// ======================================
// Inbound Doorbell Interrupt Definitions
// ======================================

// NOTE: The following Outbell and Inbell interrupt bit mask definitions have
// to EXACTLY match what's used on the PPC side, in  mp4050lpcie's ts2_pcie.c!
#define TEST_HOST_IRQ	(1 << 30)
#define TEST_TARGET_IRQ	(1 << 30)

#define INBELL_MSGQ_INTR         (1 << 30) // Inbound doorbell bit for MSGQ mesg from Host (generally not used)
#define OUTBELL_MSGQ_INTR        (1 << 30) // Outbound doorbell bit for MSGQ mesg from PPC

// This masks off the UNIRQ and PMIRQ bits in the IODB register:
#define OUTBELL_REG_MASK	0x7ffffffe

// ======================================
// I2O doorbell register offsets in BAR2
// ======================================
#define I2O_HOST_IBDB			0x9C	// Host Inbound Doorbell Register
#define I2O_HOST_IBDBCL			0xA0	// Host Inbound Doorbell Clear Register

#define I2O_HOST_IRQ_STATUS		0X30	// Host Interrupt Status
#define I2O_HOST_IRQ_MASK		0x34    // Host Interrupt Mask

#define I2O_HOST_OBDB			0x20	// Host Outbound Doorbell Register
#define I2O_HOST_OBDBCL			0x70	// Host Outbount Doorbell Clear Register - Probably don't need

#define I2O_HOST_IHIQ			0x40	// Host Inbound Queue Port
#define I2O_HOST_IHOQ			0x44	// Host Outboud Queue Port

#define I2O_HOST_IHIPL			0xC0	// 64-bit Host Inbound Queue Port Low Address
#define I2O_HOST_IHIPH			0xC4	// 64-bit Host Inbound Queue Port High Address

#define I2O_HOST_IHOPL			0xC8	// 64-bit Host Outbound Queue Port Low Address
#define I2O_HOST_IHOPH			0xCC	// 64-bit Host Outbound Queue Port High Address

#define I2O_IIFLH				0x60	// I2O Inbound Free List Head Pointer
#define I2O_IIFLT				0x62	// I2O Inbound Free List Tail Pointer
#define I2O_IIPLH				0x64	// I2O Inbound Post List Head Pointer
#define I2O_IIPLT				0x66	// I2O Inbound Post List Tail Pointer
#define I2O_IOFLH				0x68	// I2O Outbound Free List Head Pointer
#define I2O_IOFLT				0x6A	// I2O Outbound Free List Tail Pointer
#define I2O_IOPLH				0x68	// I2O Outbound Post List Head Pointer
#define I2O_IOPLT				0x6A	// I2O Outbound Post List Tail Pointer

// Enable/Disable Inbound Doorbell Irqs:
#define I2O_HOST_IBDB_IRQ_DISABLE	0x02	// Disable General Outbound Doorbell Irq
#define I2O_HOST_IBDB_IRQ_ENABLE	0x00	// Enable General Outbound Doorbell Irq

// =======================================
// Shared Memory register offsets in BAR0
// =======================================
#define TSII_MSGQ_START	0x00020000
#define TSII_MSGQ_LEN	0x00005100	// 68k
#define TSII_DS_MSGQ_LEN 0x00
#define TSII_US_MSGQ_LEN 0x00

// Define the offsets and size of the upstream and downstream message buffers.
// US = upstream
// DS = downstream
#define TSII_MSGQ_ADMIN_START	HW_MSGQ_START
#define TSII_MSGQ_ADMIN_LEN		0x100

// Queue offsets:
#define TSII_MSGQ_DS_START_OFFSET	(0 * sizeof(TsiiMsgqAdmin))
#define TSII_MSGQ_US_START_OFFSET	(1 * sizeof(TsiiMsgqAdmin))

// =============
// Helper Macros
// =============
#define READ_TSII_MSG_LITTLE(addr)			READ_REGISTER_ULONG((PULONG)IO_ADDR(&(tsc0)->bar0, addr))
#define WRITE_TSII_MSG_LITTLE(addr, value)	WRITE_REGISTER_ULONG((PULONG)IO_ADDR(&(tsc0)->bar0, addr), (value))
#define READ_TSII_MSG_BIG(addr)				ntohl(READ_REGISTER_ULONG((PULONG)IO_ADDR(&(tsc0)->bar0, addr)))
#define WRITE_TSII_MSG_BIG(addr, value)		WRITE_REGISTER_ULONG((PULONG)IO_ADDR(&(tsc0)->bar0, addr), htonl(value))
#endif
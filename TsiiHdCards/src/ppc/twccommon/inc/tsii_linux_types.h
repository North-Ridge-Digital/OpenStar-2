/*
 * Windows type names used by the shared host/card headers in common/messages, mapped to
 * Linux kernel types for the PowerPC side.
 *
 * INFERRED: the card build's mapping header is not named in any DWARF file table (a file
 * that only holds #defines leaves no trace there). What is certain: the DWARF of
 * ts2_pcie.ko and ts2_fpga.ko types the members of tsii_msg_structures.h /
 * tsii_user_msg_structure.h as u32/u16/u8, so UINT32/UINT16/BYTE/UCHAR were macros for the
 * kernel typedefs (a typedef would have appeared by name). The line numbers of those
 * declarations match the host SDK copy of the headers, so the same files were used.
 */
#ifndef _TSII_LINUX_TYPES_H_
#define _TSII_LINUX_TYPES_H_

#include <linux/types.h>

#define BYTE          u8
#define UCHAR         u8
#define UINT16        u16
#define UINT32        u32
#define PUCHAR        u8 *
#define LARGE_INTEGER u64

#endif /* _TSII_LINUX_TYPES_H_ */

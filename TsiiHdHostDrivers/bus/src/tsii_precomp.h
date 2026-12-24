/*
 * tsii_precomp.h - common include for every tsii_bus.sys 1.0.9 source file.
 *
 * tsii_bus.sys 1.0.9: the IntelliStar 2 HD host bus driver (x86 KMDF 1.9, checked build, 05/16/2012)
 * for the TSTORM2 decoder card (PCI\VEN_1015&DEV_0001). Written by The 3D Crew, the in-house
 * IntelliStar developer group in Atlanta (original tree c:\twc\he\thunderstorm\v1.1.0\src\driver\
 * tsii_bus_driver_project\sys). Reconstructed from the binary and its PDB; see ../README.md.
 *
 * The original object path (__@@_PchSym_ ... tsii_precomp.obj) shows this file was the
 * precompiled header. INFERRED: its exact contents; the order below is what the sources need.
 */
#ifndef _TSII_PRECOMP_H_
#define _TSII_PRECOMP_H_

extern "C" {
#include <ntddk.h>
#include <wdf.h>
#include <ntstrsafe.h>
#include <stdio.h>      /* sprintf (health time stamps) */
#include <string.h>
}

#include "tsii_types.h"
#include "tsii_ioctl.h"
#include "messages/tsii_msg_structures.h"
#include "tsii_hardware_registers.h"
#include "tsii_guids.h"
#include "tsii_bus_to_ndis_interface.h"

/*
 * Checked-build assertions. The original was built from
 *     c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_bus_driver_project\sys\
 * and its RtlAssert / WdfObjectDereferenceActual calls carry that path and the original line
 * numbers. Each .cpp defines TSII_SOURCE_FILE before including this header; the macros below take
 * the original line explicitly so the reconstruction does not depend on where it is built or on
 * its own line layout. Behaviour is that of the WDK 7600 macros:
 *   PAGED_CODE()             if (KeGetCurrentIrql() > APC_LEVEL) { KdPrint(("EX: Pageable code
 *                            called at IRQL %d\n", KeGetCurrentIrql())); PAGED_ASSERT(FALSE); }
 *                            (FALSE expands before ASSERT stringises it, hence the "0")
 *   ASSERT(e)                RtlAssert(#e, __FILE__, __LINE__, NULL) when e is false
 *   WdfObjectDereference(h)  WdfObjectDereferenceActual(h, NULL, __LINE__, __FILE__)
 */
#define TSII_ORIGINAL_SOURCE_DIR \
    "c:\\twc\\he\\thunderstorm\\v1.1.0\\src\\driver\\tsii_bus_driver_project\\sys\\"

#define TSII_PAGED_CODE(line) \
    { if (KeGetCurrentIrql() > APC_LEVEL) { \
          KdPrint(("EX: Pageable code called at IRQL %d\n", KeGetCurrentIrql())); \
          RtlAssert("0", TSII_SOURCE_FILE, line, NULL); } }

#define TSII_ASSERT(exp, line) \
    ((!(exp)) ? (RtlAssert(#exp, TSII_SOURCE_FILE, line, NULL), FALSE) : TRUE)

#define TSII_OBJECT_DEREFERENCE(h, line) \
    WdfObjectDereferenceActual((h), NULL, line, TSII_SOURCE_FILE)

/* TsiiMsgHeader.signature 0x13377331 as the PPC reads it (big-endian), i.e. htonl(0x13377331) */
#define TSII_MSG_SIGNATURE_BE   0x31733713

/* number of host frames in the DMA common buffer, each 8 MB (one TsiiFrame rounded up) */
#define TSII_HOST_FRAME_COUNT   8
#define TSII_HOST_FRAME_STRIDE  0x800000

#include "tsii_handles.h"
#include "tsii_queue.h"
#include "tsii_string_buffer.h"
#include "tsii_permissions.h"
#include "tsii_flash.h"
#include "tsii_configuration.h"
#include "tsii_health.h"
#include "tsii_shared_msgs.h"
#include "tsii_blender.h"
#include "tsii_board.h"
#include "tsii_switcher.h"
#include "tsii_offline_decoder.h"
#include "tsii_mem_mgmt.h"
#include "tsii_timing.h"
#include "tsii_nic.h"
#include "tsii_wdfrequest.h"
#include "tsii_bus_wdf.h"

#endif /* _TSII_PRECOMP_H_ */

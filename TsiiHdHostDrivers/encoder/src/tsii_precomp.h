/*
 * tsii_precomp.h - precompiled-header set of tsii_encoder.sys 1.0.9
 * (TWC TS_II ENCODER Interface, PCI\VEN_1015&DEV_0002, MISTRAL encoder card of the IntelliStar 2 HD).
 *
 * Authors: The 3D Crew (the in-house IntelliStar developer group, Atlanta). Reconstruction from the
 * 1.0.9 checked build (05/16/2012) and its PDB; the original file is
 * c:\twc\he\thunderstorm\v1.1.0\src\driver\tsii_encoder_driver_project\sys\tsii_precomp.h
 * (named by the PDB's precompiled-header symbol, its text is not recoverable).
 *
 * INFERRED content: the WDK headers, the shared LibTsii headers, plus the few macros the code
 * needs (byte order, the WDK 7600 checked-build PAGED_CODE, the exception filter quirk).
 */
#ifndef _TSII_PRECOMP_H_
#define _TSII_PRECOMP_H_

extern "C" {
#include <ntddk.h>
#include <wdf.h>
#include <stdio.h>
#include <string.h>
}

#include "tsii_types.h"
#include "tsii_ioctl.h"
#include "messages/tsii_msg_structures.h"
#include "messages/tsii_user_msg_structure.h"
#include "tsii_hardware_registers.h"

/* ---------------------------------------------------------------------------------------------
 * Byte order. The card (PowerPC 440SPe on the MISTRAL) keeps the message-queue admin words and
 * the message headers big-endian; tsii_hardware_registers.h already uses ntohl/htonl.
 * The binary shows the WDK 7600 _byteswap_ulong/_byteswap_ushort intrinsics (bswap, mov ch,al /
 * mov cl,ah), i.e. RtlUlongByteSwap/RtlUshortByteSwap. INFERRED names.
 * ------------------------------------------------------------------------------------------- */
#ifndef ntohl
#define ntohl(x)    RtlUlongByteSwap(x)
#define htonl(x)    RtlUlongByteSwap(x)
#define ntohs(x)    RtlUshortByteSwap(x)
#define htons(x)    RtlUshortByteSwap(x)
#endif

/* TsiiMsgHeader.signature as stored by the host: 0x13377331 (tsii_msg_structures.h) already in
 * card (big-endian) byte order; the binary stores the immediate 0x31733713 (0x10910, 0x11B40,
 * 0x12180) and DispatchMessage compares with it (0x148B0). INFERRED name. */
#define TSII_MSG_SIGNATURE_SWAPPED  0x31733713

/* ---------------------------------------------------------------------------------------------
 * Checked-build (DBG) helpers as they appear in the binary
 * ------------------------------------------------------------------------------------------- */

/* Original source paths quoted by __FILE__ in PAGED_CODE()/ASSERT()/WdfObjectDereference(). */
#define TSII_ENCODER_CPP \
    "c:\\twc\\he\\thunderstorm\\v1.1.0\\src\\driver\\tsii_encoder_driver_project\\sys\\tsii_encoder.cpp"
#define TSII_WDFREQUEST_CPP \
    "c:\\twc\\he\\thunderstorm\\v1.1.0\\src\\driver\\tsii_encoder_driver_project\\sys\\tsii_wdfrequest.cpp"

/*
 * WDK 7600 PAGED_CODE() under DBG, as expanded in the original:
 *     if (KeGetCurrentIrql() > APC_LEVEL) {
 *         KdPrint(("EX: Pageable code called at IRQL %d\n", KeGetCurrentIrql()));
 *         PAGED_ASSERT(FALSE);          -> ASSERT(0) -> RtlAssert("0", __FILE__, __LINE__, NULL)
 *     }
 * WDK 10's PAGED_CODE() is NT_ASSERT based (int 2Ch, no strings), so the 7600 form is spelled out
 * here with the original file name and line (the RtlAssert line constants 0x67, 0x128, 0x12F,
 * 0x2EC, 0x360 in the binary).
 */
#define TSII_PAGED_CODE(_file, _line)                                                       \
    {                                                                                       \
        if (KeGetCurrentIrql() > APC_LEVEL) {                                               \
            DbgPrint("EX: Pageable code called at IRQL %d\n", KeGetCurrentIrql());          \
            RtlAssert((PVOID)"0", (PVOID)(_file), (_line), NULL);                           \
        }                                                                                   \
    }

/*
 * The __except filters of ReadBoardInfo (0x11A40) and FlashRead (0x139A0) store the exception
 * code and return EXCEPTION_EXECUTE_HANDLER only when it equals 1 (sub eax,1 / neg / sbb / add 1),
 * i.e. they handle no real exception (presumably written as "== EXCEPTION_EXECUTE_HANDLER").
 * original defect, kept. FlashWritex16's filter (0x13DDC) tests STATUS_ACCESS_VIOLATION.
 */
#define TSII_EXCEPTION_FILTER_CODE_IS_1(_code) \
    (((_code) = GetExceptionCode()) == EXCEPTION_EXECUTE_HANDLER)

#endif /* _TSII_PRECOMP_H_ */

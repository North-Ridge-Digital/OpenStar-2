/*
 * tsii_types.h - user-mode type names the shared host/card headers (common/tsii_ioctl.h,
 * common/messages/*.h) use, for the kernel-mode builds of tsii_bus, tsii_encoder and tsii_ndis.
 *
 * The original (c:\twc\he\thunderstorm\v1.1.0\src\driver\include\tsii_types.h) is named in the
 * encoder PDB but its text is not recoverable. INFERRED content: ntddk.h lacks BYTE, which
 * tsii_user_msg_structure.h uses; ExceptionRecordStruct (_XR) is described by the bus and
 * encoder PDBs (80 bytes, 16-byte aligned) but used by no function; it is kept here so the
 * type set matches.
 */
#ifndef _TSII_TYPES_H_
#define _TSII_TYPES_H_

#ifndef BYTE
typedef unsigned char BYTE;
#endif

/* PDB: struct ExceptionRecordStruct, size 80, align 16 (bus/encoder); unreferenced */
typedef struct DECLSPEC_ALIGN(16) ExceptionRecordStruct
{
    UINT32 ExceptionCode;
    UINT32 ExceptionFlags;
    UINT32 ExceptionRecord_;
    UINT32 ExceptionAddress;
    UINT32 NumberParameters;
    UINT32 ExceptionInfo[15];
} _XR;

#endif /* _TSII_TYPES_H_ */

/*
 * tsii_switcher.h - the \Switcher sub-device of tsii_bus.sys 1.0.9 (The 3D Crew): input source
 * switching (HD-SDI / online decoder / ...) at a time code or immediately, sent to the card as
 * SWITCHER_OPCODE messages.
 */
#ifndef _TSII_SWITCHER_H_
#define _TSII_SWITCHER_H_

/* PDB: struct SwitcherObjectStruct, 8 bytes */
typedef struct SwitcherObjectStruct
{
    HANDLE  pid;
    UCHAR   opened;
} SwitcherObject, *PSwitcherObject;

extern "C" {
NTSTATUS SwitcherOpen(VOID);
VOID Switch(WDFREQUEST request);
VOID ForceSwitch(WDFREQUEST request);
NTSTATUS RequestSwitcherPermissions(WDFREQUEST request, WDFFILEOBJECT fileObject);
VOID RemoveSwitcherPermissions(WDFFILEOBJECT fileObject);
}

#endif /* _TSII_SWITCHER_H_ */

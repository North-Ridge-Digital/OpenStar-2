/*
 * tsii_permissions.h - per-handle access control of tsii_bus.sys 1.0.9 (The 3D Crew).
 *
 * \\.\TS_II_BUS is opened with a sub-device file name: \Board, \Blender, \Switcher or
 * \OfflineDecoder (TsiiBusEvtDeviceFileCreate). A handle opened with write access (the IRP_MJ_CREATE
 * DesiredAccess has FILE_WRITE_DATA) gets Control permission, at most one per object; any other
 * handle gets Status permission. The file object context records which object and which permission.
 */
#ifndef _TSII_PERMISSIONS_H_
#define _TSII_PERMISSIONS_H_

/* PDB: enum FilePermissions */
typedef enum FilePermissions
{
    Status  = 0,
    Control = 1,
} FilePermissions;

/* PDB: enum BoardObjects */
typedef enum BoardObjects
{
    Board           = 0,
    Blender         = 1,
    Switcher        = 2,
    OfflineDecoder  = 3,
} BoardObjects;

/* PDB: struct ObjectPermissionTableStruct, 20 bytes; the bools say "Control granted" */
typedef struct ObjectPermissionTableStruct
{
    bool    board;
    bool    blender;
    bool    switcher;
    bool    offlineDecoder;
    int     boardRefCnt;
    int     blenderRefCnt;
    int     switcherRefCnt;
    int     offlineDecoderRefCnt;
} ObjectPermissionTable, *PObjectPermissionTable;

extern "C" {
NTSTATUS CheckPermissions(WDFREQUEST request, FilePermissions p);
}

#endif /* _TSII_PERMISSIONS_H_ */

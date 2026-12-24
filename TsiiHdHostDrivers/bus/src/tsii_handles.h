/*
 * tsii_handles.h - frame handle table entry of tsii_bus.sys 1.0.9 (The 3D Crew).
 * A blender frame lives in user space (uFrame, mapped into the client process) and in system space
 * (kFrame); the handle the client sees is the index into BlenderObject.frameHandleTable.
 * INFERRED: which original header held this type (the name suggests this one).
 */
#ifndef _TSII_HANDLES_H_
#define _TSII_HANDLES_H_

#define MAX_FRAME_HANDLES   30      /* userland blender frames (BlenderObject.frameHandleTable) */

/* PDB: struct TsiiFrameHandleStruct, 12 bytes */
typedef struct TsiiFrameHandleStruct
{
    PMDL    mdl;
    PVOID   uFrame;
    PVOID   kFrame;
} TsiiFrameHandle, *PTsiiFrameHandle;

#endif /* _TSII_HANDLES_H_ */

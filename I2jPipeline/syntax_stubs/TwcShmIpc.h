/* SYNTAX-GATE STUB -- PROVISIONAL.  Owner: the refine group of
 * ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c.  DWARF-derived minimal
 * declarations for syntax checking only; canonical file:
 * include/TwcShmIpc.h (wins once present). */
#ifndef STUB_TWCSHMIPC_H
#define STUB_TWCSHMIPC_H

#include <windows.h>

/* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:34..39 -- shared-memory queue
 * master/client control blocks (sizes per DWARF; see TwcVizGst.h usage). */
typedef struct { unsigned char opaque[28]; } TwcShmQueueMcb;  /* +72.. in TwcVizGstShm */
typedef struct { unsigned char opaque[12]; } TwcShmQueueCcb;

/* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:71..77 (size ?) */
typedef struct { unsigned char opaque[16]; } TwcShmMutex;
/* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:95..100 (size 32) */
typedef struct {
    CRITICAL_SECTION critSect;   /* +0 */
    HANDLE hThread;              /* +24 */
    int oldPri;                  /* +28 */
} TwcLocalMutex;
/* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:115..119 (size ?) */
typedef struct { unsigned char opaque[8]; } TwcShmEvent;
/* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:143..148 (size ?) */
typedef struct { unsigned char opaque[12]; } TwcShmMemory;

/* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h prototypes (defs in
 * ../I2JR_libtsii/TwcShm/TwcShmIpc.c). */
int TwcShmMutex_Init(TwcShmMutex *m, const char *name);
int TwcShmMutex_Lock(TwcShmMutex *m, int maxMs);
int TwcShmMutex_Unlock(TwcShmMutex *m);
int TwcShmEvent_Init(TwcShmEvent *m, const char *name);
unsigned char *TwcShmMemory_Init(TwcShmMemory *m, const char *name, int nBytes);
void TwcShmQueue_SysInit(TwcShmQueueMcb *mcb, int numElem, int elemSize);
void TwcShmQueue_ClientInit(TwcShmQueueCcb *ccb, TwcShmQueueMcb *mcb,
                            void *slotMem);
void TwcShmQueue_ConsumerRestart(TwcShmQueueCcb *ccb);
void TwcShmQueue_ProducerRestart(TwcShmQueueCcb *ccb);
void TwcLocalMutex_Init(TwcLocalMutex *m);
void TwcLocalMutex_Lock(TwcLocalMutex *m);
void TwcLocalMutex_Unlock(TwcLocalMutex *m);

#endif

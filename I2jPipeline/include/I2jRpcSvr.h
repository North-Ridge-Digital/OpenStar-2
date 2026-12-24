#ifndef I2J_RECON_I2JRPCSVR_H
#define I2J_RECON_I2JRPCSVR_H

/* ===========================================================================
 * I2jRpcSvr.h -- reconstructed interface of ../I2jPipeline/I2jRpcSvr.c
 *
 * Shared-memory RPC server ("TwcLibTsiiPipeline") that lets TWC's
 * PipelineController steer the running pipeline: status, PRC play-file
 * scheduling, VITC-timed requests and broadcast program / Nielsen SID
 * switching.  I2jRpcSvr is the per-pipeline server instance (I2jRpcSvr_Init /
 * I2RpcSvr_Start); request dispatch is I2RpcSvr_RemoteRx.
 *
 * Request wire shapes reconstructed from DWARF use-sites (original header
 * ../I2jPipeline/I2jRpcSvr.h and I2JR_libtsii/TwcShm/TwcShmRpc.h were not
 * recovered; field offsets come from .debug_info and are marked +off):
 *   rqType / fc (first dword, TwcShmRpcRqBase):  2 = timer request
 *                                                3 = play-file request
 *                                                4 = switch-program request
 *                                                1 = response (server -> client)
 * Traceability: types from .debug_info (decl lines cited per type), function
 * prototypes carry their entry addresses in I2JPipeline.exe (base 0x400000).
 * ===========================================================================*/

#include <windows.h>
#include "TwcShmIpc.h"
#include "TwcShmRpc.h"

/* forward decl (full type in ../I2jPipeline/I2JPipeline.h) */

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
/* GetProcessName (../I2jPipeline/I2jRpcSvr.c:108) is a static inline helper of
 * src/I2jRpcSvr.c (DWARF: inlined only, no out-of-line copy) -- not exported. */
int I2RpcSvr_ClientMatchFn(unsigned char * userData, TwcShmRpcRqLe * rq);  /* ../I2jPipeline/I2jRpcSvr.c:198 ea=0x479a8c */
void I2RpcSvr_Init(I2jRpcSvr * self, I2JPipeline * pipeline);  /* ../I2jPipeline/I2jRpcSvr.c:66 ea=0x479da0 */
void I2RpcSvr_PlayFileRq(I2jRpcSvr * self, TwcShmPipeServerRemote * remote, TwcShmRpcPlayFileRqInfo * playRq);  /* ../I2jPipeline/I2jRpcSvr.c:354 ea=0x47a08c */
int I2RpcSvr_RemoteConnect(unsigned char * client_data, TwcShmPipeServer * server, TwcShmPipeServerRemote * remote);  /* ../I2jPipeline/I2jRpcSvr.c:179 ea=0x479d58 */
void I2RpcSvr_RemoteDisconnect(unsigned char * client_data, TwcShmPipeServer * server, TwcShmPipeServerRemote * remote);  /* ../I2jPipeline/I2jRpcSvr.c:206 ea=0x479c54 */
void I2RpcSvr_RemoteRx(unsigned char * client_data, TwcShmPipeServer * server, TwcShmPipeServerRemote * remote, unsigned char * data, int dataLen);  /* ../I2jPipeline/I2jRpcSvr.c:235 ea=0x47a304 */
void I2RpcSvr_Start(I2jRpcSvr * self);  /* ../I2jPipeline/I2jRpcSvr.c:86 ea=0x479e28 */
void I2RpcSvr_Status(I2jRpcSvr * self);  /* ../I2jPipeline/I2jRpcSvr.c:131 ea=0x479e94 */
void I2RpcSvr_SwitchProgram(I2jRpcSvr * self, TwcShmPipeServerRemote * remote, TwcShmRpcSwitchProgramRqInfo * swRq);  /* ../I2jPipeline/I2jRpcSvr.c:383 ea=0x47a0a8 */
int I2RpcSvr_TimeExpiredMatchFn(unsigned char * userData, TwcShmRpcRqLe * rq);  /* ../I2jPipeline/I2jRpcSvr.c:479 ea=0x479d0c */
int I2RpcSvr_TimerCancelMatchFn(unsigned char * userData, TwcShmRpcRqLe * rq);  /* ../I2jPipeline/I2jRpcSvr.c:275 ea=0x479cd0 */
void I2RpcSvr_TimerRq(I2jRpcSvr * self, TwcShmPipeServerRemote * remote, TwcShmRpcTimerRqInfo * tmrRq);  /* ../I2jPipeline/I2jRpcSvr.c:292 ea=0x479f6c */
DWORD WINAPI I2RpcSvr_TimerThread(LPVOID lpParam);  /* ../I2jPipeline/I2jRpcSvr.c:496 ea=0x479aa0 */

#endif /* I2J_RECON_I2JRPCSVR_H */

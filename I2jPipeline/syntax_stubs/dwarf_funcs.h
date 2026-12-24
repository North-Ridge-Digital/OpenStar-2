/* dwarf_funcs.h -- SYNTAX-CHECK SCAFFOLDING (group 0 refinement).
 * AUTO-GENERATED from DWARF subprogram declarations of I2JPipeline.exe:
 * imported APIs (glib/GStreamer/MinGW) + exported TWC functions.
 * File-static functions are intentionally absent.
 */
#pragma once
extern long long int FileTimeToI64(FILETIME * ft);  /* ../I2jGstLib/TwcGstThreadInfo.c:52 */
extern void TwcGstThreadInfo_Init(TwcGstThreadInfo * self, const char * name_, int id_);  /* ../I2jGstLib/TwcGstThreadInfo.c:23 */
extern void TwcGstThreadInfo_Destroy(TwcGstThreadInfo * self);  /* ../I2jGstLib/TwcGstThreadInfo.c:42 */
extern void TwcGstThreadInfo_Print(TwcGstThreadInfo * self, double * uPct_, double * kPct_, double thresh);  /* ../I2jGstLib/TwcGstThreadInfo.c:60 */
extern void TwcGstThreadInfo_PrintList(GSList * thread_infos, const char * wild_);  /* ../I2jGstLib/TwcGstThreadInfo.c:112 */
extern void TwcGstThreadInfo_PrintPriorityList(GSList * thread_infos, const char * wild);  /* ../I2jGstLib/TwcGstThreadInfo.c:149 */
extern void TwcGstThreadInfo_RemoveDeadThreads(GSList * thread_infos);  /* ../I2jGstLib/TwcGstThreadInfo.c:169 */
extern void TwcGstThreadMgr_Init(TwcGstThreadMgr * self, TwcGstThreadPriOverride * pri_tab);  /* ../I2jGstLib/TwcGstThreadInfo.c:211 */
extern void TwcGstThreadMgr_RegisterThread(TwcGstThreadMgr * self, const char * name, int id);  /* ../I2jGstLib/TwcGstThreadInfo.c:222 */
extern void TwcGstThreadMgr_RegisterUnknownThread(TwcGstThreadMgr * self, int id);  /* ../I2jGstLib/TwcGstThreadInfo.c:252 */
extern int TwcGstThreadMgr_AddAllThreads(TwcGstThreadMgr * self);  /* ../I2jGstLib/TwcGstThreadInfo.c:289 */
extern void TwcGstThreadMgr_PrintThreads(TwcGstThreadMgr * self, const char * wild);  /* ../I2jGstLib/TwcGstThreadInfo.c:332 */
extern void TwcGstThreadMgr_PrintThreadPrioritys(TwcGstThreadMgr * self, const char * wild);  /* ../I2jGstLib/TwcGstThreadInfo.c:344 */
extern void TwcGstThreadMgr_RemoveDeadThreads(TwcGstThreadMgr * self);  /* ../I2jGstLib/TwcGstThreadInfo.c:356 */
extern gchar * g_strdup(const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:187 */
extern HANDLE OpenThread(DWORD , BOOL , DWORD );  /* ../I2jGstLib/TwcGstThreadInfo.c:13 */
extern void GetSystemTimeAsFileTime(LPFILETIME );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1734 */
extern BOOL GetThreadTimes(HANDLE , LPFILETIME , LPFILETIME , LPFILETIME , LPFILETIME );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1757 */
extern void g_free(gpointer );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:70 */
extern BOOL CloseHandle(HANDLE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1327 */
extern void GetSystemInfo(LPSYSTEM_INFO );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1724 */
extern void g_print(const gchar * , ...);  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:236 */
extern gchar * g_strrstr(const gchar * , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:118 */
extern int sscanf(const char * , const char * , ...);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:348 */
extern int GetThreadPriority(HANDLE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1754 */
extern GSList * g_slist_delete_link(GSList * , GSList * );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:79 */
extern BOOL GetExitCodeThread(HANDLE , PDWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1607 */
extern GMutex * g_mutex_new(void);  /* C:/MinGW/include/glib-2.0/glib/deprecated/gthread.h:271 */
extern gboolean g_pattern_match_simple(const gchar * , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gpattern.h:44 */
extern void TwcShmThread_SetPriByTid(int , int );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:178 */
extern gpointer g_malloc0(gsize );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:73 */
extern void g_mutex_lock(GMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:157 */
extern GSList * g_slist_append(GSList * , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:54 */
extern void g_mutex_unlock(GMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:159 */
extern int sprintf(char * , const char * , ...);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:295 */
extern DWORD GetCurrentProcessId(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1580 */
extern HANDLE CreateToolhelp32Snapshot(DWORD , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/tlhelp32.h:123 */
extern BOOL Thread32First(HANDLE , LPTHREADENTRY32 );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/tlhelp32.h:120 */
extern BOOL Thread32Next(HANDLE , LPTHREADENTRY32 );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/tlhelp32.h:121 */
extern void Bp_Register(GstBufferPool * bp, TwcPadMonitor * pm);  /* ../I2jGstLib/TwcPadMonitor.c:28 */
extern gboolean g_hash_table_remove(GHashTable * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:73 */
extern GType gst_buffer_pool_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:170 */
extern gboolean g_type_check_instance_is_a(GTypeInstance * , GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1646 */
extern void g_printerr(const gchar * , ...);  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:239 */
extern gboolean g_hash_table_contains(GHashTable * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:81 */
extern void g_hash_table_insert(GHashTable * , gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:65 */
extern void g_object_weak_ref(GObject * , GWeakNotify , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:448 */
extern GHashTable * g_hash_table_new_full(GHashFunc , GEqualFunc , GDestroyNotify , GDestroyNotify );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:60 */
extern void gst_event_parse_latency(GstEvent * , GstClockTime * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:529 */
extern gulong gst_pad_add_probe(GstPad * , GstPadProbeType , GstPadProbeCallback , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:864 */
extern GstPad * gst_element_get_static_pad(GstElement * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:745 */
extern void gst_object_unref(gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:222 */
extern GstElement * gst_bin_get_by_name(GstBin * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbin.h:184 */
extern int strcmp(const char * , const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:43 */
extern GstClockTime gst_clock_get_time(GstClock * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:460 */
extern void CcCheck(TwcTsToUdp * self, int pid, unsigned char * p);  /* ../I2jGstLib/TwcTsToUdp.c:145 */
extern int TwcTsToUdp_Init(TwcTsToUdp * self, short unsigned int pid, int maxUdpLen);  /* ../I2jGstLib/TwcTsToUdp.c:184 */
extern void TwcTsToUdp_CcCheck(TwcTsToUdp * self, short unsigned int pid, int doCheck);  /* ../I2jGstLib/TwcTsToUdp.c:207 */
extern int TwcTsToUdp_Close(TwcTsToUdp * self);  /* ../I2jGstLib/TwcTsToUdp.c:284 */
extern int TwcTsToUdp_Destroy(TwcTsToUdp * self);  /* ../I2jGstLib/TwcTsToUdp.c:215 */
extern int TwcTsToUdp_Open(TwcTsToUdp * self);  /* ../I2jGstLib/TwcTsToUdp.c:231 */
extern void TwcTsToUdp_ProcessTp(TwcTsToUdp * self, unsigned char * tp, int tpLen);  /* ../I2jGstLib/TwcTsToUdp.c:297 */
extern void TwcTsToUdp_Dump(TwcTsToUdp * self);  /* ../I2jGstLib/TwcTsToUdp.c:599 */
extern void * malloc(size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:356 */
extern int closesocket(SOCKET );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:538 */
extern void free(void * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:358 */
extern int WSAStartup(WORD , LPWSADATA );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:591 */
extern unsigned int __builtin_fwrite(const void * * , unsigned int , unsigned int , void * );  /* <built-in>:0 */
extern void exit(int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:360 */
extern int setsockopt(SOCKET , int , int , const char * , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:551 */
extern SOCKET socket(int , int , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:553 */
extern u_short htons(u_short );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:630 */
extern u_long htonl(u_long );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:628 */
extern int sendto(SOCKET , const char * , int , int , const struct sockaddr * , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:550 */
extern void Sleep(DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2154 */
extern int TwcVizGstClient_Init(TwcVizGstClient * m, TwcVizGstClientRole role);  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:101 */
extern int TwcVizGstClient_PipelineInit(TwcVizGstClient * m, int numFrames, int frameSize, int vidWidth, int vidHeight, int vidOffset, int audOffset, int audChans);  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:135 */
extern int TwcVizGstClient_UpgradeToVizRole(TwcVizGstClient * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcVizGst.c:176 */
extern int TwcShmMutex_Init(TwcShmMutex * , const char * );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:80 */
extern int TwcShmMutex_Lock(TwcShmMutex * , int );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:86 */
extern int __builtin_puts(const char * );  /* <built-in>:0 */
extern unsigned char * TwcShmMemory_Init(TwcShmMemory * , const char * , int );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:151 */
extern void TwcShmQueue_ClientInit(TwcShmQueueCcb * , TwcShmQueueMcb * , void * );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:46 */
extern int TwcShmEvent_Init(TwcShmEvent * , const char * );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:122 */
extern void TwcShmQueue_ConsumerRestart(TwcShmQueueCcb * );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:52 */
extern int TwcShmMutex_Unlock(TwcShmMutex * );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:89 */
extern void TwcShmQueue_ProducerRestart(TwcShmQueueCcb * );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:49 */
extern void TwcShmQueue_SysInit(TwcShmQueueMcb * , int , int );  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.h:43 */
extern SECURITY_ATTRIBUTES * TwcShm_GetSecurityAttributes(void);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:184 */
extern void TwcShmPipeServerRemote_Ref(TwcShmPipeServerRemote * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:888 */
extern void TwcShmPipeClient_RxStart(TwcShmPipeClient * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1192 */
extern void TwcShmPipeClient_DisconnectAndClose(TwcShmPipeClient * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1236 */
extern DWORD TwcShmPipeClient_ClientThread(LPVOID lpParam);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1099 */
extern void TwcShmPipeClient_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1211 */
extern void * TwcShmQueue_Alloc(TwcShmQueueCcb * ccb);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:107 */
extern void TwcShmQueue_Put(TwcShmQueueCcb * ccb);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:123 */
extern void * TwcShmQueue_Get(TwcShmQueueCcb * ccb);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:141 */
extern void TwcShmQueue_Free(TwcShmQueueCcb * ccb);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:165 */
extern void TwcLocalMutex_Init(TwcLocalMutex * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:304 */
extern void TwcLocalMutex_Lock(TwcLocalMutex * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:312 */
extern long long int TwcShm_GetTicks(void);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:520 */
extern long long int TwcShm_TicksToMs(long long int ticks);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:543 */
extern void TwcLocalMutex_Unlock(TwcLocalMutex * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:345 */
extern int TwcShmEvent_InitLocal(TwcShmEvent * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:395 */
extern void TwcShmEvent_Destroy(TwcShmEvent * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:416 */
extern int TwcShmEvent_Wait(TwcShmEvent * m, int maxMs);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:434 */
extern int TwcShmEvent_Wake(TwcShmEvent * m);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:450 */
extern long long int TwcShm_TicksToUs(long long int ticks);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:532 */
extern int TwcShmThread_GetPri(void);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:558 */
extern void TwcShmThread_SetPri(int lvl);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:569 */
extern void TwcShmPipeServer_Init(TwcShmPipeServer * self, const char * name, unsigned char * client_data, int (*RemoteConnect)(unsigned char * , TwcShmPipeServer * , TwcShmPipeServerRemote * ), void (*RemoteDisconnect)(unsigned char * , TwcShmPipeServer * , TwcShmPipeServerRemote * ), void (*RemoteRx)(unsigned char * , TwcShmPipeServer * , TwcShmPipeServerRemote * , unsigned char * , int ));  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:617 */
extern int TwcShmPipeServer_Start(TwcShmPipeServer * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:646 */
extern int TwcShmPipeServer_GetRemotePids(TwcShmPipeServer * self, long unsigned int * * pids_);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:690 */
extern void TwcShmPipeServerRemote_DeRef(TwcShmPipeServerRemote * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:896 */
extern int TwcShmPipeServerRemote_TxAsynch(TwcShmPipeServerRemote * self, unsigned char * txData, int txDataLen);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:930 */
extern void TwcShmPipeServerRemote_DisconnectAndClose(TwcShmPipeServerRemote * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:999 */
extern void TwcShmPipeServerRemote_RxStart(TwcShmPipeServerRemote * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:954 */
extern void TwcShmPipeServerRemote_RxCompletion(DWORD dwErr, DWORD cbBytesRead, LPOVERLAPPED lpOverLap);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:973 */
extern DWORD TwcShmPipeServer_ServerThread(LPVOID lpParam);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:727 */
extern void TwcShmPipeClient_Init(TwcShmPipeClient * self, const char * name, unsigned char * client_data, void (*Connect)(unsigned char * , TwcShmPipeClient * ), void (*Disconnect)(unsigned char * , TwcShmPipeClient * ), void (*Rx)(unsigned char * , TwcShmPipeClient * , unsigned char * , int ));  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1044 */
extern int TwcShmPipeClient_Start(TwcShmPipeClient * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1069 */
extern int TwcShmPipeClient_TxAsynch(TwcShmPipeClient * self, unsigned char * txData, int txDataLen);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmIpc.c:1166 */
extern char * __builtin_strcpy(char * , const char * );  /* <built-in>:0 */
extern BOOL ReadFileEx(HANDLE , PVOID , DWORD , LPOVERLAPPED , LPOVERLAPPED_COMPLETION_ROUTINE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2013 */
extern BOOL SetNamedPipeHandleState(HANDLE , PDWORD , PDWORD , PDWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2110 */
extern DWORD SleepEx(DWORD , BOOL );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2155 */
extern HANDLE CreateFileA(LPCSTR , DWORD , DWORD , LPSECURITY_ATTRIBUTES , DWORD , DWORD , HANDLE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1364 */
extern BOOL InitializeSecurityDescriptor(PSECURITY_DESCRIPTOR , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1833 */
extern BOOL SetSecurityDescriptorDacl(PSECURITY_DESCRIPTOR , BOOL , PACL , BOOL );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2121 */
extern char * _strdup(const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:67 */
extern HANDLE CreateMutexA(LPSECURITY_ATTRIBUTES , BOOL , LPCSTR );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1386 */
extern DWORD GetLastError(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1635 */
extern int printf(const char * , ...);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:294 */
extern HANDLE GetCurrentThread(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1581 */
extern BOOL SetThreadPriority(HANDLE , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2138 */
extern DWORD WaitForSingleObject(HANDLE , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2201 */
extern BOOL ReleaseMutex(HANDLE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2025 */
extern void InitializeCriticalSection(LPCRITICAL_SECTION );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1830 */
extern BOOL QueryPerformanceCounter(PLARGE_INTEGER );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2002 */
extern BOOL QueryPerformanceFrequency(PLARGE_INTEGER );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2003 */
extern void EnterCriticalSection(LPCRITICAL_SECTION );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1471 */
extern void LeaveCriticalSection(LPCRITICAL_SECTION );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1888 */
extern HANDLE CreateEventA(LPSECURITY_ATTRIBUTES , BOOL , BOOL , LPCSTR );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1358 */
extern BOOL SetEvent(HANDLE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2081 */
extern HANDLE CreateFileMappingA(HANDLE , LPSECURITY_ATTRIBUTES , DWORD , DWORD , DWORD , LPCSTR );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1366 */
extern PVOID MapViewOfFile(HANDLE , DWORD , DWORD , DWORD , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1940 */
extern int MessageBoxA(HWND , LPCSTR , LPCSTR , UINT );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winuser.h:3916 */
extern char * strdup(const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:92 */
extern HANDLE CreateThread(LPSECURITY_ATTRIBUTES , DWORD , LPTHREAD_START_ROUTINE , PVOID , DWORD , PDWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1423 */
extern BOOL WriteFile(HANDLE , PCVOID , DWORD , PDWORD , LPOVERLAPPED );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2206 */
extern BOOL DisconnectNamedPipe(HANDLE );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1462 */
extern DWORD WaitForSingleObjectEx(HANDLE , DWORD , BOOL );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2202 */
extern BOOL GetOverlappedResult(HANDLE , LPOVERLAPPED , PDWORD , BOOL );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1662 */
extern HANDLE CreateNamedPipeA(LPCSTR , DWORD , DWORD , DWORD , DWORD , DWORD , DWORD , LPSECURITY_ATTRIBUTES );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1388 */
extern BOOL ConnectNamedPipe(HANDLE , LPOVERLAPPED );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1331 */
extern void TwcShmRpcLe_Unlink(TwcShmRpcLe * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:15 */
extern void TwcShmRqPool_Init(TwcShmRqPool * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:31 */
extern void TwcShmRqPool_Destroy(TwcShmRqPool * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:39 */
extern TwcShmRpcRqLe * TwcShmRqPool_Alloc(TwcShmRqPool * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:53 */
extern void TwcShmRqPool_Free(TwcShmRqPool * self, TwcShmRpcRqLe * rq);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:78 */
extern void TwcShmRqPool_FreeSList(TwcShmRqPool * self, TwcShmRpcRqLe * rq);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:87 */
extern int TwcShmRqPool_GetFreeSize(TwcShmRqPool * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:101 */
extern void TwcShmRpcActiveRqMgr_Init(TwcShmRpcActiveRqMgr * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:120 */
extern void TwcShmRpcActiveRqMgr_ActivateRq(TwcShmRpcActiveRqMgr * self, TwcShmRpcRqLe * rq);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:133 */
extern TwcShmRpcRqLe * TwcShmRpcActiveRqMgr_FindRq(TwcShmRpcActiveRqMgr * self, int rqId, unsigned char * clientId, int dq);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:151 */
extern TwcShmRpcRqLe * TwcShmRpcActiveRqMgr_FindMatchingRqs(TwcShmRpcActiveRqMgr * self, unsigned char * userData, int (*MatchFn)(unsigned char * , TwcShmRpcRqLe * ));  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:187 */
extern int TwcShmRpcActiveRqMgr_GetSize(TwcShmRpcActiveRqMgr * self);  /* ../../../../I2JR_libtsii/TwcShm/TwcShmRpc.c:225 */
extern int vitcToTime(unsigned int vitc, unsigned int * h, unsigned int * m, unsigned int * s, unsigned int * f);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.h:44 */
extern unsigned int timeTovitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.h:64 */
extern unsigned int timeToVitc(unsigned int h, unsigned int m, unsigned int s, unsigned int f);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.h:94 */
extern void GetSystemTime(LPSYSTEMTIME );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1729 */
extern void twc_out_mgr_class_init(TwcOutMgrClass * klass);  /* ../I2jGstLib/TwcOutMgr.c:167 */
extern GType twc_out_mgr_get_type(void);  /* ../I2jGstLib/TwcOutMgr.c:8 */
extern TwcOutMgr * twc_out_mgr_new(void);  /* ../I2jGstLib/TwcOutMgr.c:15 */
extern gboolean twc_out_mgr_open(TwcOutMgr * self, GstBin * bin);  /* ../I2jGstLib/TwcOutMgr.c:25 */
extern void twc_out_mgr_set_ccq(TwcOutMgr * self, TwcCcQueue * masterCcq);  /* ../I2jGstLib/TwcOutMgr.c:33 */
extern void twc_out_mgr_set_a52q(TwcOutMgr * self, TwcA52MetaQueue * masterA52q);  /* ../I2jGstLib/TwcOutMgr.c:41 */
extern gboolean twc_out_mgr_uses_pad_id(TwcOutMgr * self, TwcOutMgrPadId padId);  /* ../I2jGstLib/TwcOutMgr.c:49 */
extern GstPad * twc_out_mgr_get_pad(TwcOutMgr * self, TwcOutMgrPadId padId);  /* ../I2jGstLib/TwcOutMgr.c:57 */
extern const gchar * twc_out_mgr_get_pad_name(TwcOutMgr * self, TwcOutMgrPadId padId);  /* ../I2jGstLib/TwcOutMgr.c:65 */
extern void twc_out_mgr_nielsen_config(TwcOutMgr * self, int nielsenOpt, const gchar * sid);  /* ../I2jGstLib/TwcOutMgr.c:88 */
extern void twc_out_mgr_nielsen_switch(TwcOutMgr * self, const gchar * sid, long long int pts);  /* ../I2jGstLib/TwcOutMgr.c:96 */
extern void twc_out_mgr_discard(TwcOutMgr * self, gboolean discard);  /* ../I2jGstLib/TwcOutMgr.c:104 */
extern GTypeClass * g_type_check_class_cast(GTypeClass * , GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1648 */
extern gpointer g_type_class_peek_parent(gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:682 */
extern gpointer g_atomic_pointer_get(const void * * );  /* C:/MinGW/include/glib-2.0/glib/gatomic.h:50 */
extern gboolean g_once_init_enter(const void * * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:195 */
extern void g_once_init_leave(const void * * , gsize );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:196 */
extern const gchar * g_intern_static_string(const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gquark.h:48 */
extern GType g_type_register_static_simple(GType , const gchar * , guint , GClassInitFunc , guint , GInstanceInitFunc , GTypeFlags );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1224 */
extern gpointer g_object_new(GType , const gchar * , ...);  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:405 */
extern void gst_caps_unref(GstCaps * caps);  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:227 */
extern void twc_local_out_mgr_class_init(TwcLocalOutMgrClass * klass);  /* ../I2jGstLib/TwcLocalOutMgr.c:253 */
extern GType twc_local_out_mgr_get_type(void);  /* ../I2jGstLib/TwcLocalOutMgr.c:10 */
extern TwcLocalOutMgr * twc_local_out_mgr_new(void);  /* ../I2jGstLib/TwcLocalOutMgr.c:18 */
extern void gst_mini_object_unref(GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:230 */
extern GstCaps * gst_caps_from_string(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:443 */
extern gboolean gst_element_link_filtered(GstElement * , GstElement * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:832 */
extern gboolean gst_element_link_many(GstElement * , GstElement * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:830 */
extern GstElement * gst_element_factory_make(const gchar * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelementfactory.h:73 */
extern GTypeInstance * g_type_check_instance_cast(GTypeInstance * , GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1644 */
extern gchar * g_strdup_printf(const gchar * , ...);  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:188 */
extern void g_object_set(gpointer , const gchar * , ...);  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:414 */
extern void gst_bin_add_many(GstBin * , GstElement * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:896 */
extern void twc_multi_out_mgr_class_init(TwcMultiOutMgrClass * klass);  /* ../I2jGstLib/TwcMultiOutMgr.c:198 */
extern GstPad * gst_element_get_request_pad(GstElement * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:746 */
extern GstPadLinkReturn gst_pad_link(GstPad * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:935 */
extern GstPadProbeReturn a52_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcEncoderOutMgr.c:586 */
extern void twc_encoder_out_mgr_class_init(TwcEncoderOutMgrClass * klass);  /* ../I2jGstLib/TwcEncoderOutMgr.c:776 */
extern void update_audio_prms(TwcEncoderOutMgr * self, TwcA52b_bsi_t * md);  /* ../I2jGstLib/TwcEncoderOutMgr.c:497 */
extern GType twc_encoder_out_mgr_get_type(void);  /* ../I2jGstLib/TwcEncoderOutMgr.c:27 */
extern GstPad * _get_dpi_pad(TwcEncoderOutMgr * self);  /* ../I2jGstLib/TwcEncoderOutMgr.c:382 */
extern GstElement * _make_unique_element(TwcEncoderOutMgr * self, const gchar * factoryname, const gchar * name);  /* ../I2jGstLib/TwcEncoderOutMgr.c:44 */
extern TwcEncoderOutMgr * twc_encoder_out_mgr_new(void);  /* ../I2jGstLib/TwcEncoderOutMgr.c:34 */
extern gboolean twc_encoder_out_mgr_link_pad_to_ess(TwcEncoderOutMgr * self, TwcEss * ess, TwcEssPadId padId, int pgm, int pid);  /* ../I2jGstLib/TwcEncoderOutMgr.c:696 */
extern void TwcA52b_DumpMeta(TwcA52b_bsi_t * );  /* ../I2jGstLib/TwcA52b.h:101 */
extern TwcA52b_bsi_t * TwcA52MetaQueueConsumer_FindMd(TwcA52MetaQueueConsumer * , long long int );  /* ../I2jGstLib/TwcA52MetaQueue.h:103 */
extern void TwcA52MetaQueueConsumer_Init(TwcA52MetaQueueConsumer * , TwcA52MetaQueue * );  /* ../I2jGstLib/TwcA52MetaQueue.h:97 */
extern void TwcA52MetaQueueConsumer_SetDelaySamples(TwcA52MetaQueueConsumer * , int );  /* ../I2jGstLib/TwcA52MetaQueue.h:100 */
extern gboolean gst_bin_add(GstBin * , GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbin.h:180 */
extern gboolean gst_element_link(GstElement * , GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:829 */
extern int mpegtsmux_AudioBpsWithOverhead(int );  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:242 */
extern int mpegtsmux_VideoBpsWithOverhead(int );  /* ../I2jGstLib/mpegtsmux/mpegtsmux.h:248 */
extern gboolean twc_film_mode_get_wk_buf(TwcFilmMode * self);  /* ../I2jGstLib/TwcFilmMode.c:518 */
extern void gst_buffer_unref(GstBuffer * buf);  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:348 */
extern void gst_event_unref(GstEvent * event);  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:421 */
extern void twc_film_mode_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFilmMode.c:220 */
extern void twc_film_mode_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFilmMode.c:201 */
extern void twc_film_mode_setup_buffer_pool(TwcFilmMode * self, gsize buf_size);  /* ../I2jGstLib/TwcFilmMode.c:248 */
extern void twc_film_mode_class_init(TwcFilmModeClass * klass);  /* ../I2jGstLib/TwcFilmMode.c:89 */
extern GstClockTime _get_time(void);  /* ../I2jGstLib/TwcFilmMode.c:406 */
extern GType twc_film_mode_get_type(void);  /* ../I2jGstLib/TwcFilmMode.c:72 */
extern gboolean twc_film_mode_setcaps(TwcFilmMode * self, GstCaps * caps);  /* ../I2jGstLib/TwcFilmMode.c:321 */
extern gboolean gst_pad_set_caps(GstPad * pad, GstCaps * caps);  /* C:/MinGW/include/gstreamer-1.0/gst/gstcompat.h:60 */
extern GstBuffer * twc_film_mode_get_buffer(TwcFilmMode * self, gsize buf_size);  /* ../I2jGstLib/TwcFilmMode.c:278 */
extern void twc_film_mode_install(void);  /* ../I2jGstLib/TwcFilmMode.c:774 */
extern GstPad * gst_pad_new_from_static_template(GstStaticPadTemplate * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:833 */
extern void _gst_debug_register_funcptr(GstDebugFuncPtr , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:313 */
extern void gst_pad_set_event_function_full(GstPad * , GstPadEventFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:909 */
extern void gst_pad_set_chain_function_full(GstPad * , GstPadChainFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:897 */
extern GType gst_element_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:681 */
extern gboolean gst_element_add_pad(GstElement * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:741 */
extern void gst_debug_log(GstDebugCategory * , GstDebugLevel , const gchar * , const gchar * , gint , GObject * , const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:273 */
extern GstBufferPool * gst_buffer_pool_new(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:173 */
extern gboolean gst_object_set_name(GstObject * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:208 */
extern GstStructure * gst_buffer_pool_get_config(GstBufferPool * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:180 */
extern GstCaps * gst_pad_get_current_caps(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:945 */
extern void gst_buffer_pool_config_set_params(GstStructure * , GstCaps * , guint , guint , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:186 */
extern void gst_allocation_params_init(GstAllocationParams * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstallocator.h:143 */
extern void gst_buffer_pool_config_set_allocator(GstStructure * , GstAllocator * , const GstAllocationParams * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:190 */
extern gboolean gst_buffer_pool_set_config(GstBufferPool * , GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:179 */
extern gboolean gst_buffer_pool_set_active(GstBufferPool * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:176 */
extern GParamSpec * g_param_spec_boolean(const gchar * , const gchar * , const gchar * , gboolean , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:994 */
extern void g_object_class_install_property(GObjectClass * , guint , GParamSpec * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:383 */
extern GParamSpec * g_param_spec_int(const gchar * , const gchar * , const gchar * , gint , gint , gint , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:999 */
extern void gst_element_class_set_static_metadata(GstElementClass * , const gchar * , const gchar * , const gchar * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:667 */
extern GstPadTemplate * gst_static_pad_template_get(GstStaticPadTemplate * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpadtemplate.h:185 */
extern void gst_element_class_add_pad_template(GstElementClass * , GstPadTemplate * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:657 */
extern GstClock * gst_system_clock_obtain(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstsystemclock.h:83 */
extern GstFlowReturn gst_pad_push(GstPad * , GstBuffer * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:956 */
extern gboolean gst_element_register(GstPlugin * , const gchar * , guint , GType );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelementfactory.h:75 */
extern GstDebugCategory * _gst_debug_category_new(const gchar * , guint , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:294 */
extern GType gst_pad_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:828 */
extern gboolean gst_caps_is_fixed(const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:411 */
extern void g_return_if_fail_warning(const char * , const char * , const char * );  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:116 */
extern GstEvent * gst_event_new_caps(GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:482 */
extern gboolean gst_pad_send_event(GstPad * , GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:969 */
extern gboolean gst_pad_push_event(GstPad * , GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:960 */
extern GstCaps * gst_video_info_to_caps(GstVideoInfo * );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-info.h:173 */
extern gboolean gst_video_info_from_caps(GstVideoInfo * , const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-info.h:171 */
extern void gst_event_parse_caps(GstEvent * , GstCaps * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:483 */
extern gboolean gst_pad_event_default(GstPad * , GstObject * , GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:961 */
extern const gchar * g_type_name(GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:669 */
extern void g_log(const gchar * , GLogLevelFlags , const gchar * , ...);  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:97 */
extern void g_value_set_boolean(GValue * , gboolean );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:191 */
extern void g_value_set_int(GValue * , gint );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:194 */
extern gboolean g_value_get_boolean(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:193 */
extern GstFlowReturn gst_buffer_pool_acquire_buffer(GstBufferPool * , GstBuffer * * , GstBufferPoolAcquireParams * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbufferpool.h:202 */
extern gboolean gst_video_frame_map(GstVideoFrame * , GstVideoInfo * , GstBuffer * , GstMapFlags );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-frame.h:79 */
extern guint64 gst_util_uint64_scale(guint64 , guint64 , guint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:67 */
extern void gst_video_frame_unmap(GstVideoFrame * );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-frame.h:83 */
extern gboolean gst_plugin_register_static(gint , gint , const gchar * , const gchar * , GstPluginInitFunc , const gchar * , const gchar * , const gchar * , const gchar * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstplugin.h:301 */
extern void gst_byte_reader_skip_unchecked(GstByteReader * reader, guint nbytes);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:159 */
extern guint8 gst_byte_reader_peek_uint8_unchecked(const GstByteReader * reader);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:182 */
extern const guint8 * gst_byte_reader_peek_data_unchecked(const GstByteReader * reader);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:217 */
extern guint32 __gst_fast_read_swap32(const guint8 * v);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:128 */
extern guint32 gst_byte_reader_peek_uint32_be_unchecked(const GstByteReader * reader);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:191 */
extern guint32 gst_byte_reader_get_uint32_be_unchecked(GstByteReader * reader);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:191 */
extern guint8 gst_byte_reader_get_uint8_unchecked(GstByteReader * reader);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:182 */
extern const guint8 * gst_byte_reader_get_data_unchecked(GstByteReader * reader, guint size);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbytereader.h:223 */
extern int TwcMpegParseUserData(VBIData_t * vbi, unsigned char * ud, int procFlags);  /* ../I2jGstLib/TwcMpeg.c:157 */
extern void ResetFrame(TwcMpegUserData * self);  /* ../I2jGstLib/TwcMpegUserData.c:39 */
extern int vitcDiff(unsigned int vitc1, unsigned int vitc2, int drop);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.h:162 */
extern void TwcMpegUserData_Init(TwcMpegUserData * self, TwcCcQueueSrc * ccQueueSrc);  /* ../I2jGstLib/TwcMpegUserData.c:49 */
extern void TwcMpegUserData_Destroy(TwcMpegUserData * self);  /* ../I2jGstLib/TwcMpegUserData.c:62 */
extern void TwcMpegUserData_Start(TwcMpegUserData * self, GstElement * videoParser);  /* ../I2jGstLib/TwcMpegUserData.c:74 */
extern void TwcMpegUserData_Stop(TwcMpegUserData * self);  /* ../I2jGstLib/TwcMpegUserData.c:88 */
extern gboolean TwcMpegUserData_GetPtsAndVitc(TwcMpegUserData * self, TwcPtsAndVitc * curPtsAndVitc);  /* ../I2jGstLib/TwcMpegUserData.c:231 */
extern void TwcCcQueueSrc_AddVbi(TwcCcQueueSrc * , long long int , VBIData_t * );  /* ../I2jGstLib/TwcCcQueue.h:49 */
extern void g_mutex_free(GMutex * );  /* C:/MinGW/include/glib-2.0/glib/deprecated/gthread.h:273 */
extern void g_signal_emit_by_name(gpointer , const gchar * , ...);  /* C:/MinGW/include/glib-2.0/gobject/gsignal.h:321 */
extern gboolean twc_frame_mux_copy_audio(TwcFrameMux * self, GstBuffer * out_buf, TwcFrameMuxAudioSection * as, int audio_size);  /* ../I2jGstLib/TwcFrameMux.c:1093 */
extern void twc_frame_mux_copy_video(TwcFrameMux * self, GstBuffer * out_buf, GstBuffer * vid_buf);  /* ../I2jGstLib/TwcFrameMux.c:1009 */
extern void twc_frame_mux_handle_dpi_in(TwcFrameMux * self, GstBuffer * out_buf, GstBuffer * dpi_buf);  /* ../I2jGstLib/TwcFrameMux.c:1286 */
extern void twc_frame_mux_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFrameMux.c:320 */
extern void twc_frame_mux_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcFrameMux.c:298 */
extern void TwcFrameMux_SetDebugFlags(TwcFrameMux * self, gint debugFlags);  /* ../I2jGstLib/TwcFrameMux.c:1423 */
extern void twc_frame_mux_class_init(TwcFrameMuxClass * klass);  /* ../I2jGstLib/TwcFrameMux.c:134 */
extern void twc_frame_mux_setup_buffer_pool(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:1368 */
extern GstBuffer * twc_frame_mux_get_buffer(TwcFrameMux * self);  /* ../I2jGstLib/TwcFrameMux.c:1399 */
extern GType twc_frame_mux_get_type(void);  /* ../I2jGstLib/TwcFrameMux.c:106 */
extern void twc_frame_mux_debug_cmd(TwcFrameMux * self, const char * cmd);  /* ../I2jGstLib/TwcFrameMux.c:236 */
extern void TwcFrameMux_SetCcq(TwcFrameMux * self, TwcCcQueueConsumer * ccq);  /* ../I2jGstLib/TwcFrameMux.c:1415 */
extern void twc_frame_mux_install(void);  /* ../I2jGstLib/TwcFrameMux.c:1459 */
extern void gst_pad_set_query_function_full(GstPad * , GstPadQueryFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:990 */
extern void gst_pad_use_fixed_caps(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:869 */
extern GstCollectPads * gst_collect_pads_new(void);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:293 */
extern void gst_collect_pads_set_function(GstCollectPads * , GstCollectPadsFunction , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:296 */
extern void TwcFrameTestData_Init(TwcFrameTestData * );  /* ../I2jGstLib/TwcFrameTestData.h:43 */
extern gboolean gst_audio_info_from_caps(GstAudioInfo * , const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-info.h:124 */
extern GstStructure * gst_caps_get_structure(const GstCaps * , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:393 */
extern gboolean gst_structure_has_name(const GstStructure * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:106 */
extern GParamSpec * g_param_spec_int64(const gchar * , const gchar * , const gchar * , gint64 , gint64 , gint64 , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1027 */
extern GParamSpec * g_param_spec_string(const gchar * , const gchar * , const gchar * , const gchar * , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1072 */
extern GstBuffer * gst_collect_pads_peek(GstCollectPads * , GstCollectData * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:327 */
extern gboolean gst_buffer_map(GstBuffer * , GstMapInfo * , GstMapFlags );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:306 */
extern void gst_buffer_unmap(GstBuffer * , GstMapInfo * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:308 */
extern GstBuffer * gst_collect_pads_pop(GstCollectPads * , GstCollectData * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:328 */
extern int TwcDpiScte35_ParseSpliceInfo(TwcDpiScte35SpliceInfo * , guint8 * );  /* ../I2jGstLib/TwcDpiScte35.h:96 */
extern GstEvent * gst_event_new_segment(const GstSegment * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:486 */
extern VBIData_t * TwcCcQueueConsumer_FindVbi(TwcCcQueueConsumer * , long long int );  /* ../I2jGstLib/TwcCcQueue.h:95 */
extern void TwcFrameTestData_Gen(TwcFrameTestData * , TsiiUserFrameHeader * );  /* ../I2jGstLib/TwcFrameTestData.h:46 */
extern GstBuffer * gst_buffer_new_allocate(GstAllocator * , gsize , GstAllocationParams * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:258 */
extern void gst_query_set_latency(GstQuery * , gboolean , GstClockTime , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:315 */
extern gpointer g_value_get_object(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:514 */
extern gboolean gst_pad_peer_query(GstPad * , GstQuery * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:989 */
extern void gst_query_parse_latency(GstQuery * , gboolean * , GstClockTime * , GstClockTime * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:317 */
extern GstIterator * gst_element_iterate_sink_pads(GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:753 */
extern GstIteratorResult gst_iterator_next(GstIterator * , GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:254 */
extern void gst_iterator_free(GstIterator * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:256 */
extern void gst_iterator_resync(GstIterator * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:255 */
extern gboolean gst_pad_query_default(GstPad * , GstObject * , GstQuery * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:993 */
extern void gst_collect_pads_stop(GstCollectPads * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:323 */
extern void gst_collect_pads_start(GstCollectPads * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:322 */
extern gpointer gst_pad_get_element_private(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:879 */
extern gboolean gst_collect_pads_remove_pad(GstCollectPads * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:319 */
extern gchar * _gst_element_error_printf(const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:771 */
extern GQuark gst_stream_error_quark(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gsterror.h:242 */
extern void gst_element_message_full(GstElement * , GstMessageType , GQuark , gint , gchar * , gchar * , const gchar * , const gchar * , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:773 */
extern GstPad * gst_pad_new_from_template(GstPadTemplate * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:832 */
extern GstCollectData * gst_collect_pads_add_pad(GstCollectPads * , GstPad * , guint , GstCollectDataDestroyNotify , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:316 */
extern void gst_collect_pads_set_waiting(GstCollectPads * , GstCollectData * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:340 */
extern void g_value_set_int64(GValue * , gint64 );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:206 */
extern const gchar * g_value_get_string(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:222 */
extern gint g_value_get_int(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:196 */
extern gboolean twc_cirrus_sink_query(GstBaseSink * bsink, GstQuery * query);  /* ../I2jGstLib/TwcCirrusSink.c:483 */
extern GstFlowReturn twc_cirrus_sink_render(GstBaseSink * bsink, GstBuffer * buf);  /* ../I2jGstLib/TwcCirrusSink.c:294 */
extern void twc_cirrus_sink_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcCirrusSink.c:236 */
extern void twc_cirrus_sink_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcCirrusSink.c:212 */
extern void twc_cirrus_sink_class_init(TwcCirrusSinkClass * klass);  /* ../I2jGstLib/TwcCirrusSink.c:78 */
extern gboolean twc_cirrus_sink_blender_get_frame(TwcCirrusSink * self);  /* ../I2jGstLib/TwcCirrusSink.c:626 */
extern gboolean twc_cirrus_sink_blender_put_frame(TwcCirrusSink * self);  /* ../I2jGstLib/TwcCirrusSink.c:657 */
extern GType twc_cirrus_sink_get_type(void);  /* ../I2jGstLib/TwcCirrusSink.c:41 */
extern gboolean twc_cirrus_sink_blender_open(TwcCirrusSink * self);  /* ../I2jGstLib/TwcCirrusSink.c:557 */
extern gboolean twc_cirrus_sink_blender_start(TwcCirrusSink * self);  /* ../I2jGstLib/TwcCirrusSink.c:584 */
extern void twc_cirrus_sink_blender_close(TwcCirrusSink * self);  /* ../I2jGstLib/TwcCirrusSink.c:612 */
extern void twc_cirrus_sink_debug_cmd(TwcCirrusSink * self, const char * cmd);  /* ../I2jGstLib/TwcCirrusSink.c:145 */
extern void TwcCirrusSink_SetFlashPop(TwcCirrusSink * self, gboolean flashPopMode);  /* ../I2jGstLib/TwcCirrusSink.c:256 */
extern void twc_cirrus_sink_install(void);  /* ../I2jGstLib/TwcCirrusSink.c:702 */
extern GType gst_base_sink_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasesink.h:201 */
extern void gst_base_sink_set_sync(GstBaseSink * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasesink.h:207 */
extern void gst_query_parse_seeking(GstQuery * , GstFormat * , gboolean * , gint64 * , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:339 */
extern void gst_query_set_seeking(GstQuery * , GstFormat , gboolean , gint64 , gint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:335 */
extern GstClockTime gst_base_sink_get_latency(GstBaseSink * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasesink.h:234 */
extern size_t fwrite(const void * * , size_t , size_t , FILE * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:413 */
extern BOOL DeviceIoControl(HANDLE , DWORD , PVOID , DWORD , PVOID , DWORD , PDWORD , POVERLAPPED );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1456 */
extern int fclose(FILE * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:172 */
extern FILE * fopen(const char * , const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:169 */
extern gboolean g_str_has_prefix(const gchar * , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:126 */
extern GstPadProbeReturn aud_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcCirrusOutMgr.c:331 */
extern void twc_cirrus_out_mgr_class_init(TwcCirrusOutMgrClass * klass);  /* ../I2jGstLib/TwcCirrusOutMgr.c:425 */
extern void _set_aud_probe(TwcCirrusOutMgr * self);  /* ../I2jGstLib/TwcCirrusOutMgr.c:367 */
extern GType twc_cirrus_out_mgr_get_type(void);  /* ../I2jGstLib/TwcCirrusOutMgr.c:11 */
extern TwcCirrusOutMgr * twc_cirrus_out_mgr_new(void);  /* ../I2jGstLib/TwcCirrusOutMgr.c:21 */
extern gpointer g_malloc(gsize );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:72 */
extern void TwcCcQueueConsumer_Init(TwcCcQueueConsumer * , TwcCcQueue * );  /* ../I2jGstLib/TwcCcQueue.h:92 */
extern void TwcPcr_driver_close(TwcPcr * self);  /* ../I2jGstLib/TwcPcr.c:209 */
extern void TwcPcr_pcr_received(gpointer callback_data, gint pid, gint64 pcr_ns, gint64 skew_ns);  /* ../I2jGstLib/TwcPcr.c:127 */
extern gboolean TwcPcr_driver_open(TwcPcr * self);  /* ../I2jGstLib/TwcPcr.c:182 */
extern gboolean TwcPcr_driver_put_pcr(TwcPcr * self, gint64 pcr);  /* ../I2jGstLib/TwcPcr.c:222 */
extern void TwcPcr_Init(TwcPcr * self);  /* ../I2jGstLib/TwcPcr.c:62 */
extern void TwcPcr_Start(TwcPcr * self, GstElement * demux, gboolean sendToDriver);  /* ../I2jGstLib/TwcPcr.c:71 */
extern void TwcPcr_SetPid(TwcPcr * self, int pcrPid);  /* ../I2jGstLib/TwcPcr.c:92 */
extern void TwcPcr_SetMasterClock(TwcPcr * self, TwcStreamClock * twcStreamClock);  /* ../I2jGstLib/TwcPcr.c:100 */
extern void TwcPcr_Stop(TwcPcr * self);  /* ../I2jGstLib/TwcPcr.c:108 */
extern void twc_stream_clock_set_skew(TwcStreamClock * , gint64 );  /* ../I2jGstLib/TwcStreamClock.h:58 */
extern void twc_stream_clock_class_init(TwcStreamClockClass * klass);  /* ../I2jGstLib/TwcStreamClock.c:52 */
extern GType twc_stream_clock_get_type(void);  /* ../I2jGstLib/TwcStreamClock.c:37 */
extern TwcStreamClock * twc_stream_clock_new(gchar * name);  /* ../I2jGstLib/TwcStreamClock.c:147 */
extern void twc_stream_clock_set_slave(TwcStreamClock * self, GstClock * slave);  /* ../I2jGstLib/TwcStreamClock.c:172 */
extern void twc_stream_clock_set_slave_control(TwcStreamClock * self, gboolean control_it);  /* ../I2jGstLib/TwcStreamClock.c:180 */
extern void twc_stream_clock_install(void);  /* ../I2jGstLib/TwcStreamClock.c:227 */
extern void g_type_class_add_private(gpointer , gsize );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1251 */
extern GType gst_system_clock_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstsystemclock.h:81 */
extern gpointer g_type_instance_get_private(GTypeInstance * , GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1253 */
extern GType gst_clock_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:454 */
extern void gst_clock_set_calibration(GstClock * , GstClockTime , GstClockTime , GstClockTime , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:461 */
extern void gst_clock_set_timeout(GstClock * , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:474 */
extern gboolean gst_clock_set_master(GstClock * , GstClock * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:471 */
extern int TwcTelnet_Print(TwcTelnet * self, const char * txt);  /* ../I2jGstLib/TwcTelnet.c:129 */
extern DWORD TwcTelnetThread(LPVOID lpParam);  /* ../I2jGstLib/TwcTelnet.c:186 */
extern void TwcTelnet_Init(TwcTelnet * self, short int port, void (*HandleCommand)(unsigned char * , char * ), void (*ConnectStatus)(unsigned char * , gboolean ), unsigned char * clientPtr);  /* ../I2jGstLib/TwcTelnet.c:41 */
extern int TwcTelnet_Start(TwcTelnet * self);  /* ../I2jGstLib/TwcTelnet.c:60 */
extern int TwcTelnet_Printf(TwcTelnet * self, const char * fmt, ...);  /* ../I2jGstLib/TwcTelnet.c:171 */
extern int send(SOCKET , const char * , int , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:549 */
extern int recv(SOCKET , char * , int , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:547 */
extern int WSAGetLastError(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:594 */
extern SOCKET accept(SOCKET , struct sockaddr * , int * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:536 */
extern long unsigned int inet_addr(const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:544 */
extern int bind(SOCKET , const struct sockaddr * , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:537 */
extern int listen(SOCKET , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:546 */
extern int vsprintf(char * , const char * , char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:298 */
extern void TwcLeakCheck_CheckTrap(TwcLeakCheck * self, TwcLeakCheckEntry * ent);  /* ../I2jGstLib/TwcLeakCheck.c:85 */
extern TwcLeakCheckEntry * TwcLeakCheck_FindEntry(TwcLeakCheck * self, gpointer mem, gboolean alloc);  /* ../I2jGstLib/TwcLeakCheck.c:56 */
extern void TwcLeakCheck_DumpOld(TwcLeakCheck * self, gint s_time, gint e_time);  /* ../I2jGstLib/TwcLeakCheck.c:347 */
extern void TwcLeakCheck_Init(TwcLeakCheckEntry * entrys, int max_ents, int delay_secs);  /* ../I2jGstLib/TwcLeakCheck.c:293 */
extern void TwcLeakCheck_OneHz(void);  /* ../I2jGstLib/TwcLeakCheck.c:331 */
extern void TwcLeakCheck_Dump(char * prms);  /* ../I2jGstLib/TwcLeakCheck.c:431 */
extern void * realloc(void * , size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:357 */
extern char * getenv(const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:366 */
extern void g_mem_set_vtable(GMemVTable * );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:252 */
extern void TwcFrameTestData_GenCc(TwcFrameTestData * self, unsigned char * c1, unsigned char * c2);  /* ../I2jGstLib/TwcFrameTestData.c:33 */
extern void TwcCcQueueSrc_Init(TwcCcQueueSrc * self, TwcCcQueue * ccq, gboolean is_master);  /* ../I2jGstLib/TwcCcQueue.c:30 */
extern void TwcCcQueueSrc_Activate(TwcCcQueueSrc * self);  /* ../I2jGstLib/TwcCcQueue.c:40 */
extern void TwcCcQueueSrc_Deactivate(TwcCcQueueSrc * self);  /* ../I2jGstLib/TwcCcQueue.c:63 */
extern void TwcCcQueue_AddVbi(TwcCcQueue * self, long long int pts, VBIData_t * vbiData);  /* ../I2jGstLib/TwcCcQueue.c:190 */
extern void TwcCcQueue_Init(TwcCcQueue * self, int numEnts);  /* ../I2jGstLib/TwcCcQueue.c:143 */
extern void TwcCcQueue_Destroy(TwcCcQueue * self);  /* ../I2jGstLib/TwcCcQueue.c:164 */
extern void TwcCcQueue_Dump(TwcCcQueue * self);  /* ../I2jGstLib/TwcCcQueue.c:176 */
extern VBIData_t * TwcCcQueueConsumer_FindVbiTsm(TwcCcQueueConsumer * self, long long int pts);  /* ../I2jGstLib/TwcCcQueue.c:303 */
extern int vitcSnDiff(unsigned int l, unsigned int r);  /* ../../../../I2JR_libtsii/TwcShm/TwcVitc.h:182 */
extern void twc_gfx_src_class_init(TwcGfxSrcClass * klass);  /* ../I2jGstLib/TwcGfxSrc.c:56 */
extern void gst_base_src_set_format(GstBaseSrc * , GstFormat );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasesrc.h:238 */
extern void gst_base_src_set_live(GstBaseSrc * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasesrc.h:235 */
extern GstCaps * gst_caps_new_simple(const char * , const char * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:370 */
extern GType gst_push_src_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstpushsrc.h:69 */
extern GstBuffer * gst_buffer_new_wrapped_full(GstMemoryFlags , gpointer , gsize , gsize , gsize , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:260 */
extern void twc_gfx_set_alpha(TwcGfxDemux * self, guint32 * rgb, int x, int y, int w, int h, int alpha);  /* ../I2jGstLib/TwcGfxDemux.c:724 */
extern void twc_gfx_demux_class_init(TwcGfxDemuxClass * klass);  /* ../I2jGstLib/TwcGfxDemux.c:120 */
extern GType twc_gfx_demux_get_type(void);  /* ../I2jGstLib/TwcGfxDemux.c:102 */
extern GstFlowReturn twc_gfx_demux_push_video(TwcGfxDemux * self, TwcVizGstFrameHeader * frameHdr);  /* ../I2jGstLib/TwcGfxDemux.c:786 */
extern GstBuffer * twc_gfx_demux_get_vid_buffer(TwcGfxDemux * self, gsize buf_size);  /* ../I2jGstLib/TwcGfxDemux.c:512 */
extern void twc_gfx_demux_setup_vid_buffer_pool(TwcGfxDemux * self, gsize buf_size);  /* ../I2jGstLib/TwcGfxDemux.c:481 */
extern void twc_gfx_draw_ch(TwcGfxDemux * self, guint32 * rgb);  /* ../I2jGstLib/TwcGfxDemux.c:750 */
extern GstFlowReturn twc_gfx_demux_push_audio(TwcGfxDemux * self, TwcVizGstFrameHeader * frameHdr);  /* ../I2jGstLib/TwcGfxDemux.c:1217 */
extern GstBuffer * twc_gfx_demux_get_aud_buffer(TwcGfxDemux * self, gsize buf_size);  /* ../I2jGstLib/TwcGfxDemux.c:568 */
extern void twc_gfx_demux_setup_aud_buffer_pool(TwcGfxDemux * self, gsize buf_size);  /* ../I2jGstLib/TwcGfxDemux.c:537 */
extern void twc_gfx_demux_format_audio(TwcGfxDemux * self, TwcVizGstFrameHeader * frameHdr, int ns, unsigned char * dest_);  /* ../I2jGstLib/TwcGfxDemux.c:880 */
extern GstBuffer * twc_gfx_demux_get_aud_em_buffer(TwcGfxDemux * self, gsize buf_size);  /* ../I2jGstLib/TwcGfxDemux.c:628 */
extern void twc_gfx_demux_setup_em_aud_buffer_pool(TwcGfxDemux * self, gsize buf_size);  /* ../I2jGstLib/TwcGfxDemux.c:597 */
extern void twc_gfx_demux_format_audio_em(TwcGfxDemux * self, TwcVizGstFrameHeader * frameHdr, int ns, unsigned char * dest_);  /* ../I2jGstLib/TwcGfxDemux.c:1181 */
extern void twc_gfx_demux_debug_cmd(TwcGfxDemux * self, const char * cmd_);  /* ../I2jGstLib/TwcGfxDemux.c:209 */
extern void twc_gfx_demux_install(void);  /* ../I2jGstLib/TwcGfxDemux.c:1375 */
extern GParamSpec * gst_param_spec_fraction(const gchar * , const gchar * , const gchar * , gint , gint , gint , gint , gint , gint , GParamFlags );  /* C:/MinGW/include/gstreamer-1.0/gst/gstparamspecs.h:111 */
extern TwcAuxioMixMeta * gst_buffer_add_twc_audio_mix_meta(GstBuffer * );  /* ../I2jGstLib/TwcAudioMixMeta.h:41 */
extern void gst_buffer_resize(GstBuffer * , gssize , gssize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:301 */
extern void g_value_set_string(GValue * , const gchar * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:218 */
extern void gst_value_set_fraction(GValue * , gint , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:461 */
extern gint gst_value_get_fraction_numerator(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:464 */
extern gint gst_value_get_fraction_denominator(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:465 */
extern gboolean gst_structure_get_int(const GstStructure * , const gchar * , gint * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:194 */
extern GType gst_fraction_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:379 */
extern GType gst_bitmask_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:382 */
extern int isprint(int c);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/ctype.h:160 */
extern int _isctype(int , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/ctype.h:66 */
extern int TwcLog_CloseFile(TwcLog * self, FILE * nextFile);  /* ../I2jGstLib/TwcLog.c:321 */
extern void TwcLog_CheckFileRotate(TwcLog * self, SYSTEMTIME * tod);  /* ../I2jGstLib/TwcLog.c:475 */
extern gchar * gst_info_structure_to_string(const GstStructure * s);  /* ../I2jGstLib/TwcLog.c:926 */
extern char * TwcLog_Tod(TwcLog * self, char * p, SYSTEMTIME * tod);  /* ../I2jGstLib/TwcLog.c:592 */
extern char * TwcLog_TimeStamp(TwcLog * self, char * p, long long int time);  /* ../I2jGstLib/TwcLog.c:578 */
extern char * TwcLog_Format(TwcLog * self, char * p, guint opts, long long int gstTime, SYSTEMTIME * tod, GstDebugCategory * category, GstDebugLevel level, const gchar * file, const gchar * function, gint line, GObject * object, GstDebugMessage * message);  /* ../I2jGstLib/TwcLog.c:735 */
extern void TwcLog_HookStdXxx(TwcLog * self, gboolean connected);  /* ../I2jGstLib/TwcLog.c:711 */
extern void TwcLog_PrintOne(TwcLog * self, FILE * file, guint opts, const char * string, int len, long long int gstTime, SYSTEMTIME * tod);  /* ../I2jGstLib/TwcLog.c:602 */
extern FILE * TwcLogStdIo_Start(TwcLogStdIo * self, TwcLog * log, FILE * file_to_hook, GPrintFunc print_func);  /* ../I2jGstLib/TwcLog.c:147 */
extern int TwcLog_GetFileAgeInMins(const char * fn);  /* ../I2jGstLib/TwcLog.c:348 */
extern gchar * gst_debug_print_object(gpointer ptr);  /* ../I2jGstLib/TwcLog.c:935 */
extern void TwcLog_GstHook(GstDebugCategory * category, GstDebugLevel level, const gchar * file, const gchar * function, gint line, GObject * object, GstDebugMessage * message, gpointer user_data);  /* ../I2jGstLib/TwcLog.c:789 */
extern void TwcLog_Init(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:200 */
extern void TwcLog_Config(TwcLog * self, char * filePrefix, guint opts, gint rotationsPerDay);  /* ../I2jGstLib/TwcLog.c:210 */
extern void TwcLog_SetGstClock(TwcLog * self, GstClock * plClock);  /* ../I2jGstLib/TwcLog.c:224 */
extern void TwcLog_FilterByThread(int threadId);  /* ../I2jGstLib/TwcLog.c:236 */
extern void TwcLog_TimerThreadStart(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:523 */
extern void TwcLog_Start(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:247 */
extern void TwcLog_SetExtLogger(TwcLog * self, int (*extLogger)(guint8 * , const char * , ...), guint8 * extLoggerPtr);  /* ../I2jGstLib/TwcLog.c:292 */
extern void TwcLog_End(TwcLog * self);  /* ../I2jGstLib/TwcLog.c:303 */
extern void * memmove(void * , const void * * , size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:39 */
extern gchar * gst_structure_to_string(const GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:223 */
extern char * strstr(const char * , const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:56 */
extern int _read(int , void * , unsigned int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/io.h:369 */
extern BOOL GetFileTime(HANDLE , LPFILETIME , LPFILETIME , LPFILETIME );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1623 */
extern int fprintf(FILE * , const char * , ...);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:293 */
extern void GetLocalTime(LPSYSTEMTIME );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1637 */
extern gchar * g_strconcat(const gchar * , ...);  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:196 */
extern int fflush(FILE * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:171 */
extern const gchar * gst_debug_message_get(GstDebugMessage * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:319 */
extern const gchar * gst_debug_category_get_name(GstDebugCategory * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:357 */
extern DWORD GetCurrentThreadId(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1585 */
extern GType gst_object_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:205 */
extern const GstStructure * gst_message_get_structure(GstMessage * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:408 */
extern const gchar * gst_message_type_get_name(GstMessageType );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:296 */
extern gsize gst_buffer_get_size(GstBuffer * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:300 */
extern const GstStructure * gst_event_get_structure(GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:451 */
extern const gchar * gst_event_type_get_name(GstEventType );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:385 */
extern const gchar * gst_query_type_get_name(GstQueryType );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:190 */
extern const GstStructure * gst_query_get_structure(GstQuery * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:300 */
extern GType gst_tag_list_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gsttaglist.h:184 */
extern GType gst_message_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:294 */
extern GType gst_query_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:196 */
extern gchar * gst_caps_to_string(const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:442 */
extern gchar * gst_tag_list_to_string(const GstTagList * );  /* C:/MinGW/include/gstreamer-1.0/gst/gsttaglist.h:235 */
extern GstDebugLevel gst_debug_category_get_threshold(GstDebugCategory * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:356 */
extern void g_atomic_int_inc(const gint * );  /* C:/MinGW/include/glib-2.0/glib/gatomic.h:36 */
extern GstClockTime gst_util_get_timestamp(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:911 */
extern int setvbuf(FILE * , char * , int , size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:191 */
extern int _pipe(int * , unsigned int , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/io.h:368 */
extern int _dup(int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/io.h:344 */
extern FILE * fdopen(int , const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:524 */
extern int _dup2(int , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/io.h:345 */
extern GPrintFunc g_set_printerr_handler(GPrintFunc );  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:241 */
extern GPrintFunc g_set_print_handler(GPrintFunc );  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:238 */
extern void gst_debug_add_log_function(GstLogFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:332 */
extern guint gst_debug_remove_log_function(GstLogFunction );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:336 */
extern const GstMetaInfo * twc_audio_mix_meta_get_info(void);  /* ../I2jGstLib/TwcAudioMixMeta.c:64 */
extern GType twc_audio_mix_meta_api_get_type(void);  /* ../I2jGstLib/TwcAudioMixMeta.c:48 */
extern GType gst_meta_api_type_register(const gchar * , const gchar * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmeta.h:192 */
extern const GstMetaInfo * gst_meta_register(GType , const gchar * , gsize , GstMetaInitFunction , GstMetaFreeFunction , GstMetaTransformFunction );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmeta.h:196 */
extern GstMeta * gst_buffer_add_meta(GstBuffer * , const GstMetaInfo * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:503 */
extern guint32 calc_crc32(guint8 * data, guint datalen);  /* ../I2jGstLib/mpegtsmux/tsmux/crc.h:48 */
extern int TwcDpiScte35_FormatSpliceInfo(TwcDpiScte35SpliceInfo * self, guint8 * data);  /* ../I2jGstLib/TwcDpiScte35.c:332 */
extern void TwcDpiScte35_DumpSpliceInfo(TwcDpiScte35SpliceInfo * self);  /* ../I2jGstLib/TwcDpiScte35.c:462 */
extern int cmp_ts(TwcAudioMixer * adder, long long int l, long long int r);  /* ../I2jGstLib/TwcAudioMixer.c:1059 */
extern guint gst_live_adder_length_from_duration(TwcAudioMixer * adder, GstClockTime duration);  /* ../I2jGstLib/TwcAudioMixer.c:1036 */
extern guint gst_live_adder_samples_from_duration(TwcAudioMixer * adder, GstClockTime duration);  /* ../I2jGstLib/TwcAudioMixer.c:1048 */
extern void gst_live_adder_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioMixer.c:384 */
extern GstEvent * gst_event_ref(GstEvent * event);  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:405 */
extern void gst_live_adder_class_init(TwcAudioMixerClass * klass);  /* ../I2jGstLib/TwcAudioMixer.c:215 */
extern void reset_pad_private(GstPad * pad);  /* ../I2jGstLib/TwcAudioMixer.c:1836 */
extern GType gst_live_adder_get_type(void);  /* ../I2jGstLib/TwcAudioMixer.c:107 */
extern gboolean check_eos_locked(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:1513 */
extern gboolean forward_event(TwcAudioMixer * adder, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:981 */
extern gboolean gst_live_adder_query_duration(TwcAudioMixer * adder, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:794 */
extern gboolean gst_live_adder_query_position(TwcAudioMixer * adder, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:814 */
extern GstCaps * gst_live_adder_sink_getcaps(TwcAudioMixer * adder, GstPad * pad, GstCaps * filter);  /* ../I2jGstLib/TwcAudioMixer.c:407 */
extern void gst_live_adder_debug_cmd(TwcAudioMixer * self, const char * cmd_);  /* ../I2jGstLib/TwcAudioMixer.c:299 */
extern void gst_live_adder_flush_start(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:566 */
extern gboolean gst_live_adder_setcaps(TwcAudioMixer * adder, GstPad * pad, GstCaps * caps);  /* ../I2jGstLib/TwcAudioMixer.c:472 */
extern void twc_audio_mixer_install(void);  /* ../I2jGstLib/TwcAudioMixer.c:1906 */
extern void gst_pad_set_activatemode_function_full(GstPad * , GstPadActivateModeFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:892 */
extern GCond * g_cond_new(void);  /* C:/MinGW/include/glib-2.0/glib/deprecated/gthread.h:275 */
extern GQueue * g_queue_new(void);  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:74 */
extern GstMiniObject * gst_mini_object_ref(GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:229 */
extern gboolean gst_pad_peer_query_position(GstPad * , GstFormat , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:884 */
extern gboolean gst_pad_peer_query_duration(GstPad * , GstFormat , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:885 */
extern GParamSpec * g_param_spec_uint(const gchar * , const gchar * , const gchar * , guint , guint , guint , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1006 */
extern GParamSpec * g_param_spec_uint64(const gchar * , const gchar * , const gchar * , guint64 , guint64 , guint64 , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1034 */
extern void gst_segment_init(GstSegment * , GstFormat );  /* C:/MinGW/include/gstreamer-1.0/gst/gstsegment.h:186 */
extern gboolean gst_pad_peer_query_accept_caps(GstPad * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:889 */
extern gboolean g_queue_is_empty(GQueue * );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:80 */
extern gboolean gst_pad_pause_task(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:974 */
extern GstEvent * gst_event_new_eos(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:471 */
extern gpointer g_queue_peek_head(GQueue * );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:107 */
extern GstClockID gst_clock_new_single_shot_id(GstClock * , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:489 */
extern GstClockReturn gst_clock_id_wait(GstClockID , GstClockTimeDiff * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:503 */
extern void gst_clock_id_unref(GstClockID );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:497 */
extern gpointer g_queue_pop_head(GQueue * );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:103 */
extern void g_cond_wait(GCond * , GMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:178 */
extern const gchar * gst_flow_get_name(GstFlowReturn );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:180 */
extern GValue * g_value_init(GValue * , GType );  /* C:/MinGW/include/glib-2.0/gobject/gvalue.h:129 */
extern GstIteratorResult gst_iterator_fold(GstIterator * , GstIteratorFoldFunction , GValue * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:263 */
extern void gst_query_parse_position(GstQuery * , GstFormat * , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:306 */
extern void gst_query_set_position(GstQuery * , GstFormat , gint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:305 */
extern void gst_query_parse_duration(GstQuery * , GstFormat * , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:311 */
extern void gst_query_set_duration(GstQuery * , GstFormat , gint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:310 */
extern void g_list_foreach(GList * , GFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/glist.h:100 */
extern void gst_pad_set_element_private(GstPad * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:878 */
extern GList * g_list_remove_all(GList * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/glist.h:76 */
extern gboolean gst_element_remove_pad(GstElement * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:742 */
extern GstMeta * gst_buffer_get_meta(GstBuffer * , GType );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:502 */
extern GstBuffer * gst_buffer_copy_region(GstBuffer * , GstBufferCopyFlags , gsize , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:470 */
extern void g_queue_insert_before(GQueue * , GList * , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:117 */
extern GstMiniObject * gst_mini_object_make_writable(GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:244 */
extern GstBuffer * gst_audio_buffer_clip(GstBuffer * , GstSegment * , gint , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio.h:59 */
extern guint64 gst_segment_to_running_time(const GstSegment * , GstFormat , guint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstsegment.h:189 */
extern void gst_clock_id_unschedule(GstClockID );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:509 */
extern GList * g_queue_peek_head_link(GQueue * );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:139 */
extern void g_cond_broadcast(GCond * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:181 */
extern void g_queue_push_tail(GQueue * , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:98 */
extern GstCaps * gst_pad_peer_query_caps(GstPad * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:888 */
extern GstCaps * gst_caps_intersect(GstCaps * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:429 */
extern GstCaps * gst_pad_get_pad_template_caps(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:942 */
extern void gst_query_parse_caps(GstQuery * , GstCaps * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:470 */
extern void gst_query_set_caps_result(GstQuery * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:472 */
extern void g_value_set_uint(GValue * , guint );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:197 */
extern void g_value_set_uint64(GValue * , guint64 );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:209 */
extern guint g_value_get_uint(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:199 */
extern GstMessage * gst_message_new_latency(GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:495 */
extern gboolean gst_element_post_message(GstElement * , GstMessage * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:764 */
extern void g_cond_free(GCond * );  /* C:/MinGW/include/glib-2.0/glib/deprecated/gthread.h:277 */
extern void g_queue_foreach(GQueue * , GFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:84 */
extern void g_queue_free(GQueue * );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:75 */
extern void g_list_free(GList * );  /* C:/MinGW/include/glib-2.0/glib/glist.h:50 */
extern gint g_atomic_int_add(const gint * , gint );  /* C:/MinGW/include/glib-2.0/glib/gatomic.h:41 */
extern gboolean gst_pad_set_active(GstPad * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:859 */
extern GList * g_list_prepend(GList * , gpointer );  /* C:/MinGW/include/glib-2.0/glib/glist.h:57 */
extern gboolean gst_pad_start_task(GstPad * , GstTaskFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:972 */
extern gboolean gst_pad_stop_task(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:975 */
extern GstIteratorResult gst_iterator_foreach(GstIterator * , GstIteratorForeachFunction , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:266 */
extern void gst_event_parse_segment(GstEvent * , const GstSegment * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:487 */
extern void gst_segment_copy_into(const GstSegment * , GstSegment * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstsegment.h:183 */
extern void twc_udp_sink_class_init(TwcUDPSinkClass * klass);  /* ../I2jGstLib/TwcUDPSink.c:63 */
extern void fillAddr(const char * address, short unsigned int port, struct sockaddr_in * addr);  /* ../I2jGstLib/TwcUDPSink.c:164 */
extern GType twc_udp_sink_get_type(void);  /* ../I2jGstLib/TwcUDPSink.c:45 */
extern void twc_udp_sink_debug_cmd(TwcUDPSink * self, const char * cmd_);  /* ../I2jGstLib/TwcUDPSink.c:283 */
extern void twc_udp_sink_install(void);  /* ../I2jGstLib/TwcUDPSink.c:621 */
extern GstClockTimeDiff gst_base_sink_get_ts_offset(GstBaseSink * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasesink.h:224 */
extern gchar * g_value_dup_string(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:223 */
extern void _update_tx_next(TwcMpegTsMux * self, MpegTsPadData * pad_data, gint64 now, int burst);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:2332 */
extern void mpegtsmux_format_dpi_packet(TwcMpegTsMux * mux, TsMuxOutBuf * out_buf, int ndx);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1546 */
extern MpegTsPadData * MpegTsMux_PerfGetVideo(TwcMpegTsMux * mux, int inst);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1772 */
extern int mpegtsmux_AudioAuPerPesForEsRate(int bps_);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1861 */
extern void mpegtsmux_update_stream_common(TwcMpegTsMux * mux, MpegTsPadData * ts_data, GstStructure * s);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:777 */
extern GstFlowReturn mpegtsmux_update_stream(TwcMpegTsMux * mux, MpegTsPadData * ts_data, GstCaps * caps);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:811 */
extern GstBuffer * gst_buffer_ref(GstBuffer * buf);  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:331 */
extern gboolean gst_buffer_replace(GstBuffer * * obuf, GstBuffer * nbuf);  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:464 */
extern GstFlowReturn mpegtsmux_clip_inc_running_time(GstCollectPads * pads, GstCollectData * cdata, GstBuffer * buf, GstBuffer * * outbuf, gpointer user_data);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1304 */
extern void alloc_packet_cb(TsMuxOutBuf * * _buf, void * user_data);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:3027 */
extern void stream_data_free(StreamData * data);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:196 */
extern void mpegtsmux_class_init(TwcMpegTsMuxClass * klass);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:216 */
extern void mpegtsmux_pad_reset(MpegTsPadData * pad_data);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:360 */
extern GType mpegtsmux_get_type(void);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:177 */
extern void gst_mpegtsmux_debug_cmd(TwcMpegTsMux * self, const char * cmd_);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:457 */
extern GstFlowReturn mpegtsmux_create_streams(TwcMpegTsMux * mux);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:991 */
extern GstFlowReturn mpegtsmux_create_stream(TwcMpegTsMux * mux, MpegTsPadData * ts_data);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:846 */
extern void mpegtsdemux_prepare_srcpad(TwcMpegTsMux * mux);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:3080 */
extern void mpegtsmux_sort_cp(TwcMpegTsMux * self);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1676 */
extern GstFlowReturn mpegtsmux_handle_dpi_packet(TwcMpegTsMux * mux, MpegTsPadData * pad_data, GstBuffer * dpi_buf);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1388 */
extern void HexDump(guint8 * d, int len);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1365 */
extern void mpegtsmux_fix_timestamps(TwcMpegTsMux * self, MpegTsPadData * pad_data, GstBuffer * buf);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1974 */
extern StreamData * stream_data_new(TwcMpegTsMux * mux, MpegTsPadData * pad_data, GstBuffer * buffer);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:180 */
extern void mpegtsmux_pesh_push(TwcMpegTsMux * self, MpegTsPadData * pad_data, GstClockTime dts, int len);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:2230 */
extern int mpegtsmux_vitc_for_gsttime(long long int gsttime);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1514 */
extern gboolean MpegTsMux_PerfReady(TwcMpegTsMux * self);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1764 */
extern MpegTsPadData * MpegTsMux_PerfGetAudio(TwcMpegTsMux * mux, int inst);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1789 */
extern void mpegtsmux_set_max_aud_tx_burst(int pkts_);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1806 */
extern void mpegtsmux_set_max_vid_tx_burst(int pkts_);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1814 */
extern void mpegtsmux_vid_fixed_overhead(int bps);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1822 */
extern void mpegtsmux_vid_variable_overhead(int pct10);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1830 */
extern gboolean mpegtsmux_set_bps(TwcMpegTsMux * self, int pid, int bps);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1838 */
extern int mpegtsmux_VideoBpsForTsBps(int bps_);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:1921 */
extern void TwcMpegTsMux_SetCcq(TwcMpegTsMux * self, TwcCcQueue * masterCcq);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:2221 */
extern void twc_mpegtsmux_install(void);  /* ../I2jGstLib/mpegtsmux/mpegtsmux.c:3167 */
extern gboolean gst_mini_object_replace(GstMiniObject * * , GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:256 */
extern GParamSpec * g_param_spec_boxed(const gchar * , const gchar * , const gchar * , GType , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1082 */
extern const gchar * gst_structure_get_string(const GstStructure * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:212 */
extern void tsmux_free(TsMux * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:205 */
extern void g_rec_mutex_lock(GRecMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:172 */
extern void g_rec_mutex_unlock(GRecMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:174 */
extern TsMux * tsmux_new(void);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:204 */
extern void tsmux_set_write_func(TsMux * , TsMuxWriteFunc , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:208 */
extern void tsmux_set_alloc_func(TsMux * , TsMuxAllocFunc , void * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:209 */
extern void gst_collect_pads_set_event_function(GstCollectPads * , GstCollectPadsEventFunction , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:302 */
extern void gst_collect_pads_set_clip_function(GstCollectPads * , GstCollectPadsClipFunction , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:311 */
extern GstObject * gst_object_get_parent(GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:213 */
extern guint16 tsmux_get_new_pid(TsMux * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:212 */
extern TsMuxStream * tsmux_find_stream(TsMux * , guint16 );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:222 */
extern void gst_structure_free(GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:102 */
extern void gst_value_set_structure(GValue * , const GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:457 */
extern const GstStructure * gst_value_get_structure(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:456 */
extern GstStructure * gst_structure_copy(const GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:99 */
extern void tsmux_set_pmt_interval(TsMuxProgram * , guint );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:217 */
extern void tsmux_set_pat_interval(TsMux * , guint );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:210 */
extern guint64 g_value_get_uint64(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:211 */
extern gboolean gst_collect_pads_event_default(GstCollectPads * , GstCollectData * , GstEvent * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:350 */
extern int memcmp(const void * * , const void * * , size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:37 */
extern void tsmux_stream_add_data(TsMuxStream * , guint8 * , guint , void * , gint64 , gint64 , gboolean );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:233 */
extern void tsmux_program_set_pcr_stream(TsMuxProgram * , TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:225 */
extern gint tsmux_stream_bytes_avail(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:245 */
extern gboolean tsmux_stream_get_data(TsMuxStream * , guint8 * , guint );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:247 */
extern gboolean tsmux_write_stream_packet(TsMux * , TsMuxStream * , long long int , gboolean );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:228 */
extern gboolean tsmux_stream_at_pes_start(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:241 */
extern guint64 tsmux_stream_get_pts(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:249 */
extern const gchar * gst_structure_get_name(const GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:104 */
extern const GValue * gst_structure_get_value(const GstStructure * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:157 */
extern gpointer g_value_get_boxed(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gboxed.h:84 */
extern TsMuxStream * tsmux_create_stream(TsMux * , TsMuxStreamType , guint16 );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:221 */
extern void tsmux_stream_set_buffer_release_func(TsMuxStream * , TsMuxStreamBufferReleaseFunc );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:228 */
extern void tsmux_program_add_stream(TsMuxProgram * , TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:224 */
extern GSList * g_slist_prepend(GSList * , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:56 */
extern gboolean gst_structure_has_field(const GstStructure * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:184 */
extern TsMuxProgram * tsmux_program_new(TsMux * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.h:215 */
extern void g_slist_free(GSList * );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:49 */
extern void gst_buffer_copy_into(GstBuffer * , GstBuffer * , GstBufferCopyFlags , gsize , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:417 */
extern gsize gst_buffer_fill(GstBuffer * , gsize , gconstpointer , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:285 */
extern GstBuffer * mpegtsmux_prepare_teletext(GstBuffer * buf, MpegTsPadData * pad_data, TwcMpegTsMux * mux);  /* ../I2jGstLib/mpegtsmux/mpegtsmux_ttxt.c:101 */
extern void tsmux_put16(guint8 * * pos, guint16 val);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:155 */
extern gboolean tsmux_packet_out(TsMux * mux, TsMuxOutBuf * buf, gint64 pcr);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:476 */
extern gboolean tsmux_get_buffer(TsMux * mux, TsMuxOutBuf * * buf);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:460 */
extern void tsmux_write_section_hdr(guint8 * pos, guint8 table_id, guint16 len, guint16 id, guint8 version, guint8 section_nr, guint8 last_section_nr);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:1055 */
extern void tsmux_put32(guint8 * * pos, guint32 val);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:162 */
extern gboolean tsmux_write_adaptation_field(guint8 * buf, TsMuxPacketInfo * pi, guint8 min_length, guint8 * written);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:550 */
extern guint tsmux_get_pat_interval(TsMux * mux);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:213 */
extern void tsmux_program_free(TsMuxProgram * program);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:977 */
extern guint tsmux_get_pmt_interval(TsMuxProgram * program);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:320 */
extern gboolean tsmux_write_pat(TsMux * mux);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:1076 */
extern gboolean tsmux_write_pmt(TsMux * mux, TsMuxProgram * program);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmux.c:1136 */
extern void g_assertion_message_expr(const char * , const char * , int , const char * , const char * );  /* C:/MinGW/include/glib-2.0/glib/gtestutils.h:196 */
extern gpointer g_slice_alloc0(gsize );  /* C:/MinGW/include/glib-2.0/glib/gslice.h:34 */
extern gchar * g_array_free(GArray * , gboolean );  /* C:/MinGW/include/glib-2.0/glib/garray.h:78 */
extern void g_slice_free1(gsize , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gslice.h:37 */
extern void tsmux_stream_free(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:224 */
extern GArray * g_array_sized_new(gboolean , gboolean , guint , guint );  /* C:/MinGW/include/glib-2.0/glib/garray.h:74 */
extern GArray * g_array_append_vals(GArray * , gconstpointer , guint );  /* C:/MinGW/include/glib-2.0/glib/garray.h:83 */
extern void tsmux_stream_pcr_unref(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:238 */
extern void tsmux_stream_pcr_ref(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:237 */
extern guint16 tsmux_stream_get_pid(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:226 */
extern TsMuxStream * tsmux_stream_new(guint16 , TsMuxStreamType );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:223 */
extern void tsmux_stream_get_es_descrs(TsMuxStream * , guint8 * , guint16 * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:242 */
extern gboolean tsmux_stream_is_pcr(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:239 */
extern gboolean tsmux_stream_initialize_pes_packet(TsMuxStream * );  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.h:246 */
extern void tsmux_stream_find_pts_dts_within(TsMuxStream * stream, guint bound, gint64 * pts, gint64 * dts);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:543 */
extern guint8 tsmux_stream_pes_header_length(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:507 */
extern gint _tsmux_stream_bytes_avail(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:330 */
extern gint tsmux_stream_bytes_in_buffer(TsMuxStream * stream);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:367 */
extern void tsmux_stream_write_pes_header(TsMuxStream * stream, guint8 * data);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxstream.c:575 */
extern void tsmux_put_ts(guint8 * * pos, guint8 id, gint64 ts);  /* ../I2jGstLib/mpegtsmux/tsmux/tsmuxcommon.h:171 */
extern GList * g_list_delete_link(GList * , GList * );  /* C:/MinGW/include/glib-2.0/glib/glist.h:80 */
extern gpointer g_slice_alloc(gsize );  /* C:/MinGW/include/glib-2.0/glib/gslice.h:33 */
extern GList * g_list_append(GList * , gpointer );  /* C:/MinGW/include/glib-2.0/glib/glist.h:55 */
extern TwcNetIfs * TwcNetIfs_Init(TwcNetIfs * self);  /* ../I2jGstLib/TwcNetIf.c:32 */
extern void TwcNetIfs_Destroy(TwcNetIfs * self);  /* ../I2jGstLib/TwcNetIf.c:75 */
extern void TwcNetIfs_Dump(TwcNetIfs * self);  /* ../I2jGstLib/TwcNetIf.c:85 */
extern TwcNetIf * TwcNetIfs_FindByFriendlyName(TwcNetIfs * self, gchar * name);  /* ../I2jGstLib/TwcNetIf.c:182 */
extern gchar * TwcNetIf_GetIpV4Addr(TwcNetIf * self_);  /* ../I2jGstLib/TwcNetIf.c:234 */
extern gchar * TwcNetIf_GetIfIndex(TwcNetIf * self_);  /* ../I2jGstLib/TwcNetIf.c:261 */
extern void TwcNetIfs_ConvertNetIfFriendlyName(TwcNetIfs * netifs, gchar * * str, gchar * * ifIndex);  /* ../I2jGstLib/TwcNetIf.c:204 */
extern ULONG GetAdaptersAddresses(ULONG , ULONG , PVOID , PIP_ADAPTER_ADDRESSES , PULONG );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/iphlpapi.h:34 */
extern int __builtin_putchar(int );  /* <built-in>:0 */
extern size_t mbstowcs(wchar_t * , const char * , size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:349 */
extern int wcscmp(const wchar_t * , const wchar_t * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:128 */
extern void TwcH264Sei_Init(TwcH264Sei * self, TwcCcQueueSrc * ccQueueSrc);  /* ../I2jGstLib/TwcH264Sei.c:45 */
extern void TwcH264Sei_Destroy(TwcH264Sei * self);  /* ../I2jGstLib/TwcH264Sei.c:58 */
extern void TwcH264Sei_Start(TwcH264Sei * self, GstElement * videoParser);  /* ../I2jGstLib/TwcH264Sei.c:70 */
extern void TwcH264Sei_Stop(TwcH264Sei * self);  /* ../I2jGstLib/TwcH264Sei.c:89 */
extern gboolean TwcH264Sei_GetPtsAndVitc(TwcH264Sei * self, TwcPtsAndVitc * curPtsAndVitc);  /* ../I2jGstLib/TwcH264Sei.c:238 */
extern void TwcDecodeBinPadTypeAndPidFromName(gchar * name, TwcDecodeBinPt * padType, int * pid);  /* ../I2jGstLib/TwcDecodeBin.c:14 */
extern int g_strcmp0(const char * , const char * );  /* C:/MinGW/include/glib-2.0/glib/gtestutils.h:79 */
extern void gst_tag_list_unref(GstTagList * taglist);  /* C:/MinGW/include/gstreamer-1.0/gst/gsttaglist.h:411 */
extern GstPad * gst_input_selector_get_linked_pad(TwcInputSelector * sel, GstPad * pad, gboolean strict);  /* ../I2jGstLib/TwcInputSelector.c:1565 */
extern void gst_input_selector_class_init(TwcInputSelectorClass * klass);  /* ../I2jGstLib/TwcInputSelector.c:1263 */
extern GType gst_input_selector_sync_mode_get_type(void);  /* ../I2jGstLib/TwcInputSelector.c:67 */
extern void gst_selector_pad_class_init(TwcSelectorPadClass * klass);  /* ../I2jGstLib/TwcInputSelector.c:281 */
extern gboolean gst_input_selector_wait(TwcInputSelector * self, TwcSelectorPad * pad);  /* ../I2jGstLib/TwcInputSelector.c:676 */
extern gboolean gst_input_selector_wait_running_time(TwcInputSelector * sel, TwcSelectorPad * selpad, GstBuffer * buf);  /* ../I2jGstLib/TwcInputSelector.c:689 */
extern void gst_selector_pad_cache_buffer(TwcSelectorPad * selpad, GstBuffer * buffer);  /* ../I2jGstLib/TwcInputSelector.c:444 */
extern GstSelectorPadCachedBuffer * gst_selector_pad_new_cached_buffer(TwcSelectorPad * selpad, GstBuffer * buffer);  /* ../I2jGstLib/TwcInputSelector.c:426 */
extern void gst_input_selector_cleanup_old_cached_buffers(TwcInputSelector * sel, GstPad * pad);  /* ../I2jGstLib/TwcInputSelector.c:877 */
extern void gst_selector_pad_free_cached_buffer(GstSelectorPadCachedBuffer * cached_buffer);  /* ../I2jGstLib/TwcInputSelector.c:436 */
extern void gst_input_selector_reset(TwcInputSelector * sel);  /* ../I2jGstLib/TwcInputSelector.c:1830 */
extern void gst_selector_pad_reset(TwcSelectorPad * pad);  /* ../I2jGstLib/TwcInputSelector.c:408 */
extern void gst_selector_pad_free_cached_buffers(TwcSelectorPad * selpad);  /* ../I2jGstLib/TwcInputSelector.c:461 */
extern gboolean gst_input_selector_is_active_sinkpad(TwcInputSelector * sel, GstPad * pad);  /* ../I2jGstLib/TwcInputSelector.c:1715 */
extern gboolean gst_object_replace(GstObject * * , GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:226 */
extern GstPad * gst_pad_new(const gchar * , GstPadDirection );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:831 */
extern void gst_pad_set_iterate_internal_links_function_full(GstPad * , GstPadIterIntLinkFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:978 */
extern void g_mutex_init(GMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:155 */
extern void g_cond_init(GCond * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:176 */
extern gulong g_signal_connect_data(gpointer , const gchar * , GCallback , gpointer , GClosureNotify , GConnectFlags );  /* C:/MinGW/include/glib-2.0/gobject/gsignal.h:368 */
extern GType g_enum_register_static(const gchar * , const GEnumValue * );  /* C:/MinGW/include/glib-2.0/gobject/genums.h:245 */
extern GParamSpec * g_param_spec_object(const gchar * , const gchar * , const gchar * , GType , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1096 */
extern GParamSpec * g_param_spec_enum(const gchar * , const gchar * , const gchar * , GType , gint , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1046 */
extern guint g_signal_new(const gchar * , GType , GSignalFlags , guint , GSignalAccumulator , gpointer , GSignalCMarshaller , GType , guint , ...);  /* C:/MinGW/include/glib-2.0/gobject/gsignal.h:285 */
extern gpointer g_value_dup_object(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:515 */
extern GValue * g_value_reset(GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvalue.h:133 */
extern GstClockTime gst_element_get_base_time(GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:732 */
extern GstClock * gst_element_get_clock(GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:729 */
extern gpointer g_queue_pop_nth(GQueue * , guint );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:105 */
extern gboolean g_queue_remove(GQueue * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:113 */
extern guint g_slist_length(GSList * );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:95 */
extern gpointer g_queue_peek_nth(GQueue * , guint );  /* C:/MinGW/include/glib-2.0/glib/gqueue.h:109 */
extern void g_object_notify(GObject * , const gchar * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:439 */
extern void gst_pad_sticky_events_foreach(GstPad * , GstPadStickyEventsForeachFunction , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:885 */
extern void g_value_set_object(GValue * , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:512 */
extern void g_value_set_enum(GValue * , gint );  /* C:/MinGW/include/glib-2.0/gobject/genums.h:232 */
extern gint g_value_get_enum(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/genums.h:234 */
extern void g_mutex_clear(GMutex * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:156 */
extern void g_cond_clear(GCond * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:177 */
extern void g_value_unset(GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvalue.h:134 */
extern GList * g_list_find(GList * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/glist.h:88 */
extern gpointer gst_object_ref(gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:221 */
extern GstIterator * gst_iterator_new_single(GType , const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:248 */
extern void g_value_set_boxed(GValue * , gconstpointer );  /* C:/MinGW/include/glib-2.0/gobject/gboxed.h:75 */
extern void gst_event_set_seqnum(GstEvent * , guint32 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:458 */
extern void gst_event_parse_tag(GstEvent * , GstTagList * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:492 */
extern GstTagList * gst_tag_list_merge(const GstTagList * , const GstTagList * , GstTagMergeMode );  /* C:/MinGW/include/gstreamer-1.0/gst/gsttaglist.h:246 */
extern void gst_event_copy_segment(GstEvent * , GstSegment * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:488 */
extern guint32 gst_event_get_seqnum(GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:457 */
extern void TwcPrcMgr_Pq_Print(TwcPrcMgr * self);  /* ../I2jGstLib/prc/TwcPrcMgr.c:85 */
extern void TwcPrcMgr_Sq_Print(TwcPrcMgr * self);  /* ../I2jGstLib/prc/TwcPrcMgr.c:202 */
extern gint64 VitcToPts(gint32 vitc, TwcVizGstTimestamp * ts);  /* ../I2jGstLib/prc/TwcPrcMgr.c:682 */
extern struct TwcPrcSchedItem_ * TwcPrcMgr_Pq_Find(TwcPrcMgr * self, gint id, gint state);  /* ../I2jGstLib/prc/TwcPrcMgr.c:28 */
extern const char * TwcPrcMgr_TwcPrcMgrState_String(TwcPrcMgrState state);  /* ../I2jGstLib/prc/TwcPrcMgr.c:605 */
extern struct TwcPrcSchedItem_ * TwcPrcMgr_Sq_Find(TwcPrcMgr * self, gint id, gint state);  /* ../I2jGstLib/prc/TwcPrcMgr.c:172 */
extern void TwcPrcMgr_Sq_Finish(TwcPrcMgr * self, struct TwcPrcSchedItem_ * si, const char * msg);  /* ../I2jGstLib/prc/TwcPrcMgr.c:227 */
extern void TwcPrcSchedItem_Free(struct TwcPrcSchedItem_ * self);  /* ../I2jGstLib/prc/TwcPrcMgr.c:13 */
extern void TwcPrcMgr_Pq_Remove_Stale(TwcPrcMgr * self, gint64 now);  /* ../I2jGstLib/prc/TwcPrcMgr.c:110 */
extern DWORD TwcPrcMgr_ServiceThread(LPVOID lpParam);  /* ../I2jGstLib/prc/TwcPrcMgr.c:362 */
extern struct TwcPrcSchedItem_ * TwcPrcMgr_Pq_FindOrAlloc(TwcPrcMgr * self, gint id, gint state);  /* ../I2jGstLib/prc/TwcPrcMgr.c:59 */
extern void TwcPrcMgr_Sq_InsertByTime(TwcPrcMgr * self, struct TwcPrcSchedItem_ * it);  /* ../I2jGstLib/prc/TwcPrcMgr.c:140 */
extern void TwcPrcMgr_Init(TwcPrcMgr * self);  /* ../I2jGstLib/prc/TwcPrcMgr.c:557 */
extern void TwcPrcMgr_Start(TwcPrcMgr * self);  /* ../I2jGstLib/prc/TwcPrcMgr.c:569 */
extern void TwcPrcMgr_SetGstClock(TwcPrcMgr * self, GstClock * plClock);  /* ../I2jGstLib/prc/TwcPrcMgr.c:589 */
extern void TwcPrcMgr_SetTraceFlags(TwcPrcMgr * self, int traceFlags);  /* ../I2jGstLib/prc/TwcPrcMgr.c:597 */
extern void TwcPrcMgr_PrintStatus(TwcPrcMgr * self);  /* ../I2jGstLib/prc/TwcPrcMgr.c:620 */
extern int TwcPrcMgr_SchedByTs(TwcPrcMgr * self, gchar * filePath, gint64 start_ts, gint64 stop_ts, TwcShmRpcFilePlayerFmt fmt, TwcShmRpcFilePlayerEnc enc, int bcstPgm);  /* ../I2jGstLib/prc/TwcPrcMgr.c:649 */
extern int TwcPrcMgr_SchedByVitc(TwcPrcMgr * self, gchar * filePath, guint32 start_vitc, guint32 stop_vitc, TwcShmRpcFilePlayerFmt fmt, TwcShmRpcFilePlayerEnc enc, int bcstPgm);  /* ../I2jGstLib/prc/TwcPrcMgr.c:702 */
extern int TwcPrcMgr_SchedByPlayRq(TwcPrcMgr * self, TwcShmRpcPlayFileRqInfo * rq);  /* ../I2jGstLib/prc/TwcPrcMgr.c:738 */
extern int TwcPrcMgr_Cancel(TwcPrcMgr * self, guint32 id);  /* ../I2jGstLib/prc/TwcPrcMgr.c:835 */
extern int TwcPrcPlayer_Init(TwcPrcPlayer * );  /* ../I2jGstLib/prc/TwcPrcPlayer.h:133 */
extern int TwcPrcPlayer_Start(TwcPrcPlayer * , gint64 , gint64 , gchar * );  /* ../I2jGstLib/prc/TwcPrcPlayer.h:142 */
extern TwcPrcPlayer_State TwcPrcPlayer_GetState(TwcPrcPlayer * );  /* ../I2jGstLib/prc/TwcPrcPlayer.h:139 */
extern int TwcPrcPlayer_Destroy(TwcPrcPlayer * );  /* ../I2jGstLib/prc/TwcPrcPlayer.h:136 */
extern int TwcPrcPlayer_Stop(TwcPrcPlayer * , gint64 );  /* ../I2jGstLib/prc/TwcPrcPlayer.h:145 */
extern TwcCcQueueSrc * _GetBcstCcQueueSrc(TwcPrcPlayer * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:8 */
extern GstPadProbeReturn pr_blocking_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:225 */
extern void TwcPrcPlayerStream_Destroy2(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:439 */
extern const char * TwcPrcPlayer_State_String(TwcPrcPlayer_State s);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:464 */
extern void TwcPrcPlayerStream_Init(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:274 */
extern TwcPrcPlayer_State TwcPrcPlayerStream_GetState(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:282 */
extern void TwcPrcPlayerStream_Block(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:357 */
extern void TwcPrcPlayerStream_Connect(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:373 */
extern int TwcPrcPlayerStream_Stop(TwcPrcPlayerStream * self, gint64 stop_ts);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:413 */
extern void TwcPrcPlayerStream_Destroy1(TwcPrcPlayerStream * self);  /* ../I2jGstLib/prc/TwcPrcPlayer.c:430 */
extern void gst_event_parse_qos(GstEvent * , GstQOSType * , gdouble * , GstClockTimeDiff * , GstClockTime * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:512 */
extern void gst_event_parse_stream_start(GstEvent * , const gchar * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:462 */
extern void g_object_get(gpointer , const gchar * , ...);  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:417 */
extern gboolean gst_pad_unlink(GstPad * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:937 */
extern TwcFileDecodeBin * twc_file_decode_bin_new(...);  /* ../I2jGstLib/TwcFileDecodeBin.h:108 */
extern GstStateChangeReturn gst_element_set_state(GstElement * , GstState );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:787 */
extern GType gst_bin_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstbin.h:176 */
extern void gst_bin_remove_many(GstBin * , GstElement * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:897 */
extern void twc_file_decode_bin_destroy(TwcFileDecodeBin * );  /* ../I2jGstLib/TwcFileDecodeBin.h:111 */
extern void TwcOs_PrintMemoryInfo(DWORD );  /* ../I2jGstLib/TwcOs.h:11 */
extern gboolean twc_file_decode_bin_open(TwcFileDecodeBin * );  /* ../I2jGstLib/TwcFileDecodeBin.h:123 */
extern int TwcAc3EncConfig_SetEncBitRate(TwcAc3EncConfig * cfg, int bps);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:172 */
extern void TwcAc3EncConfig_SetDefaults(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:28 */
extern void TwcAc3EncConfig_SetCertificationDefaults(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:88 */
extern int TwcAc3EncConfig_SetSampleRate(TwcAc3EncConfig * cfg, int bps);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:112 */
extern int TwcAc3EncConfig_GetSampleRate(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:137 */
extern int TwcAc3EncConfig_GetEncBitRate(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:188 */
extern void TwcAc3EncConfig_FixBadBitRate(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:218 */
extern int TwcAc3EncConfig_GetEncChans(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:227 */
extern int TwcAc3EncConfig_GetEncOutBytes(TwcAc3EncConfig * cfg);  /* ../I2jGstLib/DolbyEncoder/TwcAc3EncConfig.c:260 */
extern void TwcAc3Enc_Init(TwcAc3Enc * self);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:48 */
extern int TwcAc3Enc_Start(TwcAc3Enc * self);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:58 */
extern int TwcAc3Enc_Stop(TwcAc3Enc * self);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:152 */
extern void TwcAc3Enc_BuildSipPrms(TwcAc3Enc * self);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:176 */
extern void TwcAc3Enc_BigFrame(TwcAc3Enc * self);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:629 */
extern void TwcAc3Enc_SmallFrame(TwcAc3Enc * self);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:638 */
extern int TwcAc3Enc_Encode(TwcAc3Enc * self, int num_chans, int * pcm_off, int fmt, guint8 * pcm, guint8 * ac3, int * nwords);  /* ../I2jGstLib/DolbyEncoder/TwcAc3Enc.c:650 */
extern GstCaps * gst_dby_enc_make_src_caps(GstDbyEnc * dbyenc, GstAudioInfo * info);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:624 */
extern void gst_dby_enc_setup_buffer_pool(GstDbyEnc * self, gsize buf_size, GstCaps * caps);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:732 */
extern void gst_dby_enc_class_init(GstDbyEncClass * klass);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:243 */
extern void gst_dby_enc_install_properties(GstDbyEncClass * klass);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1564 */
extern GType bitstream_mode_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1193 */
extern GType cmixlevel_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1216 */
extern GType surmixlevel_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1233 */
extern GType dsurmmode_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1251 */
extern GType roomtype_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1268 */
extern GType dmixmode_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1285 */
extern GType lxrxcmixlevel_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1306 */
extern GType lxrxsmixlevel_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1329 */
extern GType dsurexmmode_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1349 */
extern GType dheadphonemode_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1366 */
extern GType adconvtype_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1383 */
extern GType drcopt_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1399 */
extern GType samprateopt_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1447 */
extern GType codingmodeopt_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1466 */
extern GType audbwcode_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1496 */
extern GType couplingopt_enum_get_type(void);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1528 */
extern void gst_dby_enc_add_chanmap_caps(GstCaps * caps, GstStructure * s, const DbyChanMapEnt * cm);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:345 */
extern void gst_dby_enc_debug_cmd(GstDbyEnc * self, const char * cmd_);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:1010 */
extern gboolean gst_dby_enc_udpate_src_caps(GstDbyEnc * dbyenc, GstAudioInfo * info);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:660 */
extern GstBuffer * gst_dby_enc_get_buffer(GstDbyEnc * self, gsize buf_size);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:762 */
extern gboolean gst_dby_enc_set_src_caps(GstDbyEnc * dbyenc, GstAudioInfo * info);  /* ../I2jGstLib/DolbyEncoder/gstdbyenc.c:644 */
extern GType gst_audio_encoder_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:222 */
extern gboolean gst_audio_channel_positions_to_mask(const GstAudioChannelPosition * , gint , gboolean , guint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-channels.h:152 */
extern guint64 gst_util_uint64_scale_int(guint64 , gint , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:71 */
extern void gst_audio_encoder_set_latency(GstAudioEncoder * , GstClockTime , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:263 */
extern GstAudioInfo * gst_audio_encoder_get_audio_info(GstAudioEncoder * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:241 */
extern GType gst_value_list_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:380 */
extern void gst_value_list_append_value(GValue * , const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:395 */
extern void gst_structure_take_value(GstStructure * , const gchar * , GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:120 */
extern void gst_structure_set(GstStructure * , const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:123 */
extern void gst_caps_append_structure(GstCaps * , GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:385 */
extern void g_value_set_static_string(GValue * , const gchar * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:220 */
extern GstStructure * gst_structure_new_empty(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:88 */
extern GstCaps * gst_caps_new_empty(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:367 */
extern gboolean gst_pad_has_current_caps(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:946 */
extern GstCaps * gst_audio_encoder_proxy_getcaps(GstAudioEncoder * , GstCaps * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:228 */
extern gchar * TwcGstUtil_GetProperty(GstElement * , const gchar * );  /* ../I2jGstLib/TwcGstUtil.h:19 */
extern void gst_buffer_set_size(GstBuffer * , gssize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:302 */
extern GstFlowReturn gst_audio_encoder_finish_frame(GstAudioEncoder * , GstBuffer * , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:224 */
extern int TwcA52b_ParseBsi(unsigned char * , TwcA52b_bsi_t * , int );  /* ../I2jGstLib/TwcA52b.h:92 */
extern void g_value_take_string(GValue * , gchar * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:246 */
extern gboolean gst_audio_encoder_set_output_format(GstAudioEncoder * , GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:232 */
extern void gst_audio_encoder_set_frame_samples_min(GstAudioEncoder * , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:245 */
extern void gst_audio_encoder_set_frame_samples_max(GstAudioEncoder * , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:249 */
extern void gst_audio_encoder_set_hard_min(GstAudioEncoder * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:292 */
extern void gst_audio_encoder_set_frame_max(GstAudioEncoder * , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudioencoder.h:253 */
extern void xml_text(GMarkupParseContext * context, const gchar * text, gsize text_len, gpointer user_data, GError * * error);  /* ../I2jGstLib/TwcCirrusMon.c:283 */
extern void xml_start_element(GMarkupParseContext * context, const gchar * element_name, const gchar * * attribute_names, const gchar * * attribute_values, gpointer user_data, GError * * error);  /* ../I2jGstLib/TwcCirrusMon.c:210 */
extern void xmlParse(TwcCirrusMon * self, const char * xml_text, int xml_len);  /* ../I2jGstLib/TwcCirrusMon.c:352 */
extern DWORD TwcCirrusMonThread(LPVOID lpParam);  /* ../I2jGstLib/TwcCirrusMon.c:381 */
extern void TwcCirrusMon_Init(TwcCirrusMon * self, HANDLE driver_handle);  /* ../I2jGstLib/TwcCirrusMon.c:78 */
extern int TwcCirrusMon_Start(TwcCirrusMon * self);  /* ../I2jGstLib/TwcCirrusMon.c:87 */
extern int TwcCirrusMon_WaitReady(TwcCirrusMon * self);  /* ../I2jGstLib/TwcCirrusMon.c:109 */
extern void TwcCirrusMon_Dump(TwcCirrusMon * self);  /* ../I2jGstLib/TwcCirrusMon.c:165 */
extern GMarkupParseContext * g_markup_parse_context_new(const GMarkupParser * , GMarkupParseFlags , gpointer , GDestroyNotify );  /* C:/MinGW/include/glib-2.0/glib/gmarkup.h:181 */
extern gboolean g_markup_parse_context_parse(GMarkupParseContext * , const gchar * , gssize , GError * * );  /* C:/MinGW/include/glib-2.0/glib/gmarkup.h:186 */
extern gboolean g_markup_parse_context_end_parse(GMarkupParseContext * , GError * * );  /* C:/MinGW/include/glib-2.0/glib/gmarkup.h:195 */
extern void g_markup_parse_context_free(GMarkupParseContext * );  /* C:/MinGW/include/glib-2.0/glib/gmarkup.h:185 */
extern void g_markup_parse_context_get_position(GMarkupParseContext * , gint * , gint * );  /* C:/MinGW/include/glib-2.0/glib/gmarkup.h:201 */
extern int atoi(const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdlib.h:304 */
extern char * strncpy(char * , const char * , size_t );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:52 */
extern unsigned int _getbits(_bitstate_t * p, int n);  /* ../I2jGstLib/TwcA52b.c:66 */
extern int TwcA52b_IsSame(TwcA52b_bsi_t * bsil, TwcA52b_bsi_t * bsir);  /* ../I2jGstLib/TwcA52b.c:211 */
extern void TwcA52MetaQueue_AddMd(TwcA52MetaQueue * self, long long int pts, TwcA52b_bsi_t * metaData);  /* ../I2jGstLib/TwcA52MetaQueue.c:202 */
extern void TwcA52MetaQueueSrc_Init(TwcA52MetaQueueSrc * self, TwcA52MetaQueue * mdq, gboolean is_master);  /* ../I2jGstLib/TwcA52MetaQueue.c:29 */
extern void TwcA52MetaQueueSrc_Activate(TwcA52MetaQueueSrc * self);  /* ../I2jGstLib/TwcA52MetaQueue.c:39 */
extern void TwcA52MetaQueueSrc_Deactivate(TwcA52MetaQueueSrc * self);  /* ../I2jGstLib/TwcA52MetaQueue.c:62 */
extern void TwcA52MetaQueueSrc_AddMd(TwcA52MetaQueueSrc * self, long long int pts, TwcA52b_bsi_t * metaData);  /* ../I2jGstLib/TwcA52MetaQueue.c:99 */
extern void TwcA52MetaQueue_Init(TwcA52MetaQueue * self, int numEnts);  /* ../I2jGstLib/TwcA52MetaQueue.c:142 */
extern void TwcA52MetaQueue_Destroy(TwcA52MetaQueue * self);  /* ../I2jGstLib/TwcA52MetaQueue.c:163 */
extern void TwcA52MetaQueue_Dump(TwcA52MetaQueue * self, int level);  /* ../I2jGstLib/TwcA52MetaQueue.c:175 */
extern GstPadProbeReturn TwcA52MdCapture_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcA52MdCapture.c:59 */
extern void TwcA52MdCapture_Init(TwcA52MdCapture * self, TwcA52MetaQueueSrc * mdQueueSrc);  /* ../I2jGstLib/TwcA52MdCapture.c:18 */
extern void TwcA52MdCapture_Destroy(TwcA52MdCapture * self);  /* ../I2jGstLib/TwcA52MdCapture.c:27 */
extern void TwcA52MdCapture_Start(TwcA52MdCapture * self, GstElement * audioParser);  /* ../I2jGstLib/TwcA52MdCapture.c:34 */
extern void TwcA52MdCapture_Stop(TwcA52MdCapture * self);  /* ../I2jGstLib/TwcA52MdCapture.c:52 */
extern void twc_ts_src_dmx_ph_init(TwcTsPhDemux * self, TwcTsSrc * src);  /* ../I2jGstLib/TwcTsSrc.c:423 */
extern void twc_ts_setup_dmx_buffer_pool(TwcTsSrc * self, gsize buf_size);  /* ../I2jGstLib/TwcTsSrc.c:373 */
extern GstBuffer * twc_ts_get_dmx_buffer(TwcTsSrc * self, gsize buf_size);  /* ../I2jGstLib/TwcTsSrc.c:401 */
extern gboolean twc_ts_set_uri(TwcTsSrc * self, const gchar * uri, GError * * error);  /* ../I2jGstLib/TwcTsSrc.c:704 */
extern void twc_ts_src_class_init(TwcTsSrcClass * klass);  /* ../I2jGstLib/TwcTsSrc.c:101 */
extern gboolean twc_ts_sock_close(TwcTsSrc * self);  /* ../I2jGstLib/TwcTsSrc.c:256 */
extern GType twc_ts_src_get_type(void);  /* ../I2jGstLib/TwcTsSrc.c:53 */
extern void TwcTsCcChecker_Check(TwcTsCcChecker * self, int pid, unsigned char * p);  /* ../I2jGstLib/TwcTsCcChecker.h:22 */
extern void twc_ts_src_route_pids(TwcTsSrc * self, int bgnPid, int endPid, int pidUse, int prm);  /* ../I2jGstLib/TwcTsSrc.c:1086 */
extern int twc_ts_src_install_udp_data_pid(TwcTsSrc * self, int pid, TwcTsMpeFilter * filters, int numFilters);  /* ../I2jGstLib/TwcTsSrc.c:502 */
extern gboolean gst_udp_parse_uri(const gchar * uristr, gchar * * host, guint16 * port);  /* ../I2jGstLib/TwcTsSrc.c:1005 */
extern void twc_ts_src_debug_cmd(TwcTsSrc * self, const char * cmd_);  /* ../I2jGstLib/TwcTsSrc.c:738 */
extern guint32 * twc_ts_src_get_stats_ptr(TwcTsSrc * self, TwcTsSrcStatsIx ix);  /* ../I2jGstLib/TwcTsSrc.c:1120 */
extern void twc_ts_src_install(void);  /* ../I2jGstLib/TwcTsSrc.c:1166 */
extern u_long ntohl(u_long );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winsock2.h:629 */
extern void TwcTsCcChecker_Init(TwcTsCcChecker * );  /* ../I2jGstLib/TwcTsCcChecker.h:19 */
extern gchar * gst_uri_get_protocol(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gsturi.h:129 */
extern gchar * gst_uri_get_location(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gsturi.h:132 */
extern gchar * g_strstr_len(const gchar * , gssize , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:115 */
extern char * strrchr(const char * , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:54 */
extern gchar * g_strndup(const gchar * , gsize );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:192 */
extern gint64 g_ascii_strtoll(const gchar * , gchar * * , guint );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:138 */
extern char * strchr(const char * , int );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:42 */
extern gboolean g_str_equal(gconstpointer , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:124 */
extern void TwcTsCcChecker_Print(TwcTsCcChecker * );  /* ../I2jGstLib/TwcTsCcChecker.h:54 */
extern void TwcTsCcChecker_Reset(TwcTsCcChecker * , int , int );  /* ../I2jGstLib/TwcTsCcChecker.h:57 */
extern GQuark gst_resource_error_quark(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gsterror.h:244 */
extern GQuark gst_uri_error_quark(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gsturi.h:32 */
extern void g_set_error_literal(GError * * , GQuark , gint , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gerror.h:81 */
extern gpointer g_hash_table_lookup(GHashTable * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:79 */
extern void g_hash_table_destroy(GHashTable * );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:64 */
extern void g_get_current_time(GTimeVal * );  /* C:/MinGW/include/glib-2.0/glib/gmain.h:431 */
extern gboolean TwcGstUtilPropFileReader_IsTrueExpr(TwcGstUtilPropFileReader * self, const gchar * txt);  /* ../I2jGstLib/TwcGstUtil.c:502 */
extern char * TwcGstUtil_ExpandArgsNextArg(FILE * file);  /* ../I2jGstLib/TwcGstUtil.c:239 */
extern gboolean TwcGstUtil_ExpandArgs_IsTrueExpr(const gchar * txt);  /* ../I2jGstLib/TwcGstUtil.c:328 */
extern int TwcGstUtil_DumpQueues(GstBin * bin, const char * wild, int nest);  /* ../I2jGstLib/TwcGstUtil.c:14 */
extern void TwcGstUtil_DumpElements(GstBin * bin, const char * wild, int nest, int opts);  /* ../I2jGstLib/TwcGstUtil.c:98 */
extern int TwcGstUtil_SetProperty(GstElement * element, const gchar * prop_name, const gchar * value_str);  /* ../I2jGstLib/TwcGstUtil.c:157 */
extern void TwcGstUtil_ExpandArgs(int * argc_, char * * * argv_);  /* ../I2jGstLib/TwcGstUtil.c:441 */
extern void TwcGstUtilPropFileReader_Init(TwcGstUtilPropFileReader * self, GstBin * bin);  /* ../I2jGstLib/TwcGstUtil.c:483 */
extern void TwcGstUtilPropFileReader_AddSubstitution(TwcGstUtilPropFileReader * self, const char * var, const char * value);  /* ../I2jGstLib/TwcGstUtil.c:494 */
extern void TwcGstUtilPropFileReader_UnrefElems(TwcGstUtilPropFileReader * self, GstElement * * es, int n);  /* ../I2jGstLib/TwcGstUtil.c:514 */
extern int TwcGstUtilPropFileReader_ProcessFile(TwcGstUtilPropFileReader * self, const gchar * propsFile);  /* ../I2jGstLib/TwcGstUtil.c:527 */
extern char * strcpy(char * , const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:45 */
extern char * fgets(char * , int , FILE * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/stdio.h:354 */
extern GstIterator * gst_bin_iterate_sorted(GstBin * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbin.h:190 */
extern GParamSpec * g_object_class_find_property(GObjectClass * , const gchar * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:386 */
extern gpointer g_object_ref(gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:446 */
extern gboolean gst_value_deserialize(GValue * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:391 */
extern void g_object_set_property(GObject * , const gchar * , const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:432 */
extern gboolean g_type_check_value(GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1653 */
extern void g_object_unref(gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:447 */
extern void g_object_get_property(GObject * , const gchar * , GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:435 */
extern gchar * gst_value_serialize(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:390 */
extern guint g_list_length(GList * );  /* C:/MinGW/include/glib-2.0/glib/glist.h:99 */
extern void g_datalist_init(GData * * );  /* C:/MinGW/include/glib-2.0/glib/gdataset.h:46 */
extern GQuark g_quark_from_string(const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gquark.h:44 */
extern void g_datalist_id_set_data_full(GData * * , GQuark , gpointer , GDestroyNotify );  /* C:/MinGW/include/glib-2.0/glib/gdataset.h:50 */
extern gpointer g_datalist_get_data(GData * * , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gdataset.h:94 */
extern gchar * * g_strsplit_set(const gchar * , const gchar * , gint );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:233 */
extern void g_strfreev(gchar * * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:238 */
extern gchar * g_strchug(gchar * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:154 */
extern gchar * g_strchomp(gchar * );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:156 */
extern double TwcOs_MemoryUsedMb(void);  /* ../I2jGstLib/TwcOs.c:51 */
extern double TwcOs_CpuSecs(void);  /* ../I2jGstLib/TwcOs.c:89 */
extern HANDLE OpenProcess(DWORD , BOOL , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1971 */
extern BOOL GetProcessMemoryInfo(HANDLE , PPROCESS_MEMORY_COUNTERS , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/Psapi.h:119 */
extern BOOL GetProcessTimes(HANDLE , LPFILETIME , LPFILETIME , LPFILETIME , LPFILETIME );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1693 */
extern void TwcCirrusExerciser_Init(TwcCirrusExerciser * self, HANDLE hDevice);  /* ../I2jGstLib/TwcCirrusExerciser.c:16 */
extern void TwcCirrusExerciser_Start(TwcCirrusExerciser * self);  /* ../I2jGstLib/TwcCirrusExerciser.c:69 */
extern void twc_star_data_bin_class_init(TwcStarDataBinClass * klass);  /* ../I2jGstLib/TwcStarDataBin.c:216 */
extern GstElement * _make_element(TwcStarDataBin * self, const char * className, const char * instName);  /* ../I2jGstLib/TwcStarDataBin.c:105 */
extern GstElement * gst_bin_new(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbin.h:177 */
extern gpointer g_object_ref_sink(gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:445 */
extern void twc_nielsen_encoder_ApiErrorCb(void * cbp, int code, const char * pMessage);  /* ../I2jGstLib/TwcNielsenEncoder.c:572 */
extern gboolean twc_nielsen_encoder_get_wk_buf(TwcNielsenEncoder * self);  /* ../I2jGstLib/TwcNielsenEncoder.c:388 */
extern GstBuffer * twc_nielsen_encoder_get_buffer(TwcNielsenEncoder * self, gsize buf_size);  /* ../I2jGstLib/TwcNielsenEncoder.c:279 */
extern void twc_nielsen_encoder_setup_buffer_pool(TwcNielsenEncoder * self, gsize buf_size);  /* ../I2jGstLib/TwcNielsenEncoder.c:249 */
extern GstFlowReturn twc_nielsen_encoder_push_wk_buf(TwcNielsenEncoder * self);  /* ../I2jGstLib/TwcNielsenEncoder.c:424 */
extern void twc_nielsen_encoder_class_init(TwcNielsenEncoderClass * klass);  /* ../I2jGstLib/TwcNielsenEncoder.c:135 */
extern void twc_nielsen_encoder_install_properties(TwcNielsenEncoderClass * klass);  /* ../I2jGstLib/TwcNielsenEncoder.c:713 */
extern GType watermark_type_enum_get_type(void);  /* ../I2jGstLib/TwcNielsenEncoder.c:656 */
extern GType insertion_mode_enum_get_type(void);  /* ../I2jGstLib/TwcNielsenEncoder.c:674 */
extern GType timecode_type_enum_get_type(void);  /* ../I2jGstLib/TwcNielsenEncoder.c:690 */
extern GType twc_nielsen_encoder_get_type(void);  /* ../I2jGstLib/TwcNielsenEncoder.c:109 */
extern long long int GetTicks(void);  /* ../I2jGstLib/TwcNielsenEncoder.c:21 */
extern long long int TicksToUs(long long int ticks);  /* ../I2jGstLib/TwcNielsenEncoder.c:33 */
extern gboolean twc_nielsen_encoder_setcaps(TwcNielsenEncoder * self, GstCaps * incaps);  /* ../I2jGstLib/TwcNielsenEncoder.c:301 */
extern void twc_nielsen_encoder_debug_cmd(TwcNielsenEncoder * self, const char * cmd);  /* ../I2jGstLib/TwcNielsenEncoder.c:594 */
extern void twc_nielsen_encoder_install(void);  /* ../I2jGstLib/TwcNielsenEncoder.c:907 */
extern GstCaps * gst_caps_copy_nth(const GstCaps * , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:397 */
extern const DbyChanMapEnt * get_chan_map_ent_by_acmod(int acmod, int lfeon);  /* ../I2jGstLib/TwcDbyDec.c:171 */
extern void twc_dby_dec_api_set_output_param(TwcDbyDec * self, int output_num, int param_id, int value);  /* ../I2jGstLib/TwcDbyDec.c:806 */
extern void twc_dby_dec_api_set_module_param(TwcDbyDec * self, int param_id, int value);  /* ../I2jGstLib/TwcDbyDec.c:786 */
extern void twc_dby_dec_class_init(TwcDbyDecClass * klass);  /* ../I2jGstLib/TwcDbyDec.c:324 */
extern void gst_dby_dec_install_properties(TwcDbyDecClass * klass);  /* ../I2jGstLib/TwcDbyDec.c:1577 */
extern GType drc_mode_enum_get_type(void);  /* ../I2jGstLib/TwcDbyDec.c:1535 */
extern GType stereo_downmix_enum_get_type(void);  /* ../I2jGstLib/TwcDbyDec.c:1556 */
extern void twc_dby_dec_api_destroy(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:989 */
extern void twc_dby_dec_destroy_buffer_pool(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:458 */
extern void twc_dby_dec_debug_cmd(TwcDbyDec * self, const char * cmd_);  /* ../I2jGstLib/TwcDbyDec.c:1430 */
extern GstFlowReturn twc_dby_dec_process_ac3_header(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:710 */
extern gboolean twc_dby_dec_find_compatible_downstream_format(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:553 */
extern void twc_dby_dec_dump_caps(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:521 */
extern int twc_dby_dec_api_init(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:878 */
extern void twc_dby_dec_copy_configure(TwcDbyDec * self);  /* ../I2jGstLib/TwcDbyDec.c:1165 */
extern GstBuffer * twc_dby_dec_get_buffer(TwcDbyDec * self, gsize buf_size);  /* ../I2jGstLib/TwcDbyDec.c:470 */
extern void twc_dby_dec_setup_buffer_pool(TwcDbyDec * self, gsize buf_size);  /* ../I2jGstLib/TwcDbyDec.c:429 */
extern GType gst_audio_decoder_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudiodecoder.h:281 */
extern void gst_audio_decoder_set_drainable(GstAudioDecoder * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudiodecoder.h:343 */
extern double log10(double );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/math.h:155 */
extern GstFlowReturn gst_audio_decoder_finish_frame(GstAudioDecoder * , GstBuffer * , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudiodecoder.h:288 */
extern GstCaps * gst_pad_get_allowed_caps(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:949 */
extern GstCaps * gst_caps_normalize(GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:436 */
extern const GstAudioFormatInfo * gst_audio_format_get_info(GstAudioFormat );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-format.h:271 */
extern gboolean gst_structure_fixate_field_nearest_int(GstStructure * , const char * , int );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:227 */
extern GstAudioFormat gst_audio_format_from_string(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-format.h:267 */
extern guint gst_caps_get_size(const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:392 */
extern gboolean gst_audio_channel_positions_from_mask(gint , guint64 , GstAudioChannelPosition * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-channels.h:156 */
extern void gst_audio_info_init(GstAudioInfo * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-info.h:116 */
extern void gst_audio_info_set_format(GstAudioInfo * , GstAudioFormat , gint , gint , const GstAudioChannelPosition * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-info.h:120 */
extern gboolean gst_audio_decoder_set_output_format(GstAudioDecoder * , const GstAudioInfo * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudiodecoder.h:283 */
extern gboolean gst_audio_decoder_negotiate(GstAudioDecoder * );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/gstaudiodecoder.h:286 */
extern void twc_byte_swap_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcByteSwap.c:156 */
extern void twc_byte_swap_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcByteSwap.c:137 */
extern void twc_byte_swap_class_init(TwcByteSwapClass * klass);  /* ../I2jGstLib/TwcByteSwap.c:79 */
extern GType swap_opt_enum_get_type(void);  /* ../I2jGstLib/TwcByteSwap.c:55 */
extern GType twc_byte_swap_get_type(void);  /* ../I2jGstLib/TwcByteSwap.c:39 */
extern void twc_byte_swap_install(void);  /* ../I2jGstLib/TwcByteSwap.c:265 */
extern GType gst_base_transform_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstbasetransform.h:265 */
extern __m128i _mm_set_epi8(char __q15, char __q14, char __q13, char __q12, char __q11, char __q10, char __q09, char __q08, char __q07, char __q06, char __q05, char __q04, char __q03, char __q02, char __q01, char __q00);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:598 */
extern __m128i _mm_set_epi16(short int __q7, short int __q6, short int __q5, short int __q4, short int __q3, short int __q2, short int __q1, short int __q0);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:590 */
extern __m128i _mm_loadu_si128(const __m128i * __P);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:683 */
extern __m128i _mm_shuffle_epi8(__m128i __X, __m128i __Y);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/tmmintrin.h:134 */
extern __m128i _mm_maddubs_epi16(__m128i __X, __m128i __Y);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/tmmintrin.h:110 */
extern __m128i _mm_srli_si128(__m128i __A, const int __N);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1147 */
extern __m128i _mm_hadd_epi16(__m128i __X, __m128i __Y);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/tmmintrin.h:38 */
extern __m128i _mm_add_epi16(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:996 */
extern __m128i _mm_srli_epi16(__m128i __A, int __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1165 */
extern __m128i _mm_packus_epi16(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:936 */
extern void _mm_storeu_si128(__m128i * __P, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:701 */
extern void twc_video_convert_get_property(GObject * object, guint property_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcVideoConvert.c:421 */
extern void twc_video_convert_set_property(GObject * object, guint property_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcVideoConvert.c:399 */
extern void twc_video_convert_class_init(TwcVideoConvertClass * klass);  /* ../I2jGstLib/TwcVideoConvert.c:307 */
extern GType chroma_type_enum_get_type(void);  /* ../I2jGstLib/TwcVideoConvert.c:287 */
extern GstCaps * twc_video_convert_caps_remove_format_info(GstCaps * caps);  /* ../I2jGstLib/TwcVideoConvert.c:120 */
extern GType twc_video_convert_get_type(void);  /* ../I2jGstLib/TwcVideoConvert.c:59 */
extern void twc_video_convert_debug_cmd(TwcVideoConvert * self, const char * cmd_);  /* ../I2jGstLib/TwcVideoConvert.c:368 */
extern void twc_video_convert_install(void);  /* ../I2jGstLib/TwcVideoConvert.c:643 */
extern gboolean gst_meta_api_type_has_tag(GType , GQuark );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmeta.h:194 */
extern gboolean gst_caps_is_empty(const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:410 */
extern GstCaps * gst_caps_fixate(GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:439 */
extern gboolean gst_caps_is_subset_structure(const GstCaps * , const GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:416 */
extern void gst_structure_remove_fields(GstStructure * , const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:161 */
extern GstCaps * gst_caps_intersect_full(GstCaps * , GstCaps * , GstCapsIntersectMode );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:431 */
extern GType gst_video_filter_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/video/gstvideofilter.h:82 */
extern GQuark g_quark_from_static_string(const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gquark.h:43 */
extern __m128i _mm_or_si128(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1243 */
extern gint twc_video_ayuvtonv12_transform_dimension(gint val, gint delta);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:184 */
extern void twc_video_ayuvtonv12_class_init(TwcVideoAyuvToNv12Class * klass);  /* ../I2jGstLib/TwcVideoAyuvToNv12.c:464 */
extern GType gst_int_range_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:375 */
extern gboolean g_type_check_value_holds(GValue * , GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1654 */
extern const GValue * gst_value_list_get_value(const GValue * , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:406 */
extern guint gst_value_list_get_size(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:405 */
extern gint gst_value_get_int_range_min(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:426 */
extern gint gst_value_get_int_range_max(const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:427 */
extern void gst_value_set_int_range(GValue * , gint , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:419 */
extern void gst_structure_set_value(GstStructure * , const gchar * , const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:114 */
extern void gst_structure_remove_field(GstStructure * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:159 */
extern void twc_null_out_mgr_class_init(TwcNullOutMgrClass * klass);  /* ../I2jGstLib/TwcNullOutMgr.c:223 */
extern GType twc_null_out_mgr_get_type(void);  /* ../I2jGstLib/TwcNullOutMgr.c:6 */
extern TwcNullOutMgr * twc_null_out_mgr_new(void);  /* ../I2jGstLib/TwcNullOutMgr.c:13 */
extern GstPadProbeReturn crop_probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcHdSdOutMgr.c:726 */
extern void twc_hdsd_out_mgr_class_init(TwcHdSdOutMgrClass * klass);  /* ../I2jGstLib/TwcHdSdOutMgr.c:747 */
extern void _zoom_update(TwcHdSdOutMgr * self, long long int now);  /* ../I2jGstLib/TwcHdSdOutMgr.c:668 */
extern void _set_crop(TwcHdSdOutMgr * self, int left, int right, int top, int bottom);  /* ../I2jGstLib/TwcHdSdOutMgr.c:581 */
extern GType twc_hdsd_out_mgr_get_type(void);  /* ../I2jGstLib/TwcHdSdOutMgr.c:12 */
extern TwcHdSdOutMgr * twc_hdsd_out_mgr_new(void);  /* ../I2jGstLib/TwcHdSdOutMgr.c:19 */
extern gboolean twc_hdsd_out_mgr_attach_output_mgr(TwcHdSdOutMgr * self, TwcOutMgr * out_mgr, TwcHdSdOutMgrChan chan);  /* ../I2jGstLib/TwcHdSdOutMgr.c:29 */
extern void twc_hdsd_out_mgr_crop(TwcHdSdOutMgr * self, int left, int right, int top, int bottom);  /* ../I2jGstLib/TwcHdSdOutMgr.c:633 */
extern void _get_crop(TwcHdSdOutMgr * self, int * left, int * right, int * top, int * bottom);  /* ../I2jGstLib/TwcHdSdOutMgr.c:606 */
extern void twc_hdsd_out_mgr_zoom(TwcHdSdOutMgr * self, int left, int right, int top, int bottom, int frames, long long int start_time);  /* ../I2jGstLib/TwcHdSdOutMgr.c:641 */
extern void twc_ess_class_init(TwcEssClass * klass);  /* ../I2jGstLib/TwcEss.c:137 */
extern void twc_ts_mux_ess_class_init(TwcTsMuxEssClass * klass);  /* ../I2jGstLib/TwcTsMuxEss.c:488 */
extern GType twc_ts_mux_ess_get_type(void);  /* ../I2jGstLib/TwcTsMuxEss.c:12 */
extern TwcTsMuxEss * twc_ts_mux_ess_new(void);  /* ../I2jGstLib/TwcTsMuxEss.c:19 */
extern GstPadTemplate * gst_element_class_get_pad_template(GstElementClass * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:658 */
extern GstPad * gst_element_request_pad(GstElement * , GstPadTemplate * , const gchar * , const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:747 */
extern GstCaps * gst_videomixer2_pad_sink_getcaps(GstPad * pad, TwcVideoMixer * mix, GstCaps * filter);  /* ../I2jGstLib/TwcVideoMixer.c:353 */
extern void gst_query_unref(GstQuery * q);  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:229 */
extern gboolean gst_videomixer2_query_caps(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcVideoMixer.c:1346 */
extern void gst_videomixer2_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcVideoMixer.c:2242 */
extern void gst_videomixer2_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcVideoMixer.c:2198 */
extern GstBuffer * gst_videomixer2_get_buffer(TwcVideoMixer * self, gsize buf_size);  /* ../I2jGstLib/TwcVideoMixer.c:896 */
extern void gst_videomixer2_setup_buffer_pool(TwcVideoMixer * self, gsize buf_size);  /* ../I2jGstLib/TwcVideoMixer.c:869 */
extern void gst_videomixer2_pad_class_init(TwcVideoMixerPadClass * klass);  /* ../I2jGstLib/TwcVideoMixer.c:553 */
extern void gst_videomixer2_reset_qos(TwcVideoMixer * mix);  /* ../I2jGstLib/TwcVideoMixer.c:650 */
extern void gst_videomixer2_update_qos(TwcVideoMixer * mix, gdouble proportion, GstClockTimeDiff diff, GstClockTime timestamp);  /* ../I2jGstLib/TwcVideoMixer.c:626 */
extern GType gst_videomixer2_pad_get_type(void);  /* ../I2jGstLib/TwcVideoMixer.c:170 */
extern gboolean gst_videomixer2_pad_sink_acceptcaps(GstPad * pad, TwcVideoMixer * mix, GstCaps * caps);  /* ../I2jGstLib/TwcVideoMixer.c:411 */
extern void gst_videomixer2_class_init(TwcVideoMixerClass * klass);  /* ../I2jGstLib/TwcVideoMixer.c:2303 */
extern GType gst_videomixer2_background_get_type(void);  /* ../I2jGstLib/TwcVideoMixer.c:599 */
extern GType gst_videomixer2_get_type(void);  /* ../I2jGstLib/TwcVideoMixer.c:623 */
extern void gst_videomixer2_debug_cmd(TwcVideoMixer * mix, const char * cmd_);  /* ../I2jGstLib/TwcVideoMixer.c:2220 */
extern gboolean gst_videomixer2_query_duration(TwcVideoMixer * mix, GstQuery * query);  /* ../I2jGstLib/TwcVideoMixer.c:1380 */
extern gboolean gst_videomixer2_query_latency(TwcVideoMixer * mix, GstQuery * query);  /* ../I2jGstLib/TwcVideoMixer.c:1451 */
extern gint gst_videomixer2_fill_queues(TwcVideoMixer * mix, GstClockTime output_start_time, GstClockTime output_end_time);  /* ../I2jGstLib/TwcVideoMixer.c:701 */
extern gint64 gst_videomixer2_do_qos(TwcVideoMixer * mix, GstClockTime timestamp);  /* ../I2jGstLib/TwcVideoMixer.c:1085 */
extern void gst_videomixer2_read_qos(TwcVideoMixer * mix, gdouble * proportion, GstClockTime * time);  /* ../I2jGstLib/TwcVideoMixer.c:657 */
extern gboolean gst_videomixer2_src_setcaps(GstPad * pad, TwcVideoMixer * mix, GstCaps * caps);  /* ../I2jGstLib/TwcVideoMixer.c:1706 */
extern gboolean gst_videomixer2_pad_sink_setcaps(GstPad * pad, GstObject * parent, GstCaps * caps);  /* ../I2jGstLib/TwcVideoMixer.c:312 */
extern void twc_video_mixer_install(void);  /* ../I2jGstLib/TwcVideoMixer.c:2396 */
extern guint64 gst_segment_to_stream_time(const GstSegment * , GstFormat , guint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstsegment.h:188 */
extern gboolean gst_object_sync_values(GstObject * , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:239 */
extern GParamSpec * g_param_spec_double(const gchar * , const gchar * , const gchar * , gdouble , gdouble , gdouble , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1065 */
extern void gst_video_info_init(GstVideoInfo * );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-info.h:166 */
extern void gst_collect_pads_set_query_function(GstCollectPads * , GstCollectPadsQueryFunction , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:305 */
extern GType gst_fraction_range_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstvalue.h:378 */
extern gboolean gst_caps_can_intersect(const GstCaps * , const GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:422 */
extern void gst_query_parse_accept_caps(GstQuery * , GstCaps * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:464 */
extern void gst_query_set_accept_caps_result(GstQuery * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:465 */
extern gboolean gst_collect_pads_query_default(GstCollectPads * , GstCollectData * , GstQuery * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:352 */
extern gpointer g_type_class_ref(GType );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:678 */
extern void g_value_set_double(GValue * , gdouble );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:215 */
extern GType gst_child_proxy_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstchildproxy.h:70 */
extern void g_type_add_interface_static(GType , GType , const GInterfaceInfo * );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:1241 */
extern gpointer g_slist_nth_data(GSList * , guint );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:104 */
extern const gchar * gst_format_get_name(GstFormat );  /* C:/MinGW/include/gstreamer-1.0/gst/gstformat.h:95 */
extern GstQuery * gst_query_new_latency(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:314 */
extern guint64 g_ascii_strtoull(const gchar * , gchar * * , guint );  /* C:/MinGW/include/glib-2.0/glib/gstrfuncs.h:135 */
extern void gst_child_proxy_child_added(GstChildProxy * , GObject * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstchildproxy.h:98 */
extern gdouble g_value_get_double(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:217 */
extern GSList * g_slist_sort(GSList * , GCompareFunc );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:99 */
extern GstMessage * gst_message_new_qos(GstObject * , gboolean , guint64 , guint64 , guint64 , guint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:531 */
extern void gst_message_set_qos_values(GstMessage * , gint64 , gdouble , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:533 */
extern void gst_message_set_qos_stats(GstMessage * , GstFormat , guint64 , guint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:535 */
extern gboolean g_atomic_int_compare_and_exchange(const gint * , gint , gint );  /* C:/MinGW/include/glib-2.0/glib/gatomic.h:38 */
extern GstEvent * gst_event_new_flush_stop(gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:467 */
extern void gst_util_fraction_to_double(gint , gint , gdouble * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:936 */
extern GstCaps * gst_caps_truncate(GstCaps * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:398 */
extern gboolean gst_structure_fixate_field_nearest_fraction(GstStructure * , const char * , const gint , const gint );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:240 */
extern gboolean gst_structure_get_fraction(const GstStructure * , const gchar * , gint * , gint * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:218 */
extern gboolean TwcVideoMixerBlend_GetFunctions(GstVideoFormat , BlendFunction * , BlendFunction * , FillCheckerFunction * , FillColorFunction * );  /* ../I2jGstLib/TwcVideoMixerBlend.h:33 */
extern void gst_video_info_set_format(GstVideoInfo * , GstVideoFormat , guint , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-info.h:168 */
extern void gst_event_parse_seek(GstEvent * , gdouble * , GstFormat * , GstSeekFlags * , GstSeekType * , gint64 * , GstSeekType * , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:519 */
extern gboolean gst_segment_do_seek(GstSegment * , gdouble , GstFormat , GstSeekFlags , GstSeekType , guint64 , GstSeekType , guint64 , gboolean * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstsegment.h:198 */
extern void gst_collect_pads_set_flushing(GstCollectPads * , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:324 */
extern GstEvent * gst_event_new_flush_start(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:465 */
extern GSList * g_slist_find(GSList * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:85 */
extern GSList * g_slist_remove(GSList * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:73 */
extern void gst_child_proxy_child_removed(GstChildProxy * , GObject * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstchildproxy.h:100 */
extern __m128i _mm_set_epi32(int __q3, int __q2, int __q1, int __q0);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:584 */
extern __m128i _mm_setzero_si128(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:732 */
extern __m128i _mm_set1_epi32(int __A);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:624 */
extern __m128i _mm_set1_epi16(short int __A);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:630 */
extern __m128i _mm_unpacklo_epi8(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:966 */
extern __m128i _mm_unpackhi_epi8(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:942 */
extern __m128i _mm_shufflelo_epi16(__m128i __A, const int __mask);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1372 */
extern __m128i _mm_shufflehi_epi16(__m128i __A, const int __mask);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1366 */
extern __m128i _mm_sub_epi16(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1044 */
extern __m128i _mm_unpacklo_epi16(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:972 */
extern __m128i _mm_unpackhi_epi16(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:948 */
extern __m128i _mm_madd_epi16(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1086 */
extern __m128i _mm_add_epi32(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1002 */
extern __m128i _mm_srai_epi32(__m128i __A, int __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:1140 */
extern __m128i _mm_packs_epi32(__m128i __A, __m128i __B);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/include/emmintrin.h:930 */
extern void video_mixer_blend_ayuv(guint8 * d1, int d1_stride, const guint8 * s1, int s1_stride, int alpha, int s1_width, int s1_height);  /* ../I2jGstLib/TwcVideoMixerBlend.c:208 */
extern void _blend_loop_ayuv(guint8 * dest, const guint8 * src, gint src_height, gint src_width, gint src_stride, gint dest_stride, guint s_alpha);  /* ../I2jGstLib/TwcVideoMixerBlend.c:231 */
extern void dummy_FillCheckerFunction(GstVideoFrame * frame);  /* ../I2jGstLib/TwcVideoMixerBlend.c:1246 */
extern void blendsse(const unsigned char * src_, int src_stride, unsigned char * dst_, int dst_stride, int width, int height);  /* ../I2jGstLib/TwcVideoMixerBlend.c:110 */
extern int TwcGstPlugIns_Install(guint64 flags);  /* ../I2jGstLib/TwcGstPlugIns.c:17 */
extern void twc_mpegtsdemux_install(...);  /* ../I2jGstLib/TwcGstPlugIns.c:187 */
extern void twc_audio_level_install(...);  /* ../I2jGstLib/TwcGstPlugIns.c:169 */
extern void twc_queue_install(...);  /* ../I2jGstLib/TwcGstPlugIns.c:161 */
extern gboolean gst_queue_is_filled(TwcQueue * queue);  /* ../I2jGstLib/TwcQueue.c:877 */
extern gboolean gst_queue_is_empty(TwcQueue * queue);  /* ../I2jGstLib/TwcQueue.c:850 */
extern void gst_queue_wait_min_delay(TwcQueue * queue, GstBuffer * buffer);  /* ../I2jGstLib/TwcQueue.c:1045 */
extern void apply_buffer(TwcQueue * queue, GstBuffer * buffer, GstSegment * segment, gboolean with_duration, gboolean sink);  /* ../I2jGstLib/TwcQueue.c:543 */
extern void queue_capacity_change(TwcQueue * queue);  /* ../I2jGstLib/TwcQueue.c:1508 */
extern void gst_queue_class_init(TwcQueueClass * klass);  /* ../I2jGstLib/TwcQueue.c:250 */
extern GType queue_leaky_get_type(void);  /* ../I2jGstLib/TwcQueue.c:230 */
extern void apply_segment(TwcQueue * queue, GstEvent * event, GstSegment * segment, gboolean sink);  /* ../I2jGstLib/TwcQueue.c:515 */
extern void gst_queue_locked_enqueue_buffer(TwcQueue * queue, gpointer item);  /* ../I2jGstLib/TwcQueue.c:603 */
extern GstFlowReturn gst_queue_push_one(TwcQueue * queue);  /* ../I2jGstLib/TwcQueue.c:1076 */
extern GType gst_queue_get_type(void);  /* ../I2jGstLib/TwcQueue.c:193 */
extern void gst_queue_locked_enqueue_event(TwcQueue * queue, gpointer item);  /* ../I2jGstLib/TwcQueue.c:618 */
extern void gst_queue_array_init(GstQueueArray * , guint );  /* ../I2jGstLib/TwcQueueArray.h:38 */
extern gboolean gst_queue_array_is_empty(GstQueueArray * );  /* ../I2jGstLib/TwcQueueArray.h:50 */
extern gpointer gst_queue_array_pop_head(GstQueueArray * );  /* ../I2jGstLib/TwcQueueArray.h:45 */
extern void g_cond_signal(GCond * );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:180 */
extern guint gst_queue_array_find(GstQueueArray * , GCompareFunc , gpointer );  /* ../I2jGstLib/TwcQueueArray.h:57 */
extern void gst_queue_array_drop_element(GstQueueArray * , guint );  /* ../I2jGstLib/TwcQueueArray.h:54 */
extern void gst_queue_array_push_tail(GstQueueArray * , gpointer );  /* ../I2jGstLib/TwcQueueArray.h:47 */
extern void g_signal_emit(gpointer , guint , GQuark , ...);  /* C:/MinGW/include/glib-2.0/gobject/gsignal.h:317 */
extern void gst_query_add_scheduling_mode(GstQuery * , GstPadMode );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:455 */
extern void gst_queue_array_clear(GstQueueArray * );  /* ../I2jGstLib/TwcQueueArray.h:41 */
extern GstQueueArray * gst_queue_array_new(guint initial_size);  /* ../I2jGstLib/TwcQueueArray.c:38 */
extern void gst_queue_array_free(GstQueueArray * array);  /* ../I2jGstLib/TwcQueueArray.c:118 */
extern gpointer g_malloc0_n(gsize , gsize );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:83 */
extern gpointer g_realloc_n(gpointer , gsize , gsize );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:85 */
extern void g_assertion_message(const char * , const char * , int , const char * , const char * );  /* C:/MinGW/include/glib-2.0/glib/gtestutils.h:191 */
extern gboolean twc_audio_level_get_unit_size(GstBaseTransform * base, GstCaps * caps, gsize * size);  /* ../I2jGstLib/TwcAudioLevel.c:183 */
extern void twc_audio_level_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioLevel.c:162 */
extern void twc_audio_level_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioLevel.c:141 */
extern void twc_audio_level_class_init(TwcAudioLevelClass * klass);  /* ../I2jGstLib/TwcAudioLevel.c:85 */
extern GType twc_audio_level_get_type(void);  /* ../I2jGstLib/TwcAudioLevel.c:63 */
extern GParamSpec * g_param_spec_float(const gchar * , const gchar * , const gchar * , gfloat , gfloat , gfloat , GParamFlags );  /* C:/MinGW/include/glib-2.0/gobject/gparamspecs.h:1058 */
extern void g_value_set_float(GValue * , gfloat );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:212 */
extern gfloat g_value_get_float(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluetypes.h:214 */
extern void twc_ts_es_src_class_init(TwcTsEsSrcClass * klass);  /* ../I2jGstLib/TwcTsEsSrc.c:433 */
extern GType twc_ts_es_src_get_type(void);  /* ../I2jGstLib/TwcTsEsSrc.c:13 */
extern TwcTsEsSrc * twc_ts_es_src_new(void);  /* ../I2jGstLib/TwcTsEsSrc.c:20 */
extern void twc_ts_es_src_destroy(TwcTsEsSrc * self);  /* ../I2jGstLib/TwcTsEsSrc.c:30 */
extern GstPad * twc_ts_es_src_get_pad(TwcTsEsSrc * self, GstPad * pad, int pid);  /* ../I2jGstLib/TwcTsEsSrc.c:38 */
extern void twc_ts_es_src_install_star_pid(TwcTsEsSrc * self, int pid, TwcTsMpeFilter * filters, int numFilters);  /* ../I2jGstLib/TwcTsEsSrc.c:56 */
extern gboolean twc_ts_es_src_open(TwcTsEsSrc * self);  /* ../I2jGstLib/TwcTsEsSrc.c:80 */
extern guint32 * twc_ts_es_src_get_stats_ptr(TwcTsEsSrc * self, TwcTsEsSrcStatsIx ix);  /* ../I2jGstLib/TwcTsEsSrc.c:88 */
extern void g_signal_handler_disconnect(gpointer , gulong );  /* C:/MinGW/include/glib-2.0/gobject/gsignal.h:378 */
extern gchar * gst_object_get_name(GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstobject.h:209 */
extern GstPad * gst_ghost_pad_new(const gchar * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstghostpad.h:109 */
extern gboolean _IsMaster(TwcEsDecodeBin * self);  /* ../I2jGstLib/TwcEsDecodeBin.c:81 */
extern gboolean _DelayDecoding(TwcEsDecodeBin * self);  /* ../I2jGstLib/TwcEsDecodeBin.c:95 */
extern int _VideoQueueMaxMs(TwcEsDecodeBin * self);  /* ../I2jGstLib/TwcEsDecodeBin.c:109 */
extern gboolean _Leak(TwcEsDecodeBin * self);  /* ../I2jGstLib/TwcEsDecodeBin.c:123 */
extern void twc_es_decode_bin_class_init(TwcEsDecodeBinClass * klass);  /* ../I2jGstLib/TwcEsDecodeBin.c:731 */
extern GType twc_es_decode_bin_get_type(void);  /* ../I2jGstLib/TwcEsDecodeBin.c:12 */
extern TwcEsDecodeBin * twc_es_decode_bin_new(void);  /* ../I2jGstLib/TwcEsDecodeBin.c:19 */
extern void twc_es_decode_bin_destroy(TwcEsDecodeBin * self);  /* ../I2jGstLib/TwcEsDecodeBin.c:29 */
extern gboolean twc_es_decode_bin_open(TwcEsDecodeBin * self);  /* ../I2jGstLib/TwcEsDecodeBin.c:37 */
extern guint32 * twc_es_decode_bin_get_stats_ptr(TwcEsDecodeBin * self, TwcEsDecodeBinStatsIx ix);  /* ../I2jGstLib/TwcEsDecodeBin.c:45 */
extern void _TsEsSrcCallBack(unsigned char * client_ptr, TwcTsEsSrc * tses, int reason, TwcTsEsSrcCbp * prms);  /* ../I2jGstLib/TwcTsDecodeBin.c:85 */
extern void twc_ts_decode_bin_class_init(TwcTsDecodeBinClass * klass);  /* ../I2jGstLib/TwcTsDecodeBin.c:334 */
extern GType twc_ts_decode_bin_get_type(void);  /* ../I2jGstLib/TwcTsDecodeBin.c:12 */
extern TwcTsDecodeBin * twc_ts_decode_bin_new(void);  /* ../I2jGstLib/TwcTsDecodeBin.c:19 */
extern void twc_ts_decode_bin_destroy(TwcTsDecodeBin * self);  /* ../I2jGstLib/TwcTsDecodeBin.c:31 */
extern void twc_ts_decode_bin_install_star_pid(TwcTsDecodeBin * self, int pid, TwcTsMpeFilter * filters, int numFilters);  /* ../I2jGstLib/TwcTsDecodeBin.c:39 */
extern gboolean twc_ts_decode_bin_open(TwcTsDecodeBin * self);  /* ../I2jGstLib/TwcTsDecodeBin.c:51 */
extern guint32 * twc_ts_decode_bin_get_stats_ptr(TwcTsDecodeBin * self, TwcTsDecodeBinStatsIx ix);  /* ../I2jGstLib/TwcTsDecodeBin.c:59 */
extern void twc_bar_av_bin_class_init(TwcBarAvBinClass * klass);  /* ../I2jGstLib/TwcBarAvBin.c:304 */
extern GType twc_bar_av_bin_get_type(void);  /* ../I2jGstLib/TwcBarAvBin.c:14 */
extern TwcBarAvBin * twc_bar_av_bin_new(void);  /* ../I2jGstLib/TwcBarAvBin.c:21 */
extern void twc_bar_av_bin_destroy(TwcBarAvBin * self);  /* ../I2jGstLib/TwcBarAvBin.c:31 */
extern gboolean twc_bar_av_bin_open(TwcBarAvBin * self);  /* ../I2jGstLib/TwcBarAvBin.c:39 */
extern gboolean _TimestampTs(TwcFileDecodeBin * self);  /* ../I2jGstLib/TwcFileDecodeBin.c:254 */
extern void twc_file_decode_bin_class_init(TwcFileDecodeBinClass * klass);  /* ../I2jGstLib/TwcFileDecodeBin.c:419 */
extern GType twc_file_decode_bin_get_type(void);  /* ../I2jGstLib/TwcFileDecodeBin.c:12 */
extern guint32 * twc_file_decode_bin_get_stats_ptr(TwcFileDecodeBin * self, TwcFileDecodeBinStatsIx ix);  /* ../I2jGstLib/TwcFileDecodeBin.c:46 */
extern void EnterSwitchState(TwcTsPgmMgr * self, TwcTsPgmMgrPgm * pgm, gint64 switchTime);  /* ../I2jGstLib/TwcTsPgmMgr.c:184 */
extern TwcTsPgmMgrPgm * _FindPgmFromTs(TwcTsPgmMgr * self, TwcTsPgmMgrTs * ts, int pgmNo);  /* ../I2jGstLib/TwcTsPgmMgr.c:81 */
extern void twc_ts_pgm_mgr_class_init(TwcTsPgmMgrClass * klass);  /* ../I2jGstLib/TwcTsPgmMgr.c:887 */
extern void _SwitchPgmImmed(TwcTsPgmMgr * self, TwcTsPgmMgrPgm * pgm);  /* ../I2jGstLib/TwcTsPgmMgr.c:108 */
extern GType twc_ts_pgm_mgr_get_type(void);  /* ../I2jGstLib/TwcTsPgmMgr.c:22 */
extern TwcTsPgmMgr * twc_ts_pgm_mgr_new(void);  /* ../I2jGstLib/TwcTsPgmMgr.c:29 */
extern void twc_ts_pgm_mgr_destroy(TwcTsPgmMgr * self);  /* ../I2jGstLib/TwcTsPgmMgr.c:39 */
extern gboolean twc_ts_pgm_mgr_open(TwcTsPgmMgr * self);  /* ../I2jGstLib/TwcTsPgmMgr.c:47 */
extern guint32 * twc_ts_pgm_mgr_get_stats_ptr(TwcTsPgmMgr * self, TwcTsPgmMgrStatsIx ix);  /* ../I2jGstLib/TwcTsPgmMgr.c:55 */
extern TwcTsPgmMgrPgm * twc_ts_pgm_mgr_get_prog_by_index(TwcTsPgmMgr * self, int ix);  /* ../I2jGstLib/TwcTsPgmMgr.c:150 */
extern TwcTsPgmMgrPgm * twc_ts_pgm_mgr_get_prog_by_key(TwcTsPgmMgr * self, int pgmKey);  /* ../I2jGstLib/TwcTsPgmMgr.c:160 */
extern TwcTsPgmMgrPgm * twc_ts_pgm_mgr_get_prog_cur(TwcTsPgmMgr * self);  /* ../I2jGstLib/TwcTsPgmMgr.c:176 */
extern TwcTsPgmMgrRc twc_ts_pgm_mgr_switch_pgm(TwcTsPgmMgr * self, TwcTsPgmMgrPgm * pgm, gint64 switchTime);  /* ../I2jGstLib/TwcTsPgmMgr.c:212 */
extern void twc_ts_pgm_mgr_dump(TwcTsPgmMgr * self, int level);  /* ../I2jGstLib/TwcTsPgmMgr.c:255 */
extern void twc_ts_pgm_mgr_OneHz(TwcTsPgmMgr * self);  /* ../I2jGstLib/TwcTsPgmMgr.c:662 */
extern guint gst_mpeg_descriptor_parse_1(guint8 * data, guint size);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:38 */
extern gboolean gst_mpeg_descriptor_parse(GstMPEGDescriptor * result, guint8 * data, guint size);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:62 */
extern guint gst_mpeg_descriptor_n_desc(GstMPEGDescriptor * desc);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:100 */
extern guint8 * gst_mpeg_descriptor_find(GstMPEGDescriptor * desc, gint tag);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:108 */
extern GArray * gst_mpeg_descriptor_find_all(GstMPEGDescriptor * desc, gint tag);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:133 */
extern guint8 * gst_mpeg_descriptor_nth(GstMPEGDescriptor * desc, guint i);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:162 */
extern void gst_mpegtsdesc_init_debug(void);  /* ../I2jGstLib/mpegtsdemux/gstmpegdesc.c:191 */
extern void _gst_debug_dump_mem(GstDebugCategory * , const gchar * , const gchar * , gint , GObject * , const gchar * , const guint8 * , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:302 */
extern GArray * g_array_new(gboolean , gboolean , guint );  /* C:/MinGW/include/glib-2.0/glib/garray.h:71 */
extern gboolean gst_ts_demux_plugin_init(GstPlugin * );  /* ../I2jGstLib/mpegtsdemux/tsdemux.h:103 */
extern gboolean gst_mpegtsparse_plugin_init(GstPlugin * );  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.h:66 */
extern void mpegts_base_flush(TwcMpegTSDemuxBase * base);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1433 */
extern GstFlowReturn mpegts_base_push(TwcMpegTSDemuxBase * base, MpegTSPacketizerPacket * packet, MpegTSPacketizerSection * section);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1509 */
extern void mpegts_base_apply_nit(TwcMpegTSDemuxBase * base, guint16 pmt_pid, GstStructure * nit_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1124 */
extern gboolean mpegts_base_is_same_program(TwcMpegTSDemuxBase * base, TwcMpegTSDemuxBaseProgram * oldprogram, guint16 new_pmt_pid, GstStructure * new_pmt_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:667 */
extern void mpegts_base_free_stream(TwcMpegTSDemuxBaseStream * stream);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:634 */
extern void mpegts_base_apply_tdt(TwcMpegTSDemuxBase * base, guint16 tdt_pid, GstStructure * tdt_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1158 */
extern void mpegts_base_apply_sdt(TwcMpegTSDemuxBase * base, guint16 pmt_pid, GstStructure * sdt_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1134 */
extern void mpegts_base_apply_eit(TwcMpegTSDemuxBase * base, guint16 pmt_pid, GstStructure * eit_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1146 */
extern guint32 mpegts_base_calc_crc32(guint8 * data, guint datalen);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:178 */
extern void mpegts_base_class_init(TwcMpegTSDemuxBaseClass * klass);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:201 */
extern void _extra_init(void);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:116 */
extern gboolean gst_mpegts_base_handle_eos(TwcMpegTSDemuxBase * base);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1424 */
extern TwcMpegTSDemuxBaseProgram * mpegts_base_new_program(TwcMpegTSDemuxBase * base, gint program_number, guint16 pmt_pid);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:481 */
extern gboolean mpegts_base_stop_program(TwcMpegTSDemuxBase * base, TwcMpegTSDemuxBaseProgram * program);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:569 */
extern gboolean mpegts_pid_in_active_programs(TwcMpegTSDemuxBase * base, guint16 pid);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:430 */
extern void mpegts_base_apply_pat(TwcMpegTSDemuxBase * base, GstStructure * pat_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:935 */
extern void mpegts_base_apply_cat(TwcMpegTSDemuxBase * base, GstStructure * cat_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1115 */
extern void mpegts_base_apply_pmt(TwcMpegTSDemuxBase * base, guint16 pmt_pid, GstStructure * pmt_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1040 */
extern TwcMpegTSDemuxBaseProgram * mpegts_base_steal_program(TwcMpegTSDemuxBase * base, gint program_number);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:531 */
extern void mpegts_base_activate_program(TwcMpegTSDemuxBase * base, TwcMpegTSDemuxBaseProgram * program, guint16 pmt_pid, GstStructure * pmt_info, gboolean initial_program);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:794 */
extern void mpegts_base_get_tags_from_sdt(TwcMpegTSDemuxBase * base, GstStructure * sdt_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1334 */
extern void mpegts_base_get_tags_from_eit(TwcMpegTSDemuxBase * base, GstStructure * eit_info);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1367 */
extern void query_upstream_latency(TwcMpegTSDemuxBase * base);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1493 */
extern gboolean mpegts_base_is_psi(TwcMpegTSDemuxBase * base, MpegTSPacketizerPacket * packet);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:868 */
extern GstFlowReturn mpegts_base_scan(TwcMpegTSDemuxBase * base);  /* ../I2jGstLib/mpegtsdemux/mpegtsbase.c:1605 */
extern void mpegts_packetizer_clear(TwcMpegTSDemuxPacketizer2 * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:181 */
extern guint g_hash_table_foreach_remove(GHashTable * , GHRFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:93 */
extern void gst_pad_set_activate_function_full(GstPad * , GstPadActivateFunction , gpointer , GDestroyNotify );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:888 */
extern TwcMpegTSDemuxPacketizer2 * mpegts_packetizer_new(void);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:180 */
extern GstQuery * gst_query_new_scheduling(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:448 */
extern gboolean gst_pad_activate_mode(GstPad * , GstPadMode , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:861 */
extern gboolean gst_query_has_scheduling_mode_with_flags(GstQuery * , GstPadMode , GstSchedulingFlags );  /* C:/MinGW/include/gstreamer-1.0/gst/gstquery.h:459 */
extern void mpegts_packetizer_flush(TwcMpegTSDemuxPacketizer2 * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:182 */
extern gchar * g_string_free(GString * , gboolean );  /* C:/MinGW/include/glib-2.0/glib/gstring.h:53 */
extern GValue * g_value_array_get_nth(GValueArray * , guint );  /* C:/MinGW/include/glib-2.0/gobject/gvaluearray.h:65 */
extern gpointer g_value_dup_boxed(const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gboxed.h:85 */
extern GType g_value_array_get_type(void);  /* C:/MinGW/include/glib-2.0/gobject/gvaluearray.h:62 */
extern gboolean gst_structure_has_field_typed(const GstStructure * , const gchar * , GType );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:186 */
extern gboolean gst_structure_get(const GstStructure * , const char * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:143 */
extern void g_value_array_free(GValueArray * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluearray.h:72 */
extern void g_hash_table_foreach(GHashTable * , GHFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:87 */
extern const GValue * gst_structure_id_get_value(const GstStructure * , GQuark );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:155 */
extern gboolean gst_structure_id_get(const GstStructure * , GQuark , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:151 */
extern gboolean gst_structure_get_uint(const GstStructure * , const gchar * , guint * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:197 */
extern GstTagList * gst_tag_list_new(const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gsttaglist.h:229 */
extern gboolean gst_structure_get_boolean(const GstStructure * , const gchar * , gboolean * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:191 */
extern GstMessage * gst_message_new_element(GstObject * , GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:479 */
extern GstEvent * gst_event_new_custom(GstEventType , GstStructure * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:448 */
extern gboolean g_hash_table_steal(GHashTable * , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:76 */
extern void mpegts_packetizer_remove_stream(TwcMpegTSDemuxPacketizer2 * , gint16 );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:194 */
extern GstStructure * mpegts_packetizer_parse_eit(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:210 */
extern void gst_util_dump_mem(const guchar * , guint );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:37 */
extern GstStructure * mpegts_packetizer_parse_tot(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:214 */
extern GstStructure * mpegts_packetizer_parse_sdt(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:208 */
extern GstStructure * mpegts_packetizer_parse_pmt(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:204 */
extern GstStructure * mpegts_packetizer_parse_cat(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:200 */
extern GstStructure * mpegts_packetizer_parse_nit(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:206 */
extern GstStructure * mpegts_packetizer_parse_tdt(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:212 */
extern GstStructure * mpegts_packetizer_parse_pat(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:202 */
extern void mpegts_packetizer_set_reference_offset(TwcMpegTSDemuxPacketizer2 * , guint64 );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:231 */
extern gboolean mpegts_packetizer_push_section(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerPacket * , MpegTSPacketizerSection * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:197 */
extern void mpegts_packetizer_push(TwcMpegTSDemuxPacketizer2 * , GstBuffer * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:183 */
extern void mpegts_packetizer_clear_packet(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerPacket * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:192 */
extern MpegTSPacketizerPacketReturn mpegts_packetizer_next_packet(TwcMpegTSDemuxPacketizer2 * , MpegTSPacketizerPacket * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:188 */
extern GstFlowReturn gst_pad_pull_range(GstPad * , guint64 , guint , GstBuffer * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:958 */
extern gboolean mpegts_packetizer_has_packets(TwcMpegTSDemuxPacketizer2 * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:185 */
extern MpegTSPacketizerPacketReturn mpegts_packetizer_process_next_packet(TwcMpegTSDemuxPacketizer2 * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:191 */
extern guint mpegts_packetizer_get_seen_pcr(TwcMpegTSDemuxPacketizer2 * );  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.h:218 */
extern void mpegts_packetizer_resync(MpegTSPCR * pcr, GstClockTime time, GstClockTime gstpcrtime, gboolean reset_skew);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:3313 */
extern guint16 __gst_fast_read_swap16(const guint8 * v);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:125 */
extern gboolean mpegts_packetizer_parse_section_header(TwcMpegTSDemuxPacketizer2 * packetizer, MpegTSPacketizerStream * stream, MpegTSPacketizerSection * section);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:609 */
extern guint64 mpegts_packetizer_compute_pcr(const guint8 * data);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:460 */
extern void mpegts_packetizer_clear_section(MpegTSPacketizerStream * stream);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:347 */
extern GstStructure * parse_tdt_tot_common(TwcMpegTSDemuxPacketizer2 * packetizer, MpegTSPacketizerSection * section, const gchar * name);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:2375 */
extern gboolean mpegts_packetizer_parse_descriptors(TwcMpegTSDemuxPacketizer2 * packetizer, guint8 * * buffer, guint8 * buffer_end, GValueArray * descriptors);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:710 */
extern LocalIconvCode get_encoding(TwcMpegTSDemuxPacketizer2 * packetizer, const gchar * text, guint * start_text, gboolean * is_multibyte);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:2993 */
extern void mpegts_packetizer_class_init(TwcMpegTSDemuxPacketizer2Class * klass);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:367 */
extern GType mpegts_packetizer_get_type(void);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:172 */
extern void mpegts_packetizer_stream_free(MpegTSPacketizerStream * stream);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:356 */
extern void flush_observations(TwcMpegTSDemuxPacketizer2 * packetizer);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:293 */
extern MpegTSPacketizerPacketReturn mpegts_packetizer_parse_packet(TwcMpegTSDemuxPacketizer2 * packetizer, MpegTSPacketizerPacket * packet);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:563 */
extern gboolean mpegts_packetizer_parse_adaptation_field_control(TwcMpegTSDemuxPacketizer2 * packetizer, MpegTSPacketizerPacket * packet);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:475 */
extern GstClockTime calculate_skew(MpegTSPCR * pcr, guint64 pcrtime, GstClockTime time);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:3395 */
extern void record_pcr(TwcMpegTSDemuxPacketizer2 * packetizer, MpegTSPCR * pcrtable, guint64 pcr, guint64 offset);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:3650 */
extern MpegTSPacketizerStream * mpegts_packetizer_stream_new(void);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:335 */
extern MpegTSPacketizerStreamSubtable * mpegts_packetizer_stream_subtable_new(guint8 table_id, guint16 subtable_extension);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:321 */
extern GstClockTime mpegts_packetizer_offset_to_ts(TwcMpegTSDemuxPacketizer2 * packetizer, guint64 offset, guint16 pid);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:3686 */
extern GstClockTime mpegts_packetizer_pts_to_ts(TwcMpegTSDemuxPacketizer2 * packetizer, GstClockTime pts, guint16 pcr_pid);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:3715 */
extern guint64 mpegts_packetizer_ts_to_offset(TwcMpegTSDemuxPacketizer2 * packetizer, GstClockTime ts, guint16 pcr_pid);  /* ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c:3753 */
extern void gst_adapter_copy(GstAdapter * , gpointer , gsize , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstadapter.h:57 */
extern void gst_adapter_flush(GstAdapter * , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstadapter.h:59 */
extern gchar * g_convert_with_iconv(const gchar * , gssize , GIConv , gsize * , gsize * , GError * * );  /* C:/MinGW/include/glib-2.0/glib/gconvert.h:96 */
extern GType g_gstring_get_type(void);  /* C:/MinGW/include/glib-2.0/gobject/glib-types.h:232 */
extern GString * g_string_new_len(const gchar * , gssize );  /* C:/MinGW/include/glib-2.0/glib/gstring.h:50 */
extern void g_value_take_boxed(GValue * , gconstpointer );  /* C:/MinGW/include/glib-2.0/gobject/gboxed.h:79 */
extern GValueArray * g_value_array_append(GValueArray * , const GValue * );  /* C:/MinGW/include/glib-2.0/gobject/gvaluearray.h:82 */
extern void g_error_free(GError * );  /* C:/MinGW/include/glib-2.0/glib/gerror.h:65 */
extern GIConv g_iconv_open(const gchar * , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gconvert.h:79 */
extern GstAdapter * gst_adapter_new(void);  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstadapter.h:51 */
extern void g_slist_foreach(GSList * , GFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:96 */
extern void gst_adapter_clear(GstAdapter * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstadapter.h:53 */
extern gint g_iconv_close(GIConv );  /* C:/MinGW/include/glib-2.0/glib/gconvert.h:86 */
extern GstStructure * gst_structure_new_id_empty(GQuark );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:89 */
extern GValueArray * g_value_array_new(guint );  /* C:/MinGW/include/glib-2.0/gobject/gvaluearray.h:69 */
extern void gst_structure_id_set(GstStructure * , GQuark , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:131 */
extern GstStructure * gst_structure_new_id(GQuark , GQuark , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:96 */
extern void gst_structure_id_take_value(GstStructure * , GQuark , GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:117 */
extern GstStructure * gst_structure_new(const gchar * , const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gststructure.h:90 */
extern void gst_adapter_push(GstAdapter * , GstBuffer * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstadapter.h:54 */
extern gconstpointer gst_adapter_map(GstAdapter * , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstadapter.h:55 */
extern GSList * g_slist_find_custom(GSList * , gconstpointer , GCompareFunc );  /* C:/MinGW/include/glib-2.0/glib/gslist.h:87 */
extern gpointer g_realloc(gpointer , gsize );  /* C:/MinGW/include/glib-2.0/glib/gmem.h:74 */
extern GstFlowReturn mpegts_parse_tspad_push_section(TwcMpegTSDemuxParse2 * parse, MpegTSParsePad * tspad, MpegTSPacketizerSection * section, MpegTSPacketizerPacket * packet);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:310 */
extern GstFlowReturn mpegts_parse_tspad_push(TwcMpegTSDemuxParse2 * parse, MpegTSParsePad * tspad, MpegTSPacketizerPacket * packet);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:348 */
extern void mpegts_parse_destroy_tspad(TwcMpegTSDemuxParse2 * parse, MpegTSParsePad * tspad);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:228 */
extern MpegTSParsePad * mpegts_parse_create_tspad(TwcMpegTSDemuxParse2 * parse, const gchar * pad_name);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:206 */
extern void mpegts_parse_pad_removed(GstElement * element, GstPad * pad);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:235 */
extern void mpegts_parse_class_init(TwcMpegTSDemuxParse2Class * klass);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:119 */
extern GType mpegts_parse_get_type(void);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:113 */
extern MpegTSParsePad * find_pad_for_program(TwcMpegTSDemuxParse2 * parse, guint program_number);  /* ../I2jGstLib/mpegtsdemux/mpegtsparse.c:481 */
extern gchar * gst_pad_create_stream_id(GstPad * , GstElement * , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:891 */
extern GstEvent * gst_event_new_stream_start(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:461 */
extern GstPadDirection gst_pad_get_direction(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:857 */
extern PESParsingResult mpegts_parse_pes_header(const guint8 * data, gsize length, PESHeader * res, gint * offset);  /* ../I2jGstLib/mpegtsdemux/pesparse.c:50 */
extern void init_pes_parser(void);  /* ../I2jGstLib/mpegtsdemux/pesparse.c:423 */
extern GstFlowReturn tsdemux_combine_flows(TwcGstTSDemux * demux, TSDemuxStream * stream, GstFlowReturn ret);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:759 */
extern TwcMpegTSDemuxBaseProgram * gst_ts_demux_primary_program(TwcGstTSDemux * self);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:161 */
extern void activate_dpi_pad(TwcGstTSDemux * tsdemux, TSDemuxStream * stream);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1294 */
extern gboolean is_dpi_pid(TwcMpegTSDemuxBase * base, int pid);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:838 */
extern int gst_ts_find_program_number(TwcGstTSDemux * self, int no);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:168 */
extern GstFlowReturn gst_ts_demux_push_dpi(TwcGstTSDemux * demux, TSDemuxStream * stream, MpegTSPacketizerPacket * packet, MpegTSPacketizerSection * section);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1945 */
extern gboolean push_event(TwcMpegTSDemuxBase * base, GstEvent * event);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:730 */
extern void gst_ts_demux_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:511 */
extern void gst_ts_demux_reset(TwcMpegTSDemuxBase * base);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:440 */
extern void gst_ts_demux_class_init(TwcGstTSDemuxClass * klass);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:380 */
extern GstPad * create_pad_for_stream(TwcMpegTSDemuxBase * base, TwcMpegTSDemuxBaseStream * bstream, TwcMpegTSDemuxBaseProgram * program);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:850 */
extern void TsDemuxProgIter_Init(TsDemuxProgIter * self, TwcGstTSDemux * demux);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:194 */
extern gboolean TsDemuxProgIter_Next(TsDemuxProgIter * self);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:203 */
extern void gst_ts_demux_flush_streams(TwcGstTSDemux * demux);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1384 */
extern void gst_ts_demux_stream_flush(TSDemuxStream * stream);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1353 */
extern GType gst_ts_demux_get_type(void);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:377 */
extern GstFlowReturn gst_ts_demux_handle_packet(TwcGstTSDemux * demux, TSDemuxStream * stream, MpegTSPacketizerPacket * packet, MpegTSPacketizerSection * section);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:2015 */
extern void gst_ts_demux_queue_data(TwcGstTSDemux * demux, TSDemuxStream * stream, MpegTSPacketizerPacket * packet);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1622 */
extern void gst_ts_demux_parse_pes_header(TwcGstTSDemux * demux, TSDemuxStream * stream, guint8 * data, guint32 length, guint64 bufferoffset);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1556 */
extern void gst_ts_demux_record_dts(TwcGstTSDemux * demux, TSDemuxStream * stream, guint64 dts, guint64 offset);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1506 */
extern void gst_ts_demux_record_pts(TwcGstTSDemux * demux, TSDemuxStream * stream, guint64 pts, guint64 offset);  /* ../I2jGstLib/mpegtsdemux/tsdemux.c:1431 */
extern GstMessage * gst_message_new_segment_start(GstObject * , GstFormat , gint64 );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:482 */
extern gchar * gst_pad_create_stream_id_printf(GstPad * , GstElement * , const gchar * , ...);  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:892 */
extern GstCaps * gst_caps_new_empty_simple(const char * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstcaps.h:369 */
extern GstEvent * gst_event_new_tag(GstTagList * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:491 */
extern void g_hash_table_iter_init(GHashTableIter * , GHashTable * );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:103 */
extern gboolean g_hash_table_iter_next(GHashTableIter * , gpointer * , gpointer * );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:105 */
extern void gst_element_no_more_pads(GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:743 */
extern GstBuffer * gst_buffer_new_wrapped(gpointer , gsize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbuffer.h:263 */
extern gboolean gst_pad_is_active(GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:860 */
extern const char * TwcEmAudioMgr_GetSrcString(TwcEmAudioMgrSrc src);  /* ../I2jGstLib/TwcEmAudioMgr.c:21 */
extern GstPadProbeReturn TwcEmAudioMgr_Probe(GstPad * pad, GstPadProbeInfo * info, gpointer user_data);  /* ../I2jGstLib/TwcEmAudioMgr.c:85 */
extern void TwcEmAudioMgr_SetSrcLl(TwcEmAudioMgr * self, TwcEmAudioMgrSrc new_src);  /* ../I2jGstLib/TwcEmAudioMgr.c:44 */
extern gboolean TwcEmAudioMgr_Init(TwcEmAudioMgr * self);  /* ../I2jGstLib/TwcEmAudioMgr.c:161 */
extern gboolean TwcEmAudioMgr_SetSrc(TwcEmAudioMgr * self, TwcEmAudioMgrSrc src);  /* ../I2jGstLib/TwcEmAudioMgr.c:409 */
extern void TwcEmAudioMgr_DisplayStatus(TwcEmAudioMgr * self);  /* ../I2jGstLib/TwcEmAudioMgr.c:431 */
extern void _SetAudioLevels(TwcVizGstFrameHeader * frameHdr, int level);  /* ../I2jPipeline/SimViz.c:77 */
extern DWORD SimVizThread(LPVOID lpParam);  /* ../I2jPipeline/SimViz.c:90 */
extern void SimVizOverrideColor(unsigned int ov_color_);  /* ../I2jPipeline/SimViz.c:23 */
extern int SimVizStart(I2JPipeline * pl, int simOpt_);  /* ../I2jPipeline/SimViz.c:47 */
extern void SimVizStop(void);  /* ../I2jPipeline/SimViz.c:71 */
extern double sin(double );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/math.h:143 */
extern int I2RpcSvr_TimerCancelMatchFn(unsigned char * userData, TwcShmRpcRqLe * rq);  /* ../I2jPipeline/I2jRpcSvr.c:275 */
extern int I2RpcSvr_TimeExpiredMatchFn(unsigned char * userData, TwcShmRpcRqLe * rq);  /* ../I2jPipeline/I2jRpcSvr.c:479 */
extern void GetProcessName(long unsigned int pid, char * buf, int bufSz);  /* ../I2jPipeline/I2jRpcSvr.c:108 */
extern int I2RpcSvr_ClientMatchFn(unsigned char * userData, TwcShmRpcRqLe * rq);  /* ../I2jPipeline/I2jRpcSvr.c:198 */
extern DWORD I2RpcSvr_TimerThread(LPVOID lpParam);  /* ../I2jPipeline/I2jRpcSvr.c:496 */
extern void I2RpcSvr_RemoteDisconnect(unsigned char * client_data, TwcShmPipeServer * server, TwcShmPipeServerRemote * remote);  /* ../I2jPipeline/I2jRpcSvr.c:206 */
extern int I2RpcSvr_RemoteConnect(unsigned char * client_data, TwcShmPipeServer * server, TwcShmPipeServerRemote * remote);  /* ../I2jPipeline/I2jRpcSvr.c:179 */
extern void I2RpcSvr_Init(I2jRpcSvr * self, I2JPipeline * pipeline);  /* ../I2jPipeline/I2jRpcSvr.c:66 */
extern void I2RpcSvr_Start(I2jRpcSvr * self);  /* ../I2jPipeline/I2jRpcSvr.c:86 */
extern void I2RpcSvr_Status(I2jRpcSvr * self);  /* ../I2jPipeline/I2jRpcSvr.c:131 */
extern void I2RpcSvr_TimerRq(I2jRpcSvr * self, TwcShmPipeServerRemote * remote, TwcShmRpcTimerRqInfo * tmrRq);  /* ../I2jPipeline/I2jRpcSvr.c:292 */
extern void I2RpcSvr_PlayFileRq(I2jRpcSvr * self, TwcShmPipeServerRemote * remote, TwcShmRpcPlayFileRqInfo * playRq);  /* ../I2jPipeline/I2jRpcSvr.c:354 */
extern void I2RpcSvr_SwitchProgram(I2jRpcSvr * self, TwcShmPipeServerRemote * remote, TwcShmRpcSwitchProgramRqInfo * swRq);  /* ../I2jPipeline/I2jRpcSvr.c:383 */
extern void I2RpcSvr_RemoteRx(unsigned char * client_data, TwcShmPipeServer * server, TwcShmPipeServerRemote * remote, unsigned char * data, int dataLen);  /* ../I2jPipeline/I2jRpcSvr.c:235 */
extern DWORD I2jTimeKeeper_TimerThread(LPVOID lpParam);  /* ../I2jPipeline/I2jTimeKeeper.c:65 */
extern void I2jTimeKeeper_Init(I2jTimeKeeper * self, I2JPipeline * pipeline);  /* ../I2jPipeline/I2jTimeKeeper.c:26 */
extern void I2jTimeKeeper_SetLatency(I2jTimeKeeper * self, GstClockTimeDiff latency);  /* ../I2jPipeline/I2jTimeKeeper.c:37 */
extern void I2jTimeKeeper_Start(I2jTimeKeeper * self);  /* ../I2jPipeline/I2jTimeKeeper.c:45 */
extern void I2jHealthMon_TakeSample(I2JPipeline * pl, I2jHealthMonSample * s);  /* ../I2jPipeline/I2jHealthMon.c:38 */
extern void I2jHealthMon_DiffSample(I2jHealthMonSample * s, I2jHealthMonSample * l, I2jHealthMonSample * r);  /* ../I2jPipeline/I2jHealthMon.c:124 */
extern void I2jHealthMon_ScaleSample(I2jHealthMonSample * s);  /* ../I2jPipeline/I2jHealthMon.c:159 */
extern void I2jHealthMon_PrintSample(I2jHealthMonSample * s);  /* ../I2jPipeline/I2jHealthMon.c:197 */
extern void I2jHealthMon_PrintSampleOneLine(I2jHealthMonSample * s);  /* ../I2jPipeline/I2jHealthMon.c:237 */
extern void I2jHealthMonSampler_Init(I2jHealthMonSampler * self);  /* ../I2jPipeline/I2jHealthMon.c:278 */
extern void I2jHealthMonSampler_Sample(I2jHealthMonSampler * self, I2JPipeline * pipeline);  /* ../I2jPipeline/I2jHealthMon.c:286 */
extern void I2jHealthMonSampler_GetDiff(I2jHealthMonSampler * self, I2jHealthMonSample * s);  /* ../I2jPipeline/I2jHealthMon.c:300 */
extern void I2jHealthMon_Init(I2jHealthMon * self, I2JPipeline * pipeline);  /* ../I2jPipeline/I2jHealthMon.c:341 */
extern void I2jHealthMon_Start(I2jHealthMon * self);  /* ../I2jPipeline/I2jHealthMon.c:352 */
extern void I2jHealthMon_Print(I2jHealthMon * self);  /* ../I2jPipeline/I2jHealthMon.c:372 */
extern void I2jHealthMon_PrintOneLine(I2jHealthMon * self);  /* ../I2jPipeline/I2jHealthMon.c:377 */
extern void I2jHealthMon_PrintTotals(I2jHealthMon * self);  /* ../I2jPipeline/I2jHealthMon.c:382 */
extern int I2jHealthMon_Check(I2jHealthMon * self);  /* ../I2jPipeline/I2jHealthMon.c:400 */
extern DWORD I2jHealthMon_TimerThread(LPVOID lpParam);  /* ../I2jPipeline/I2jHealthMon.c:468 */
extern void I2jPcMgr_Start(I2JPipeline * pl_);  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:621 */
extern void I2jPcMgr_OneHz(void);  /* ../I2jPipeline/PerfCounters/I2jPcMgr.c:759 */
extern GstElement * _GetBcstTsDemux(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:169 */
extern GstElement * _GetBcstVidDec(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:209 */
extern GstElement * _GetBcstAudDec(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:214 */
extern GstElement * _GetBcstTextOverlay(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:219 */
extern GstPad * _GetBcstVidOutPad(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:224 */
extern GstPad * _GetBcstAudOutPad(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:229 */
extern gint64 VitcSnToPts(I2JPipeline * self, gint32 vitcSn, TwcVizGstTimestamp * ts);  /* ../I2jPipeline/I2JPipeline.c:1887 */
extern void I2jPipeline_DisplayArgs(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:4081 */
extern GstElement * _GetTsSrc(I2JPipeline * self, int ix);  /* ../I2jPipeline/I2JPipeline.c:164 */
extern void I2jPipeline_SaveArgs(I2JPipeline * self, int argc, char * * argv_);  /* ../I2jPipeline/I2JPipeline.c:4058 */
extern void ConvertToCommas(gchar * str);  /* ../I2jPipeline/I2JPipeline.c:353 */
extern I2jVidFmt _GetVideoFormat(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:692 */
extern int _GetBcstActivePgm(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:174 */
extern int _GetBcstAudLinkedPid(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:197 */
extern int _GetBcstVidLinkedPid(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:185 */
extern void ReportPlStateChange(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:3621 */
extern gboolean gstobject_is_in_dyamic_bin(I2JPipeline * self, GstObject * obj);  /* ../I2jPipeline/I2JPipeline.c:3643 */
extern void I2jPipeline_InitStats(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:237 */
extern gchar * GetProgramsForTsIx(I2JPipeline * self, int tsIx);  /* ../I2jPipeline/I2JPipeline.c:616 */
extern void prc_init(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:1783 */
extern void CMD_s(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:2158 */
extern void print_ver(void);  /* ../I2jPipeline/I2JPipeline.c:1772 */
extern void CMD_udp(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:2071 */
extern void CMD_threads(I2JPipeline * self, const char * wild);  /* ../I2jPipeline/I2JPipeline.c:2088 */
extern void CleanupEmptyString(gchar * * str);  /* ../I2jPipeline/I2JPipeline.c:344 */
extern gboolean ParseBcstPgms(I2JPipeline * self);  /* ../I2jPipeline/I2JPipeline.c:526 */
extern MMRESULT timeBeginPeriod(UINT );  /* ../I2jPipeline/I2JPipeline.c:4275 */
extern void gst_clock_get_calibration(GstClock * , GstClockTime * , GstClockTime * , GstClockTime * , GstClockTime * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:465 */
extern GstEvent * gst_event_new_latency(GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstevent.h:528 */
extern gboolean gst_element_send_event(GstElement * , GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:756 */
extern gboolean gst_element_query(GstElement * , GstQuery * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:761 */
extern void gst_message_parse_stream_status(GstMessage * , GstStreamStatusType * , GstElement * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:513 */
extern const GValue * gst_message_get_stream_status_object(GstMessage * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:516 */
extern GType gst_task_get_type(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gsttask.h:169 */
extern BOOL CreateProcessA(LPCSTR , LPSTR , LPSECURITY_ATTRIBUTES , LPSECURITY_ATTRIBUTES , BOOL , DWORD , PVOID , LPCSTR , LPSTARTUPINFOA , LPPROCESS_INFORMATION );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1392 */
extern gboolean gst_element_query_position(GstElement * , GstFormat , gint64 * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:863 */
extern GstStateChangeReturn gst_element_get_state(GstElement * , GstState * , GstState * , GstClockTime );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:783 */
extern const gchar * gst_element_state_get_name(GstState );  /* C:/MinGW/include/gstreamer-1.0/gst/gstutils.h:826 */
extern void gst_message_parse_new_clock(GstMessage * , GstClock * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:473 */
extern void gst_message_parse_state_changed(GstMessage * , GstState * , GstState * , GstState * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:449 */
extern void gst_debug_bin_to_dot_file(GstBin * , GstDebugGraphDetails , const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstdebugutils.h:54 */
extern void gst_message_parse_error(GstMessage * , GError * * , gchar * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmessage.h:422 */
extern void g_main_loop_quit(GMainLoop * );  /* C:/MinGW/include/glib-2.0/glib/gmain.h:354 */
extern BOOL TerminateProcess(HANDLE , UINT );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2164 */
extern HINSTANCE ShellExecuteA(HWND , LPCSTR , LPCSTR , LPCSTR , LPCSTR , INT );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/shellapi.h:311 */
extern gint32 g_random_int_range(gint32 , gint32 );  /* C:/MinGW/include/glib-2.0/glib/grand.h:76 */
extern GOptionGroup * g_option_context_get_main_group(GOptionContext * );  /* C:/MinGW/include/glib-2.0/glib/goption.h:343 */
extern void g_option_context_set_ignore_unknown_options(GOptionContext * , gboolean );  /* C:/MinGW/include/glib-2.0/glib/goption.h:321 */
extern gboolean g_option_context_parse(GOptionContext * , gint * , gchar * * * , GError * * );  /* C:/MinGW/include/glib-2.0/glib/goption.h:328 */
extern void g_clear_error(GError * * );  /* C:/MinGW/include/glib-2.0/glib/gerror.h:92 */
extern int stricmp(const char * , const char * );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/string.h:94 */
extern char * __builtin_strchr(const char * , int );  /* <built-in>:0 */
extern GOptionContext * g_option_context_new(const gchar * );  /* C:/MinGW/include/glib-2.0/glib/goption.h:310 */
extern void g_option_context_add_main_entries(GOptionContext * , const GOptionEntry * , const gchar * );  /* C:/MinGW/include/glib-2.0/glib/goption.h:325 */
extern GOptionGroup * gst_init_get_option_group(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gst.h:91 */
extern void g_option_context_add_group(GOptionContext * , GOptionGroup * );  /* C:/MinGW/include/glib-2.0/glib/goption.h:339 */
extern void g_option_context_free(GOptionContext * );  /* C:/MinGW/include/glib-2.0/glib/goption.h:317 */
extern void gst_debug_set_threshold_for_name(const gchar * , GstDebugLevel );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:347 */
extern GIOStatus g_io_channel_read_line(GIOChannel * , gchar * * , gsize * , gsize * , GError * * );  /* C:/MinGW/include/glib-2.0/glib/giochannel.h:242 */
extern HANDLE GetCurrentProcess(void);  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1579 */
extern BOOL SetPriorityClass(HANDLE , DWORD );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:2111 */
extern HINSTANCE LoadLibraryA(LPCSTR );  /* c:/mingw/bin/../lib/gcc/mingw32/4.7.0/../../../../include/winbase.h:1890 */
extern void gst_init(int * , char * * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gst.h:87 */
extern void gst_debug_set_colored(gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:342 */
extern GstElement * gst_pipeline_new(const gchar * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpipeline.h:92 */
extern GstBus * gst_element_get_bus(GstElement * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstelement.h:738 */
extern guint gst_bus_add_watch(GstBus * , GstBusFunc , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbus.h:159 */
extern void gst_bus_enable_sync_message_emission(GstBus * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbus.h:178 */
extern GMainLoop * g_main_loop_new(GMainContext * , gboolean );  /* C:/MinGW/include/glib-2.0/glib/gmain.h:351 */
extern guint g_timeout_add(guint , GSourceFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gmain.h:448 */
extern void g_main_loop_run(GMainLoop * );  /* C:/MinGW/include/glib-2.0/glib/gmain.h:353 */
extern GIOChannel * g_io_channel_win32_new_fd(gint );  /* C:/MinGW/include/glib-2.0/glib/giochannel.h:358 */
extern guint g_io_add_watch(GIOChannel * , GIOCondition , GIOFunc , gpointer );  /* C:/MinGW/include/glib-2.0/glib/giochannel.h:207 */

/* Force-included into the twcshm C sources of the libtsii-jr backend (G:\OS2\libtsii\src\libtsii-jr\twcshm) when Videlicet
 * builds them (docs/TSII_OUTPUT.md). The sources stay unchanged; two calls are redirected:
 *  - CreateFileMappingA of a "Global\" section: where the process lacks SeCreateGlobalPrivilege the create fails
 *    (TwcShmMemory_Init would show a message box and exit). As the integration sandbox's shim does, an existing Global\
 *    section is opened, else an existing session-local one, else Global\ is created, and a denied create is retried
 *    session-local (Local\). Mutexes and events stay Global\ (creating those needs no privilege).
 *  - MessageBoxA: written to stderr instead of a dialog (no window on the user's desktop).
 *  - CreateMutexA / CreateEventA / CreateNamedPipeA / CreateFileA of the TwcShm objects and the TwcLibTsiiPipeline pipe:
 *    unchanged, unless a test gave a private name suffix (videlicet::viz::set_tsii_object_suffix), which keeps a test's
 *    objects apart from a pipeline running on the same machine. */
#ifndef VIDELICET_TWCSHM_SESSION_FALLBACK_H
#define VIDELICET_TWCSHM_SESSION_FALLBACK_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
HANDLE videlicet_twcshm_create_mapping(HANDLE file, LPSECURITY_ATTRIBUTES security, DWORD protect, DWORD size_high,
                                       DWORD size_low, LPCSTR name);
int videlicet_twcshm_message_box(HWND window, LPCSTR text, LPCSTR caption, UINT type);
HANDLE videlicet_twcshm_create_mutex(LPSECURITY_ATTRIBUTES security, BOOL owner, LPCSTR name);
HANDLE videlicet_twcshm_create_event(LPSECURITY_ATTRIBUTES security, BOOL manual, BOOL initial, LPCSTR name);
HANDLE videlicet_twcshm_create_named_pipe(LPCSTR name, DWORD open_mode, DWORD pipe_mode, DWORD instances, DWORD out_size,
                                          DWORD in_size, DWORD timeout, LPSECURITY_ATTRIBUTES security);
HANDLE videlicet_twcshm_create_file(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition,
                                    DWORD flags, HANDLE template_file);
#ifdef __cplusplus
}
#endif
#define CreateFileMappingA videlicet_twcshm_create_mapping
#define MessageBoxA videlicet_twcshm_message_box
#define CreateMutexA videlicet_twcshm_create_mutex
#define CreateEventA videlicet_twcshm_create_event
#define CreateNamedPipeA videlicet_twcshm_create_named_pipe
#define CreateFileA videlicet_twcshm_create_file
#endif

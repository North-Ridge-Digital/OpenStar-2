/* os2integ sandbox: shared declarations for the launcher and the shim.
 *
 * The integration runs start the original i2 stack (and our rebuilds) on this PC without
 * changing the PC: no admin, no junctions, no firewall rules, no registry writes.  Every
 * process of a run lives in one job object on an invisible desktop, and carries
 * os2integ_shim.dll, which (inside that process only):
 *   - redirects the unit's fixed paths (C:\Program Files\TWC, ...\vizrt, D:\TWC, C:\temp)
 *     to the stage directory, and refuses writes to the evidence drives;
 *   - binds every socket to loopback, refuses connects/sends to anything but loopback
 *     (multicast is forced onto the loopback interface, TTL <= 1), refuses DNS for
 *     anything but localhost;
 *   - refuses reboot/shutdown, clock and time-zone changes, service control, registry
 *     writes, event-log writes, driver loads;
 *   - lets the process open only processes of its own job for terminate/inject rights;
 *   - starts child processes only from allowed directories, on the same desktop, in the
 *     same job, with the shim injected before their first instruction (fail closed).
 * 32-bit only (the whole stack is x86).
 */
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#define OS2I_MAX_RULES 32
#define OS2I_MAX_PATH 520

typedef struct {
    WCHAR src[OS2I_MAX_PATH]; /* DOS form, upper case, no trailing backslash: C:\PROGRAM FILES\TWC */
    WCHAR dst[OS2I_MAX_PATH]; /* DOS form, as given, no trailing backslash */
} OS2I_REDIRECT;

typedef struct {
    WCHAR conf_path[OS2I_MAX_PATH];
    WCHAR log_path[OS2I_MAX_PATH];
    WCHAR desktop[128];      /* e.g. WinSta0\os2integ */
    WCHAR job_name[128];     /* e.g. os2integ_job_1234 (Local namespace) */
    WCHAR shim_path[OS2I_MAX_PATH];
    int n_redirect;
    OS2I_REDIRECT redirect[OS2I_MAX_RULES];
    int n_protect;
    WCHAR protect[OS2I_MAX_RULES][OS2I_MAX_PATH];   /* upper case DOS prefixes, no trailing backslash */
    int n_exec;
    WCHAR exec_allow[OS2I_MAX_RULES][OS2I_MAX_PATH]; /* upper case DOS prefixes, no trailing backslash */
    int n_host;
    char host_allow[OS2I_MAX_RULES][128];            /* lower case host names that may be resolved */
    int cpu_cap;             /* percent (1..100) of all CPUs, 0 = none */
    int normal_priority;     /* 1: NORMAL priority class (use with cpu_cap); 0: BELOW_NORMAL */
    WCHAR objtrace[OS2I_MAX_PATH]; /* viz.exe only: OBJECTBASE ctor/dtor trace file (objtrace.c) */
    WCHAR shm_suffix[64];    /* opt-in: suffix appended to TwcShm section names and the TwcLibTsiiPipeline pipe */
    int verbose;
} OS2I_CONF;

/* conf file format (UTF-8/ASCII, one key=value per line, '#' comments):
 *   log=G:\...\shim.log
 *   desktop=WinSta0\os2integ
 *   shim=G:\...\os2integ_shim.dll
 *   redirect=C:\Program Files\TWC|G:\OS2-stage\integ\stock\C\Program Files (x86)\TWC
 *   protect=I:\
 *   exec=G:\OS2-stage\integ\
 *   host=localhost
 *   cpu_cap=50
 *   shm_suffix=_iso           (optional; keeps TwcShm sections / TwcLibTsiiPipeline pipe apart from another run)
 *   job=os2integ_job_1234      (written by the launcher into the run's copy of the conf)
 */
int os2i_load_conf(const WCHAR *path, OS2I_CONF *c);

/* Inject the shim into a suspended process (created by us) and run os2i_shim_init(conf_path) in it.  Returns 1 on
 * success.  The process is not resumed. */
int os2i_inject(HANDLE hProcess, const WCHAR *shim_path, DWORD init_rva, const WCHAR *conf_path, WCHAR *err, int errlen);

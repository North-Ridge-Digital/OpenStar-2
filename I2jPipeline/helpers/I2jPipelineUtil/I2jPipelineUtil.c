/* I2jPipelineUtil.c -- install / uninstall the I2jPipeline performance counters.
 *
 * Reconstruction of I2jPipelineUtil.exe (29,696 bytes, PE timestamp
 * 0x56211F47 = 2015-10-16 16:01:11 UTC, MSVC 2010 "Debug" (MSVCR100D.dll,
 * /RTC), console; PDB
 * C:\Users\I2Dev\.jenkins\jobs\I2JrPipeline\workspace\i2Jr\pc\src\apps\prod\gstreamer\I2jInstallers\Debug\I2jPipelineUtil.pdb).
 * Byte-identical in the HD tree and on the Jr unit; shipped next to
 * I2JPipeline.exe together with the counter manifest i2jPc.man.
 * Raw export: decomp_native/I2jPipelineUtil/I2jPipelineUtil.c (main_0 @ 0x004113E0).
 *
 * It is an installer helper (its project lives in gstreamer\I2jInstallers),
 * NOT the "helper process" that I2JPipeline launches with --helperproc1/2
 * (that one is UdpMcTester or any other command, see docs/BUILDS.md).
 * The counters it registers are provided only by the Jr build of I2JPipeline
 * (I2jPcMgr.c with I2J_HAVE_PERFCOUNTERS); the HD build prints
 * "I2jPcMgr: Performance Counters Disabled!!!".
 *
 * Usage: I2jPipelineUtil [--ins-pc] [--uns-pc] [--wait] ...  (processed in order)
 *   --ins-pc   lodctr /m:I2jPc.man  "<exe dir>"
 *   --uns-pc   unlodctr /m:I2jPc.man
 *   --wait     wait for one character on stdin
 *   other      "Unknown arg[<i>] = <arg>"
 * Always returns 0 (the system() results are stored but never used).
 */
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 0x004113E0 */
int main(int argc, char **argv)
{
    char cmd[368];          /* Buffer, ebp-0x2AC */
    int rc = 0;             /* stored, never read */
    HMODULE hModule;
    size_t i;
    char exeDir[MAX_PATH];  /* Filename, ebp-0x118 */
    int j;

    printf("I2jPipelineUtil\n");
    hModule = GetModuleHandleW(NULL);
    GetModuleFileNameA(hModule, exeDir, MAX_PATH);
    for (i = strlen(exeDir) - 1; i != 0; --i) {
        if (exeDir[i] == '\\') {
            exeDir[i] = 0;
            break;
        }
    }
    SetCurrentDirectoryA(exeDir);

    for (j = 1; j < argc; ++j) {
        if (strcmp(argv[j], "--ins-pc") == 0) {
            printf("Installing Performance Counters\n");
            /* the format adds a space after the literal's own trailing space */
            sprintf(cmd, "%s \"%s\"", "lodctr /m:I2jPc.man ", exeDir);
            rc = system(cmd);
        } else if (strcmp(argv[j], "--uns-pc") == 0) {
            printf("Uninstalling Performance Counters\n");
            rc = system("unlodctr /m:I2jPc.man");
        } else if (strcmp(argv[j], "--wait") == 0) {
            getc(stdin);
        } else {
            printf("Unknown arg[%d] = %s\n", j, argv[j]);
        }
    }
    (void)rc;
    return 0;
}

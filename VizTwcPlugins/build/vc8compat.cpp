// Import thunks that the VC8-compiled objects of the SDK's evPluginLib.lib reference and the
// v143 / Universal CRT import libraries no longer provide.
//
// evPluginLib.lib (ThirdParty\vizrt-plugin-sdk-2.8, members .\Win32\Release.VC8\*.obj) was
// compiled against MSVCR80.dll, where printf and strdup were DLL exports, so its objects call
// them through the import pointers __imp__printf / __imp__strdup (nm: evPlugin_EVEREST.obj,
// evPlugin_PLUGIN_PARAMETER.obj, evQuaternion.obj, triangle1.obj). In the UCRT printf is an
// inline function over __stdio_common_vfprintf and strdup is only an oldnames alias, so no import
// library defines those two pointers. Defining the pointers here (x86 C decoration adds the
// leading underscore: _imp__printf -> __imp__printf) satisfies the references with the same
// behaviour. See docs/SDK_AND_TOOLCHAIN.md.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern "C" {

static int __cdecl vc8compat_printf(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    int n = vprintf(format, args);
    va_end(args);
    return n;
}

static char* __cdecl vc8compat_strdup(const char* s)
{
    return _strdup(s);
}

int (__cdecl* _imp__printf)(const char*, ...) = vc8compat_printf;
char* (__cdecl* _imp__strdup)(const char*) = vc8compat_strdup;

}

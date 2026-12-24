/*
 * hexrays_compat.h - what Hex-Rays pseudo-C needs to compile with arm-linux-gnueabi-gcc 14
 * (-std=gnu2x -fpermissive), for the DaVinci ARM drafts (src/davinci/tools/hr2c.py).
 * The macros follow IDA's defs.h semantics (little-endian ARM).  Not original code.
 */
#ifndef HEXRAYS_COMPAT_H
#define HEXRAYS_COMPAT_H
#include <stdint.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <ctype.h>
#include <getopt.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <termios.h>
#include <dirent.h>

typedef uint32_t _DWORD;
typedef uint16_t _WORD;
typedef uint8_t _BYTE;
typedef uint64_t _QWORD;
typedef struct { uint32_t w[4]; } _OWORD;     /* 16-byte block moves (Hex-Rays __int128) */
#define __int128 _OWORD
/* IDA's ARM NPTL pthread_mutex_t view (24 bytes) for structures Hex-Rays mistyped as mutexes */
typedef union { struct { int __lock; unsigned int __count; int __owner; int __kind; unsigned int __nusers;
    int __spins; }; long __align; char __size[24]; } ida_pthread_mutex_t;
#define _byteswap_ulong(x) __builtin_bswap32(x)
#define _byteswap_ushort(x) __builtin_bswap16(x)
#define _byteswap_uint64(x) __builtin_bswap64(x)
/* glibc defines __bswap_16/32 as static inline functions; with -fno-inline they would become calls */
#define __bswap_16(x) __builtin_bswap16(x)
#define __bswap_32(x) __builtin_bswap32(x)
#define __bswap_64(x) __builtin_bswap64(x)
#define qmemcpy memcpy
typedef int _BOOL4;
typedef char _BOOL1;
typedef uint8_t _UNKNOWN;
#define __int64 long long
#define __int32 int
#define __int16 short
#define __int8 char
#define __fastcall
#define __cdecl
#define __noreturn __attribute__((noreturn))
#define __spoils(...)
#ifndef nullptr
#define nullptr ((void *)0)
#endif

#define LAST_IND(x, part_type) (sizeof(x) / sizeof(part_type) - 1)
#define LOW_IND(x, part_type) 0
#define HIGH_IND(x, part_type) LAST_IND(x, part_type)
#define BYTEn(x, n) (*((_BYTE *)&(x) + (n)))
#define WORDn(x, n) (*((_WORD *)&(x) + (n)))
#define DWORDn(x, n) (*((_DWORD *)&(x) + (n)))
#define LOBYTE(x) BYTEn(x, 0)
#define LOWORD(x) WORDn(x, 0)
#define LODWORD(x) DWORDn(x, 0)
#define HIBYTE(x) BYTEn(x, sizeof(x) - 1)
#define HIWORD(x) WORDn(x, sizeof(x) / 2 - 1)
#define HIDWORD(x) DWORDn(x, 1)
#define BYTE1(x) BYTEn(x, 1)
#define BYTE2(x) BYTEn(x, 2)
#define BYTE3(x) BYTEn(x, 3)
#define BYTE4(x) BYTEn(x, 4)
#define BYTE5(x) BYTEn(x, 5)
#define BYTE6(x) BYTEn(x, 6)
#define BYTE7(x) BYTEn(x, 7)
#define WORD1(x) WORDn(x, 1)
#define WORD2(x) WORDn(x, 2)
#define WORD3(x) WORDn(x, 3)
#define SLOBYTE(x) (*((int8_t *)&(x)))
#define SHIBYTE(x) (*((int8_t *)&(x) + sizeof(x) - 1))
#define SLOWORD(x) (*((int16_t *)&(x)))
#define SHIWORD(x) (*((int16_t *)&(x) + sizeof(x) / 2 - 1))
#define SLODWORD(x) (*((int32_t *)&(x)))
#define SHIDWORD(x) (*((int32_t *)&(x) + 1))
#define SBYTE1(x) (*((int8_t *)&(x) + 1))
#define SBYTE2(x) (*((int8_t *)&(x) + 2))
#define SBYTE3(x) (*((int8_t *)&(x) + 3))
#define __PAIR64__(high, low) (((uint64_t)(uint32_t)(high) << 32) | (uint32_t)(low))
#define __SPAIR64__(high, low) ((int64_t)__PAIR64__(high, low))
/* __aeabi_uldivmod called by its IDA name (r0:r1 / r2:r3, quotient in r0:r1): see TWCEncode_gpp/TWCTsMux.c, TWCAudEnc_gpp/TWCAudEnc_gpp.c */
#define ida_aeabi_uldiv(nlo, nhi, dlo, dhi) (__PAIR64__((nhi), (nlo)) / __PAIR64__((dhi), (dlo)))
#define __ROR4__(x, n) ((uint32_t)(((uint32_t)(x) >> ((n) & 31)) | ((uint32_t)(x) << ((32 - (n)) & 31))))
#define __ROL4__(x, n) __ROR4__(x, 32 - (n))
#define __CFADD__(x, y) ((uint32_t)(x) > (uint32_t)((x) + (y)))
#define __CFSHL__(x, y) ((uint32_t)(((uint64_t)(x) >> (8 * sizeof(x) - (y))) & 1))
#define __CFSUB__(x, y) ((uint32_t)(x) < (uint32_t)(y))
#define abs32(x) abs(x)
#define COERCE_FLOAT(v) ({ union { uint32_t u; float f; } _c = { (uint32_t)(v) }; _c.f; })
#define COERCE_UNSIGNED_INT(v) ({ union { float f; uint32_t u; } _c = { (v) }; _c.u; })
#define COERCE_DOUBLE(v) ({ union { uint64_t u; double d; } _c = { (uint64_t)(v) }; _c.d; })
#define COERCE_UNSIGNED_INT64(v) ({ union { double d; uint64_t u; } _c = { (v) }; _c.u; })
#define JUMPOUT(x) __builtin_trap()
#define MEMORY ((volatile _DWORD *)0)
/* IDA's glibc type library names */
#define __fds_bits fds_bits
/* IDA shows glibc's double-underscore imports with one underscore */
#define _xpg_basename __xpg_basename
#define _ctype_b_loc __ctype_b_loc
#define _ctype_toupper_loc __ctype_toupper_loc
#define _ctype_tolower_loc __ctype_tolower_loc
#define _assert_fail __assert_fail
#define _libc_start_main __libc_start_main
#define _strtol_internal __strtol_internal
#define _strtoul_internal __strtoul_internal
#define _xstat __xstat
#define _fxstat __fxstat
#define _lxstat __lxstat
#define _xstat64 __xstat64
#define _fxstat64 __fxstat64
#define _cxa_atexit __cxa_atexit
#define _sigsetjmp __sigsetjmp
#define _h_errno_location __h_errno_location
char *__xpg_basename(char *);
typedef void (*__sighandler_t)(int);
int *_errno_location(void);
#define _errno_location __errno_location
#endif

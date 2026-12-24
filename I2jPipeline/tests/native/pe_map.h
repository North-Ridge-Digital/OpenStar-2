/* pe_map.h -- map the sections of an original PE32 image at their original
 * virtual addresses inside this (32-bit) process, without resolving imports
 * or running any of its code.  Pure functions of the original binary
 * (no imports, no CRT/global state) can then be called directly through a
 * function pointer at their original address.  The harness itself must be
 * linked at a base that does not overlap the image (see build script). */
#ifndef PE_MAP_H
#define PE_MAP_H
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

/* returns the mapping; *delta = mapping - preferred base */
static unsigned char *pe_map_image(const char *path, long *delta)
{
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *file, *base;
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *nt;
    IMAGE_SECTION_HEADER *sh;
    int i;

    if (!f) { fprintf(stderr, "cannot open %s\n", path); return NULL; }
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    file = (unsigned char *)malloc(n);
    if (fread(file, 1, n, f) != (size_t)n) { fclose(f); return NULL; }
    fclose(f);
    dos = (IMAGE_DOS_HEADER *)file;
    nt = (IMAGE_NT_HEADERS32 *)(file + dos->e_lfanew);
    base = (unsigned char *)VirtualAlloc((void *)(ULONG_PTR)nt->OptionalHeader.ImageBase,
                                         nt->OptionalHeader.SizeOfImage,
                                         MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (base == NULL) {
        /* preferred base occupied (e.g. by the WoW64 loader).  Map anywhere:
         * valid only for code without absolute address operands, which the
         * caller must have checked (run_native_tests.py does, with capstone). */
        base = (unsigned char *)VirtualAlloc(NULL, nt->OptionalHeader.SizeOfImage,
                                             MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        if (base == NULL) { fprintf(stderr, "cannot map %s\n", path); return NULL; }
        fprintf(stderr, "note: %s mapped at %p instead of 0x%08lX\n", path, (void *)base,
                (unsigned long)nt->OptionalHeader.ImageBase);
    }
    memcpy(base, file, nt->OptionalHeader.SizeOfHeaders);
    sh = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++) {
        DWORD sz = sh[i].SizeOfRawData < sh[i].Misc.VirtualSize || sh[i].Misc.VirtualSize == 0
                       ? sh[i].SizeOfRawData : sh[i].Misc.VirtualSize;
        if (sh[i].PointerToRawData && sz)
            memcpy(base + sh[i].VirtualAddress, file + sh[i].PointerToRawData, sz);
    }
    *delta = (long)(base - (unsigned char *)(ULONG_PTR)nt->OptionalHeader.ImageBase);
    free(file);
    return base;
}
#endif

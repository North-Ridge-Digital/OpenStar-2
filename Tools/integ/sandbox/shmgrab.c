/* shmgrab.c -- os2integ_shmgrab <seconds> <outdir>: read-only look at the libtsii-jr TwcVizGst shared memory
 * (viz <-> I2jPipeline). Opens TwcShmMemVizGst / TwcShmMemVizGstFrames (Global\, else the sandbox's
 * Local\ fallback) with FILE_MAP_READ only. Every second it prints the control block (numFrames, size,
 * ready flags, timestamp[0] (pipeline/output) and [1] (renderer), totVizFrames, vizConnects, vizDups);
 * at the end it writes every frame slot's video as <outdir>\slot<N>.bmp.
 * Layout: G:\OS2\libtsii\docs\shared-memory.md section 2.
 *
 * The slot holds RGBA bytes, top row first (stock viz glReadPixels(GL_RGBA); Videlicet read_gl_order).
 * A 32-bit BI_RGB BMP is B,G,R,A with a positive height stored bottom-up, so the preview is written
 * with rows reversed (slot row h-1 -> BMP row 0) and R/B swapped per pixel: slotN.bmp is upright and
 * its colours are the on-screen colours (as System.Drawing / normal viewers read a BMP).
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#pragma pack(push, 1)
typedef struct { long long pts; int vitc, vitcSn; } TS;
#pragma pack(pop)

static HANDLE open_map(const char *name)
{
    char g[128];
    HANDLE h;
    sprintf(g, "Global\\%s", name);
    h = OpenFileMappingA(FILE_MAP_READ, FALSE, g);
    if (!h) { sprintf(g, "Local\\%s", name); h = OpenFileMappingA(FILE_MAP_READ, FALSE, g); }
    if (h) printf("opened %s\n", g);
    return h;
}

static void vitc_str(int v, char *s) { sprintf(s, "%02d:%02d:%02d:%02d", (v >> 24) & 255, (v >> 16) & 255, (v >> 8) & 255, v & 255); }

int main(int argc, char **argv)
{
    int secs = argc > 1 ? atoi(argv[1]) : 10, i;
    const char *out = argc > 2 ? argv[2] : ".";
    HANDLE hc = open_map("TwcShmMemVizGst"), hf;
    BYTE *c, *f;
    DWORD nf, fs, w, hgt, vo;
    if (!hc) { printf("no TwcShmMemVizGst\n"); return 1; }
    c = (BYTE *)MapViewOfFile(hc, FILE_MAP_READ, 0, 0, 128);
    if (!c) { printf("map control failed %lu\n", GetLastError()); return 1; }
    nf = *(DWORD *)(c + 0); fs = *(DWORD *)(c + 4); w = *(DWORD *)(c + 8); hgt = *(DWORD *)(c + 12); vo = *(DWORD *)(c + 16);
    printf("numFrames %lu frameSize %lu vid %lux%lu vidOffset %lu audOffset %lu audChans %lu\n",
           nf, fs, w, hgt, vo, *(DWORD *)(c + 20), *(DWORD *)(c + 24));
    for (i = 0; i < secs; i++) {
        TS t0 = *(TS *)(c + 40), t1 = *(TS *)(c + 56);
        char a[16], b[16];
        vitc_str(t0.vitc, a); vitc_str(t1.vitc, b);
        printf("%lu ready %lu/%lu  ts0 pts %.3f vitc %s sn %d | ts1 pts %.3f vitc %s sn %d | totVizFrames %lu connects %lu dups %lu\n",
               GetTickCount(), *(DWORD *)(c + 28), *(DWORD *)(c + 32), t0.pts / 1e9, a, t0.vitcSn, t1.pts / 1e9, b, t1.vitcSn,
               *(DWORD *)(c + 112), *(DWORD *)(c + 116), *(DWORD *)(c + 120));
        fflush(stdout);
        Sleep(1000);
    }
    hf = open_map("TwcShmMemVizGstFrames");
    if (!hf || !nf || !fs || !w || !hgt) { printf("no frames mapping\n"); return 0; }
    f = (BYTE *)MapViewOfFile(hf, FILE_MAP_READ, 0, 0, 0);
    if (!f) { printf("map frames failed %lu\n", GetLastError()); return 1; }
    for (i = 0; i < (int)nf; i++) {
        BYTE *v = f + (size_t)i * fs + vo;
        char path[MAX_PATH];
        BITMAPFILEHEADER bf = { 0 };
        BITMAPINFOHEADER bi = { 0 };
        FILE *o;
        DWORD bytes = w * hgt * 4, nz = 0, k;
        for (k = 0; k < bytes; k += 4096) if (v[k] | v[k + 1] | v[k + 2]) nz++;
        sprintf(path, "%s\\slot%d.bmp", out, i);
        o = fopen(path, "wb");
        if (!o) continue;
        bf.bfType = 0x4D42; bf.bfOffBits = sizeof bf + sizeof bi; bf.bfSize = bf.bfOffBits + bytes;
        bi.biSize = sizeof bi; bi.biWidth = w; bi.biHeight = hgt; bi.biPlanes = 1; bi.biBitCount = 32; bi.biSizeImage = bytes;
        fwrite(&bf, sizeof bf, 1, o); fwrite(&bi, sizeof bi, 1, o);
        {
            BYTE *row = (BYTE *)malloc((size_t)w * 4);
            DWORD y, x;
            for (y = 0; row && y < hgt; y++) {
                const BYTE *s = v + (size_t)(hgt - 1 - y) * w * 4;   /* slot is top-down; BMP rows are bottom-up */
                for (x = 0; x < w; x++) {                            /* slot RGBA -> BMP BGRA */
                    row[x * 4 + 0] = s[x * 4 + 2];
                    row[x * 4 + 1] = s[x * 4 + 1];
                    row[x * 4 + 2] = s[x * 4 + 0];
                    row[x * 4 + 3] = 255;
                }
                fwrite(row, 4, w, o);
            }
            free(row);
        }
        fclose(o);
        printf("slot %d: header ts %lld fill %lu, nonblack samples %lu/%lu -> %s\n", i, *(long long *)(f + (size_t)i * fs),
               *(DWORD *)(f + (size_t)i * fs + 40), nz, bytes / 4096, path);
    }
    return 0;
}

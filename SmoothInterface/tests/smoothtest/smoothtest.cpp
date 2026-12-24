// smoothtest.cpp - differential test of imagesmooth2.dll: original (VC9) vs. rebuilt (v143).
//
// usage: smoothtest.exe <original imagesmooth2.dll> <rebuilt imagesmooth2.dll> <unit ColorValues.xml> <work dir>
//
// Both DLLs are loaded side by side (Win32 process) and driven through their decorated
// exports.  The harness patches the import tables of both modules:
//   * allocation (original: operator new/delete/delete[] imported from MSVCR90; rebuilt:
//     malloc/free from the UCRT) -> a private heap whose blocks are filled with a known byte
//     pattern ("pattern mode").  The original reads uninitialised heap memory in a few
//     places (image_blur's column buffer, the unfilled tail of the expansion table), so
//     with the CRT heaps the two DLLs would see different garbage.  In "natural mode" the
//     allocation hooks are removed and the inputs keep a 30 pixel empty margin, as the unit
//     does (GDIRadarFullSteps passes buffer = 30).
//   * CreateFileA / fopen_s -> requests for ".../ColorValues.xml" are redirected to a file
//     chosen by the test, so palette loading from XML can be compared without touching
//     C:\Program Files.
//
// Every comparison is exact: output bytes, scores and densities for all five precipitation
// types (plus out-of-range types), palettes, table builders and nearBorder.

#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------------------
// Exports (thiscall members are called through __fastcall with a dummy EDX argument).

typedef void* (__cdecl* CreateFn)(unsigned char*, short, short, short, short, float, short, short, bool);
typedef void (__cdecl* DeleteFn)(void*);
typedef unsigned char* (__fastcall* ProcessFn)(void*, void*);
typedef unsigned int (__fastcall* ScoreFn)(void*, void*, int);
typedef const char* (__fastcall* ErrorStrFn)(void*, void*);
typedef void (__fastcall* ExpandFn)(void*, void*, unsigned char*, short, bool);
typedef void (__fastcall* ContractFn)(void*, void*, unsigned char*, short, float, bool);
// Returned in AL; the original can return any non-zero byte for "true" (see nearBorder).
typedef unsigned char (__fastcall* NearBorderFn)(void*, void*, int, int, short, short, short);
typedef void* (__cdecl* InstanceFn)();
typedef unsigned char* (__fastcall* ColorsFn)(void*, void*);
typedef int (__fastcall* IntFn)(void*, void*);

struct Dll
{
    const char* label;
    HMODULE module;
    CreateFn create;
    DeleteFn destroy;
    ProcessFn process;
    ScoreFn score;
    ScoreFn density;
    ErrorStrFn errorStr;
    ExpandFn expand;
    ContractFn contract;
    NearBorderFn nearBorder;
    InstanceFn instance;
    ColorsFn inputColors;
    ColorsFn outputColors;
    IntFn colorCount;
    IntFn loadIfChanged;
};

static FARPROC must(HMODULE m, const char* name)
{
    FARPROC p = GetProcAddress(m, name);
    if (!p)
    {
        fprintf(stderr, "missing export %s\n", name);
        exit(2);
    }
    return p;
}

static void bind(Dll& d)
{
    HMODULE m = d.module;
    d.create = (CreateFn)must(m, "?Create@Smooth_Image@@SAPAV1@PAEFFFFMFF_N@Z");
    d.destroy = (DeleteFn)must(m, "?Delete@Smooth_Image@@SAXPAV1@@Z");
    d.process = (ProcessFn)must(m, "?process_image@Smooth_Image@@QAEPAEXZ");
    d.score = (ScoreFn)must(m, "?GetPrecipitationScore@Smooth_Image@@QBEIH@Z");
    d.density = (ScoreFn)must(m, "?GetPrecipitationDensity@Smooth_Image@@QBEIH@Z");
    d.errorStr = (ErrorStrFn)must(m, "?Error_Str@Smooth_Image@@QBEPBDXZ");
    d.expand = (ExpandFn)must(m, "?fill_pixel_expansion_table@Smooth_Image@@AAEXPAEF_N@Z");
    d.contract = (ContractFn)must(m, "?fill_pixel_contraction_table@Smooth_Image@@AAEXPAEFM_N@Z");
    d.nearBorder = (NearBorderFn)must(m, "?nearBorder@Smooth_Image@@AAE?B_NHHFFF@Z");
    d.instance = (InstanceFn)must(m, "?instance@colorValues@@SAPAV1@XZ");
    d.inputColors = (ColorsFn)must(m, "?getInputColors@colorValues@@QAEPAUcolor_values@@XZ");
    d.outputColors = (ColorsFn)must(m, "?getOutputColors@colorValues@@QAEPAUcolor_values@@XZ");
    d.colorCount = (IntFn)must(m, "?getColorCount@colorValues@@QBEHXZ");
    d.loadIfChanged = (IntFn)must(m, "?loadColorValuesIfChanged@colorValues@@QAEHXZ");
}

// ---------------------------------------------------------------------------------------
// Import-table patching.

static void** findImport(HMODULE module, const char* dllSubstr, const char* func)
{
    BYTE* base = (BYTE*)module;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress)
        return 0;
    for (IMAGE_IMPORT_DESCRIPTOR* d = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); d->Name; ++d)
    {
        std::string name = (const char*)(base + d->Name);
        for (auto& c : name)
            c = (char)tolower((unsigned char)c);
        if (dllSubstr && name.find(dllSubstr) == std::string::npos)
            continue;
        IMAGE_THUNK_DATA* names = (IMAGE_THUNK_DATA*)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA* addrs = (IMAGE_THUNK_DATA*)(base + d->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++addrs)
        {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal))
                continue;
            IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*)(base + names->u1.AddressOfData);
            if (strcmp((const char*)ibn->Name, func) == 0)
                return (void**)&addrs->u1.Function;
        }
    }
    return 0;
}

static void* patch(void** slot, void* value)
{
    DWORD old;
    VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old);
    void* prev = *slot;
    *slot = value;
    VirtualProtect(slot, sizeof(void*), old, &old);
    return prev;
}

// ---------------------------------------------------------------------------------------
// Pattern allocator.

static HANDLE g_heap;
static unsigned char g_pattern = 0xA5;
static const size_t kSlack = 256; // over-reads past a block also see the pattern

static void* patternAlloc(size_t size)
{
    void* p = HeapAlloc(g_heap, 0, size + kSlack);
    if (p)
        memset(p, g_pattern, size + kSlack);
    return p;
}

static void patternFree(void* p)
{
    if (p)
        HeapFree(g_heap, 0, p);
}

static void* __cdecl hookNew(size_t n) { return patternAlloc(n); }
static void __cdecl hookDelete(void* p) { patternFree(p); }

struct AllocHooks
{
    struct Slot { void** slot; void* hook; void* original; };
    std::vector<Slot> slots;
    void add(HMODULE m, const char* dll, const char* func, void* hook)
    {
        void** s = findImport(m, dll, func);
        if (!s)
        {
            fprintf(stderr, "import %s!%s not found\n", dll, func);
            exit(2);
        }
        slots.push_back({ s, hook, *s });
    }
    void enable() { for (auto& s : slots) patch(s.slot, s.hook); }
    void disable() { for (auto& s : slots) patch(s.slot, s.original); }
};

// ---------------------------------------------------------------------------------------
// ColorValues.xml redirection.

static std::string g_xmlPath;
typedef HANDLE(WINAPI* CreateFileAFn)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef int(__cdecl* FopenSFn)(FILE**, const char*, const char*);
static CreateFileAFn g_createFileOrig[2];
static FopenSFn g_fopenOrig[2];

static const char* redirect(const char* path)
{
    if (path && strstr(path, "ColorValues.xml"))
        return g_xmlPath.c_str();
    return path;
}

template <int I>
static HANDLE WINAPI hookCreateFileA(LPCSTR name, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD f, HANDLE t)
{
    return g_createFileOrig[I](redirect(name), a, s, sa, c, f, t);
}

template <int I>
static int __cdecl hookFopenS(FILE** fp, const char* name, const char* mode)
{
    return g_fopenOrig[I](fp, redirect(name), mode);
}

// ---------------------------------------------------------------------------------------
// Reporting.

static int g_cases = 0, g_failures = 0;

static void fail(const char* what, const std::string& detail)
{
    ++g_failures;
    printf("  DIFF %s: %s\n", what, detail.c_str());
}

static std::string fmt(const char* f, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, f);
    vsnprintf(buf, sizeof(buf), f, ap);
    va_end(ap);
    return buf;
}

// ---------------------------------------------------------------------------------------
// Synthetic radar images built from the currently loaded input palette.

struct Rng
{
    unsigned int s;
    unsigned int next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    double unit() { return (next() & 0xFFFFFF) / 16777216.0; }
    int range(int lo, int hi) { return lo + (int)(next() % (unsigned)(hi - lo + 1)); }
};

struct PaletteEntry { int index, type; unsigned char r, g, b; };

// First entry per distinct colour, like map::insert in Smooth_Image::init.
static std::vector<PaletteEntry> effectivePalette(const unsigned char* colors)
{
    std::vector<PaletteEntry> out;
    for (int i = 0; i < 73; ++i)
    {
        const unsigned char* e = colors + 16 * i;
        PaletteEntry p = { *(int*)e, *(int*)(e + 4), e[8], e[9], e[10] };
        bool dup = false;
        for (auto& q : out)
            dup |= q.r == p.r && q.g == p.g && q.b == p.b;
        if (!dup)
            out.push_back(p);
    }
    return out;
}

struct Blob { double x, y, sx, sy, a; };

static std::vector<unsigned char> makeImage(int w, int h, int margin, unsigned seed, const std::vector<PaletteEntry>& pal)
{
    Rng rng = { seed * 2654435761u + 12345u };
    std::vector<unsigned char> img((size_t)w * h * 4, 0);
    std::vector<Blob> intensity, kind;
    int nb = 2 + rng.range(0, 5);
    for (int i = 0; i < nb; ++i)
        intensity.push_back({ rng.unit() * w, rng.unit() * h, 2 + rng.unit() * w / 3.0, 2 + rng.unit() * h / 3.0, 0.4 + rng.unit() });
    for (int i = 0; i < 3; ++i)
        kind.push_back({ rng.unit() * w, rng.unit() * h, 3 + rng.unit() * w / 2.0, 3 + rng.unit() * h / 2.0, 1.0 });
    // Palette entries grouped by type (index > 0 only; index 0 is black).
    std::vector<PaletteEntry> byType[4];
    for (auto& p : pal)
        if (p.index > 0 && p.type >= 0 && p.type < 4)
            byType[p.type].push_back(p);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            unsigned char* px = &img[((size_t)y * w + x) * 4];
            px[3] = (unsigned char)rng.next(); // ignored by the DLL
            if (x < margin || y < margin || x >= w - margin || y >= h - margin)
            {
                px[3] = 0;
                continue;
            }
            unsigned r = rng.next() % 1000;
            if (r < 8) // colour not in the palette
            {
                px[0] = (unsigned char)rng.next(); px[1] = (unsigned char)rng.next(); px[2] = (unsigned char)rng.next();
                continue;
            }
            if (r < 14) // black
                continue;
            double f = 0;
            for (auto& b : intensity)
                f += b.a * exp(-((x - b.x) * (x - b.x) / (2 * b.sx * b.sx) + (y - b.y) * (y - b.y) / (2 * b.sy * b.sy)));
            f += (rng.unit() - 0.5) * 0.15;
            const PaletteEntry* chosen = 0;
            if (f < 0.2)
            {
                if (rng.next() % 3 == 0 && !byType[0].empty())
                    chosen = &byType[0][rng.next() % byType[0].size()]; // grey "no precip"
            }
            else
            {
                double k[3];
                for (int t = 0; t < 3; ++t)
                {
                    const Blob& b = kind[t];
                    k[t] = exp(-((x - b.x) * (x - b.x) / (2 * b.sx * b.sx) + (y - b.y) * (y - b.y) / (2 * b.sy * b.sy))) + rng.unit() * 0.2;
                }
                int type = k[0] >= k[1] && k[0] >= k[2] ? 1 : (k[1] >= k[2] ? 2 : 3);
                auto& list = byType[type];
                if (!list.empty())
                {
                    int want = 1 + (int)((f - 0.2) * 14.0);
                    const PaletteEntry* best = &list[0];
                    for (auto& p : list)
                        if (abs(p.index - want) < abs(best->index - want))
                            best = &p;
                    chosen = best;
                }
            }
            if (chosen)
            {
                px[0] = chosen->b; px[1] = chosen->g; px[2] = chosen->r;
            }
        }
    }
    return img;
}

// ---------------------------------------------------------------------------------------

struct Case { short w, h, radius, scale; float round; short drop, gauss; bool alt; int margin; unsigned seed; };

struct Result
{
    std::vector<unsigned char> out;
    unsigned scores[8], dens[5];
};

static Result runOne(Dll& d, const Case& c, const std::vector<unsigned char>& input)
{
    Result r;
    std::vector<unsigned char> buf(input);
    void* obj = d.create(buf.data(), c.w, c.h, c.radius, c.scale, c.round, c.drop, c.gauss, c.alt);
    unsigned char* out = d.process(obj, 0);
    r.out.assign(out, out + (size_t)c.w * c.h * 4);
    int types[8] = { 0, 1, 2, 3, 4, -1, 5, 100 };
    for (int i = 0; i < 8; ++i)
        r.scores[i] = d.score(obj, 0, types[i]);
    for (int i = 0; i < 5; ++i)
        r.dens[i] = d.density(obj, 0, i);
    d.destroy(obj);
    return r;
}

static std::string caseName(const Case& c)
{
    return fmt("%dx%d r=%d s=%d round=%g drop=%d gauss=%d alt=%d margin=%d seed=%u", c.w, c.h, c.radius, c.scale,
               c.round, c.drop, c.gauss, c.alt ? 1 : 0, c.margin, c.seed);
}

static bool compareCase(Dll& a, Dll& b, const Case& c, bool verbose)
{
    ++g_cases;
    auto pal = effectivePalette(a.inputColors(a.instance(), 0));
    auto img = makeImage(c.w, c.h, c.margin, c.seed, pal);
    Result ra = runOne(a, c, img);
    Result rb = runOne(b, c, img);
    bool ok = true;
    size_t ndiff = 0, first = (size_t)-1;
    for (size_t i = 0; i < ra.out.size(); ++i)
        if (ra.out[i] != rb.out[i])
        {
            if (first == (size_t)-1)
                first = i;
            ++ndiff;
        }
    if (ndiff)
    {
        size_t px = first / 4;
        fail(caseName(c).c_str(), fmt("%zu output bytes differ, first at pixel (%zu,%zu) byte %zu: %u vs %u", ndiff,
                                     px % c.w, px / c.w, first % 4, ra.out[first], rb.out[first]));
        ok = false;
    }
    if (memcmp(ra.scores, rb.scores, sizeof(ra.scores)) || memcmp(ra.dens, rb.dens, sizeof(ra.dens)))
    {
        fail(caseName(c).c_str(), fmt("scores %u/%u/%u/%u/%u vs %u/%u/%u/%u/%u", ra.scores[0], ra.scores[1], ra.scores[2],
                                     ra.scores[3], ra.scores[4], rb.scores[0], rb.scores[1], rb.scores[2], rb.scores[3], rb.scores[4]));
        ok = false;
    }
    if (verbose || !ok)
    {
        size_t opaque = 0;
        for (size_t i = 3; i < ra.out.size(); i += 4)
            opaque += ra.out[i] != 0;
        printf("  %s %s  opaque=%zu score[N,R,M,S,T]=%u,%u,%u,%u,%u density=%u,%u,%u,%u,%u\n", ok ? "same" : "DIFF",
               caseName(c).c_str(), opaque, ra.scores[0], ra.scores[1], ra.scores[2], ra.scores[3], ra.scores[4],
               ra.dens[0], ra.dens[1], ra.dens[2], ra.dens[3], ra.dens[4]);
    }
    return ok;
}

static void comparePalettes(Dll& a, Dll& b, const char* phase)
{
    ++g_cases;
    void* ia = a.instance();
    void* ib = b.instance();
    bool ok = true;
    if (memcmp(a.inputColors(ia, 0), b.inputColors(ib, 0), 73 * 16))
        fail(phase, "input palettes differ"), ok = false;
    if (memcmp(a.outputColors(ia, 0), b.outputColors(ib, 0), 73 * 16))
        fail(phase, "output palettes differ"), ok = false;
    if (a.colorCount(ia, 0) != b.colorCount(ib, 0))
        fail(phase, "color counts differ"), ok = false;
    printf("  %s palettes (%s), color count %d\n", ok ? "same" : "DIFF", phase, a.colorCount(ia, 0));
}

static void compareLoad(Dll& a, Dll& b, const char* phase)
{
    ++g_cases;
    int ra = a.loadIfChanged(a.instance(), 0);
    int rb = b.loadIfChanged(b.instance(), 0);
    if (ra != rb)
        fail(phase, fmt("loadColorValuesIfChanged %d vs %d", ra, rb));
    printf("  %s loadColorValuesIfChanged (%s) = %d / %d\n", ra == rb ? "same" : "DIFF", phase, ra, rb);
}

static void compareTables(Dll& a, Dll& b)
{
    void* oa = a.create(0, 32, 32, 2, 8, 0.5f, 0, 0, false);
    void* ob = b.create(0, 32, 32, 2, 8, 0.5f, 0, 0, false);
    const float rounds[] = { 0.0f, 0.25f, 0.4f, 0.5f, 0.6f, 0.9f, 0.99f, 1.0f, 1.5f, -0.5f, 3.75f };
    int n = 0, bad = 0;
    for (int scale = -8; scale <= 64; ++scale)
    {
        if (scale == 0)
            continue;
        for (int alt = 0; alt < 2; ++alt)
        {
            unsigned char ta[256], tb[256];
            memset(ta, 0xCC, 256);
            memset(tb, 0xCC, 256);
            a.expand(oa, 0, ta, (short)scale, alt != 0);
            b.expand(ob, 0, tb, (short)scale, alt != 0);
            ++n;
            if (memcmp(ta, tb, 256))
                ++bad, fail("fill_pixel_expansion_table", fmt("scale=%d alt=%d", scale, alt));
            for (float r : rounds)
            {
                memset(ta, 0xCC, 256);
                memset(tb, 0xCC, 256);
                a.contract(oa, 0, ta, (short)scale, r, alt != 0);
                b.contract(ob, 0, tb, (short)scale, r, alt != 0);
                ++n;
                if (memcmp(ta, tb, 256))
                    ++bad, fail("fill_pixel_contraction_table", fmt("scale=%d round=%g alt=%d", scale, r, alt));
            }
        }
    }
    g_cases += n;
    printf("  %s table builders: %d calls compared (256 bytes each)\n", bad ? "DIFF" : "same", n);

    n = bad = 0;
    const short borders[] = { 0, 1, 2, 7, 8, 255, 256, 257, -1, -256 };
    for (short border : borders)
        for (int x = -3; x <= 20; ++x)
            for (int y = -3; y <= 20; ++y)
                for (short w = 8; w <= 18; w += 5)
                {
                    short h = (short)(w + 2);
                    // Only zero / non-zero is meaningful: the caller tests AL (movzx/test).
                    bool va = a.nearBorder(oa, 0, x, y, w, h, border) != 0;
                    bool vb = b.nearBorder(ob, 0, x, y, w, h, border) != 0;
                    ++n;
                    if (va != vb)
                        ++bad, fail("nearBorder", fmt("x=%d y=%d w=%d h=%d border=%d: %d vs %d", x, y, w, h, border, va, vb));
                }
    g_cases += n;
    printf("  %s nearBorder: %d calls compared\n", bad ? "DIFF" : "same", n);

    ++g_cases;
    const char* ea = a.errorStr(oa, 0);
    const char* eb = b.errorStr(ob, 0);
    if (strcmp(ea, eb))
        fail("Error_Str", fmt("'%s' vs '%s'", ea, eb));
    printf("  %s Error_Str() = \"%s\"\n", strcmp(ea, eb) ? "DIFF" : "same", ea);
    a.destroy(oa);
    b.destroy(ob);
}

static std::vector<Case> patternCases()
{
    std::vector<Case> cases;
    // Targeted cases: the parameter sets of SmoothConfig.xml on the unit, with and without margin.
    const Case unit[] = {
        { 320, 240, 8, 7, 0.9f, 0, 0, true, 30, 1 },
        { 320, 240, 4, 8, 0.5f, 0, 0, true, 30, 2 },
        { 320, 240, 0, 14, 0.5f, 0, 0, true, 30, 3 },
        { 320, 240, 0, 8, 0.5f, 0, 0, true, 30, 4 },
        { 320, 240, 8, 7, 0.9f, 0, 0, true, 0, 5 },
        { 320, 240, 4, 8, 0.5f, 0, 0, true, 0, 6 },
        { 320, 240, 0, 14, 0.5f, 0, 0, true, 0, 7 },
        { 160, 120, 8, 7, 0.9f, 3, 1, true, 0, 8 },
        { 160, 120, 4, 8, 0.5f, 2, 1, false, 0, 9 },
        { 160, 120, 0, 8, 0.5f, 2, 1, false, 0, 10 },
        { 160, 120, 0, 20, 0.5f, 1, 1, false, 0, 11 },   // scale 20: expansion entries 12..18 unfilled
    };
    for (const Case& c : unit)
        cases.push_back(c);

    const short sizes[][2] = { { 24, 20 }, { 31, 29 }, { 40, 30 }, { 64, 64 }, { 101, 77 }, { 160, 120 }, { 257, 131 }, { 320, 240 } };
    const short radii[] = { 0, 1, 2, 3, 4, 5, 8 };
    const short scales[] = { 4, 5, 6, 7, 8, 9, 10, 12, 13, 14, 16, 20 };
    const float rounds[] = { 0.0f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f, 1.5f };
    const short drops[] = { 0, 0, 1, 2, 4 };
    Rng rng = { 0xC0FFEEu };
    while (cases.size() < 160)
    {
        Case c;
        auto& s = sizes[rng.next() % 8];
        c.w = s[0];
        c.h = s[1];
        c.radius = radii[rng.next() % 7];
        if (2 * c.radius + 2 > c.w || 2 * c.radius + 2 > c.h)
            continue;
        c.scale = scales[rng.next() % 12];
        c.round = rounds[rng.next() % 7];
        c.drop = drops[rng.next() % 5];
        c.gauss = (short)(rng.next() % 2);
        c.alt = (rng.next() % 2) != 0;
        c.margin = (int)(rng.next() % 3) * 2;
        c.seed = 1000 + (unsigned)cases.size();
        cases.push_back(c);
    }
    return cases;
}

static std::vector<Case> naturalCases()
{
    std::vector<Case> cases;
    const short sizes[][2] = { { 120, 100 }, { 200, 150 }, { 380, 290 } };
    // radius, scale, round from SmoothConfig.xml (ValidRanges + DefaultRange); dropShadow/gaussian 0 there,
    // but also run them on.
    const struct { short r, s; float round; } cfg[] = { { 8, 7, 0.9f }, { 4, 8, 0.5f }, { 0, 14, 0.5f }, { 0, 8, 0.5f } };
    unsigned seed = 5000;
    for (auto& s : sizes)
        for (auto& p : cfg)
            for (int extra = 0; extra < 2; ++extra)
                cases.push_back({ s[0], s[1], p.r, p.s, p.round, (short)(extra ? 2 : 0), (short)extra, true, 30, seed++ });
    return cases;
}

static void writeFile(const std::string& path, const std::string& text)
{
    FILE* f = fopen(path.c_str(), "wb");
    fwrite(text.data(), 1, text.size(), f);
    fclose(f);
}

static std::string readFile(const std::string& path)
{
    std::string s;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f)
    {
        fprintf(stderr, "cannot read %s\n", path.c_str());
        exit(2);
    }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        s.append(buf, n);
    fclose(f);
    return s;
}

static void replaceAll(std::string& s, const std::string& from, const std::string& to, int maxCount = -1)
{
    size_t pos = 0;
    while (maxCount != 0 && (pos = s.find(from, pos)) != std::string::npos)
    {
        s.replace(pos, from.size(), to);
        pos += to.size();
        --maxCount;
    }
}

int main(int argc, char** argv)
{
    if (argc < 5)
    {
        fprintf(stderr, "usage: smoothtest <original dll> <rebuilt dll> <unit ColorValues.xml> <work dir>\n");
        return 2;
    }
    std::string work = argv[4];
    g_heap = HeapCreate(0, 0, 0);

    Dll dlls[2] = {};
    dlls[0].label = "original";
    dlls[1].label = "rebuilt";
    for (int i = 0; i < 2; ++i)
    {
        dlls[i].module = LoadLibraryExA(argv[1 + i], 0, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!dlls[i].module)
        {
            fprintf(stderr, "LoadLibrary %s failed: %lu\n", argv[1 + i], GetLastError());
            return 2;
        }
        bind(dlls[i]);
    }
    Dll& A = dlls[0];
    Dll& B = dlls[1];

    AllocHooks hooks;
    hooks.add(A.module, "msvcr90", "??2@YAPAXI@Z", (void*)hookNew);
    // operator new[] (0x10010C4A) is linked statically and calls the imported operator new.
    hooks.add(A.module, "msvcr90", "??3@YAXPAX@Z", (void*)hookDelete);
    hooks.add(A.module, "msvcr90", "??_V@YAXPAX@Z", (void*)hookDelete);
    hooks.add(B.module, "crt", "malloc", (void*)hookNew);
    hooks.add(B.module, "crt", "free", (void*)hookDelete);

    void** s;
    s = findImport(A.module, "kernel32", "CreateFileA");
    g_createFileOrig[0] = (CreateFileAFn)patch(s, (void*)&hookCreateFileA<0>);
    s = findImport(B.module, "kernel32", "CreateFileA");
    g_createFileOrig[1] = (CreateFileAFn)patch(s, (void*)&hookCreateFileA<1>);
    s = findImport(A.module, "msvcr90", "fopen_s");
    g_fopenOrig[0] = (FopenSFn)patch(s, (void*)&hookFopenS<0>);
    s = findImport(B.module, "crt", "fopen_s");
    g_fopenOrig[1] = (FopenSFn)patch(s, (void*)&hookFopenS<1>);

    hooks.enable();
    std::vector<Case> pcases = patternCases();

    // Phase 0: ColorValues.xml missing -> built-in palettes.
    printf("phase 0: ColorValues.xml missing (built-in palettes), pattern 0x%02X\n", g_pattern);
    g_xmlPath = work + "\\missing\\ColorValues.xml";
    A.instance();
    B.instance();
    compareLoad(A, B, "missing file");
    comparePalettes(A, B, "built-in");
    compareTables(A, B);
    for (auto& c : pcases)
        compareCase(A, B, c, false);

    // Phase 1: the unit's ColorValues.xml.
    printf("phase 1: unit ColorValues.xml\n");
    std::string unitXml = readFile(argv[3]);
    g_xmlPath = work + "\\unit\\ColorValues.xml";
    CreateDirectoryA((work + "\\unit").c_str(), 0);
    writeFile(g_xmlPath, unitXml);
    compareLoad(A, B, "unit file, first call");
    compareLoad(A, B, "unit file, second call (unchanged)");
    comparePalettes(A, B, "unit");
    const unsigned char patterns[] = { 0xA5, 0x00, 0xFF, 0x13 };
    for (unsigned char p : patterns)
    {
        g_pattern = p;
        printf(" heap pattern 0x%02X\n", p);
        for (auto& c : pcases)
            compareCase(A, B, c, p == 0xA5 && (&c - &pcases[0]) < 11);
    }
    g_pattern = 0xA5;

    // Phase 2: an edited file (fewer colours, omitted <Score>, changed colours).
    printf("phase 2: edited ColorValues.xml\n");
    std::string edited = unitXml;
    replaceAll(edited, "<Score>9</Score>", "", 3);   // getNumericValue default path
    replaceAll(edited, "<Red>64</Red>", "<Red>66</Red>", 2);
    replaceAll(edited, "<Red>230</Red><Green>230</Green><Blue>230</Blue><Score>4</Score></Color>", "<Red>231</Red><Green>230</Green><Blue>230</Blue><Score>5</Score></Color>", 4);
    size_t cut = edited.find("<Color>", edited.find("<Mix>"));
    edited.erase(cut, edited.find("</Color>", cut) + 8 - cut); // one Mix colour fewer: later entries shift
    g_xmlPath = work + "\\edited\\ColorValues.xml";
    CreateDirectoryA((work + "\\edited").c_str(), 0);
    writeFile(g_xmlPath, edited);
    compareLoad(A, B, "edited file");
    comparePalettes(A, B, "edited");
    for (size_t i = 0; i < pcases.size(); i += 4)
        compareCase(A, B, pcases[i], false);

    // Phase 3: malformed XML -> negative tinyxml2 error id, palettes untouched.
    printf("phase 3: malformed ColorValues.xml\n");
    const char* bad[] = { "<Colors><InputColors></Colors>", "", "<?xml version=\"1.0\" ?>\n<Colors><!-- unterminated" };
    for (int i = 0; i < 3; ++i)
    {
        g_xmlPath = work + fmt("\\bad%d\\ColorValues.xml", i);
        CreateDirectoryA((work + fmt("\\bad%d", i)).c_str(), 0);
        writeFile(g_xmlPath, bad[i]);
        compareLoad(A, B, fmt("malformed #%d", i).c_str());
        comparePalettes(A, B, "after malformed");
    }

    // Phase 4: back to the unit palette, natural CRT heaps, 30 px margin (as on the unit).
    printf("phase 4: unit ColorValues.xml, natural heaps (allocation hooks removed), 30 px margin\n");
    g_xmlPath = work + "\\unit2\\ColorValues.xml";
    CreateDirectoryA((work + "\\unit2").c_str(), 0);
    writeFile(g_xmlPath, unitXml);
    compareLoad(A, B, "unit file again");
    comparePalettes(A, B, "unit again");
    hooks.disable();
    for (auto& c : naturalCases())
        compareCase(A, B, c, true);

    printf("\n%d comparisons, %d differences\n", g_cases, g_failures);
    return g_failures ? 1 : 0;
}

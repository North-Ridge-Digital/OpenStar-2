// tsiitest.cpp -- behaviour checks that need no TS_II_BUS hardware and no I2JPipeline.
//
// Every mode prints canonical text lines; tests/run_compare.py runs each mode once against the
// original DLLs and once against the rebuilt ones (each run in a fresh process, because the
// libraries keep process-wide state) and diffs the output. Modes that compare internal
// (non-exported) functions of the original libtsii-jr.dll call them at their PDB addresses and
// compare in-process with the reconstructed source compiled into this test.
//
//   tsiitest layout                    struct sizes/offsets of the public headers
//   tsiitest exports  <dll>            VideoTimeCode/PerformanceStats members, ctor/vftable checks
//   tsiitest hdinfo   <libtsii-hd.dll> BoardInfoImpl of the HD backend
//   tsiitest dispatch <dir> <scenario> libtsii.dll platform selection and error paths
//   tsiitest vitc     <libtsii-jr.dll> TwcVitc (original at RVA) vs src/libtsii-jr/twcshm/twcvitc.c
//   tsiitest queue    <libtsii-jr.dll> TwcShmQueue      "                 twcshmipc.c
//   tsiitest rpc      <libtsii-jr.dll> TwcShmRqPool / ActiveRqMgr          twcshmrpc.c

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "tsii.h"
#include "platform.h"
#ifndef TWCVITC_EXPOSE_STATICS
#define TWCVITC_EXPOSE_STATICS
#endif
#include "twcshm/twcvitc.h"
#include "twcshm/twcshmipc.h"
#include "twcshm/twcshmrpc.h"

static HMODULE Load(const char* path)
{
    // Altered search path: the DLL's own folder supplies its imports (msvcr100d.dll for originals).
    HMODULE h = LoadLibraryExA(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (h == NULL)
    {
        printf("FATAL cannot load %s (error %lu)\n", path, GetLastError());
        exit(2);
    }
    return h;
}

static FARPROC Sym(HMODULE h, const char* name)
{
    FARPROC p = GetProcAddress(h, name);
    if (p == NULL)
    {
        printf("FATAL missing export %s\n", name);
        exit(2);
    }
    return p;
}

// Address of a non-exported function of the original image (PDB VA, preferred base 0x10000000).
static void* AtVa(HMODULE h, DWORD va)
{
    return (char*)h + (va - 0x10000000);
}

// thiscall emulated with fastcall: ecx = this, edx unused, stack arguments identical and
// popped by the callee in both conventions.
typedef unsigned int (__fastcall *ThisNoArg)(void* self, void* edx);
typedef void* (__fastcall *ThisOneArg)(void* self, void* edx, const void* a1);
typedef void (__fastcall *ThisTwoArg)(void* self, void* edx, void* a1, void* a2);
typedef void (__cdecl *FromIntFn)(int iv, tsii::VideoTimeCode* vitc);

// ---- layout --------------------------------------------------------------------------------

static int ModeLayout()
{
    printf("sizeof VideoTimeCode %u\n", (unsigned)sizeof(tsii::VideoTimeCode));
    printf("sizeof PerformanceStats %u\n", (unsigned)sizeof(tsii::PerformanceStats));
    printf("PerformanceStats offsets %u %u %u %u %u %u %u\n",
           (unsigned)offsetof(tsii::PerformanceStats, roundTripRenderTime),
           (unsigned)offsetof(tsii::PerformanceStats, timerTickResolution),
           (unsigned)offsetof(tsii::PerformanceStats, renderedFrameCount),
           (unsigned)offsetof(tsii::PerformanceStats, freeFrameCount),
           (unsigned)offsetof(tsii::PerformanceStats, renderTime),
           (unsigned)offsetof(tsii::PerformanceStats, videoTime),
           (unsigned)offsetof(tsii::PerformanceStats, idleTime));
    printf("sizeof Board %u Blender %u Switcher %u OfflineDecoder %u BoardInfo %u FilePlayer %u\n",
           (unsigned)sizeof(tsii::Board), (unsigned)sizeof(tsii::Blender), (unsigned)sizeof(tsii::Switcher),
           (unsigned)sizeof(tsii::OfflineDecoder), (unsigned)sizeof(tsii::BoardInfo), (unsigned)sizeof(tsii::FilePlayer));
    printf("sizeof TwcShmRpcRq %u RqLe %u QueueMcb %u PipeClient %u PipeServer %u Remote %u LocalMutex %u\n",
           (unsigned)sizeof(TwcShmRpcRq), (unsigned)sizeof(TwcShmRpcRqLe_s), (unsigned)sizeof(TwcShmQueueMcb),
           (unsigned)sizeof(TwcShmPipeClient_s), (unsigned)sizeof(TwcShmPipeServer_s),
           (unsigned)sizeof(TwcShmPipeServerRemote_s), (unsigned)sizeof(TwcLocalMutex));
    printf("enum Platform %d %d %d %d\n", tsii::Platform_Unknown, tsii::Platform_NoCard, tsii::Platform_I2HD, tsii::Platform_I2JR);
    return 0;
}

// ---- exports -------------------------------------------------------------------------------

static const char* Classes[] = { "Blender", "Board", "BoardInfo", "FilePlayer", "OfflineDecoder", "Switcher" };

static int ModeExports(const char* dll)
{
    HMODULE h = Load(dll);
    ThisNoArg toInt = (ThisNoArg)Sym(h, "?ToInt@VideoTimeCode@tsii@@QAEIXZ");
    FromIntFn fromInt = (FromIntFn)Sym(h, "?FromInt@VideoTimeCode@tsii@@SAXHPAU12@@Z");
    ThisOneArg vtcAssign = (ThisOneArg)Sym(h, "??4VideoTimeCode@tsii@@QAEAAU01@ABU01@@Z");
    ThisOneArg psAssign = (ThisOneArg)Sym(h, "??4PerformanceStats@tsii@@QAEAAU01@ABU01@@Z");

    // ToInt / FromInt over a pseudo-random sweep plus edge values; fold into a checksum.
    unsigned int sum = 0, x = 12345;
    int bad = 0;
    for (int i = 0; i < 200000; ++i)
    {
        x = x * 1103515245u + 12345u;
        static const int edge[4] = { 0, -1, 0x7FFFFFFF, (int)0x80000000 };
        int iv = (i < 4) ? edge[i] : (int)x;
        tsii::VideoTimeCode v;
        memset(&v, 0xCC, sizeof(v));
        fromInt(iv, &v);
        unsigned int back = toInt(&v, NULL);
        sum = sum * 31 + v.hour * 7 + v.minute * 5 + v.second * 3 + v.frame + back;
        if (back != (unsigned int)iv)
            ++bad;
    }
    tsii::VideoTimeCode s = { 1, 2, 3, 4 };
    printf("ToInt(01:02:03:04) = 0x%08X\n", toInt(&s, NULL));
    printf("FromInt/ToInt sweep checksum %08X roundtrip-failures %d\n", sum, bad);

    tsii::VideoTimeCode a = { 9, 8, 7, 6 }, b = { 0, 0, 0, 0 };
    void* r = vtcAssign(&b, NULL, &a);
    printf("VideoTimeCode::operator= returns-this %d copy %d:%d:%d:%d\n", r == &b, b.hour, b.minute, b.second, b.frame);
    tsii::PerformanceStats pa, pb;
    memset(&pa, 0, sizeof(pa));
    memset(&pb, 0xEE, sizeof(pb));
    pa.roundTripRenderTime = 11; pa.timerTickResolution = 22; pa.renderedFrameCount = 33; pa.freeFrameCount = 44;
    pa.renderTime = a; pa.videoTime = s; pa.idleTime = 55;
    r = psAssign(&pb, NULL, &pa);
    printf("PerformanceStats::operator= returns-this %d equal %d\n", r == &pb, memcmp(&pa, &pb, 10) == 0 && memcmp(&pa.renderTime, &pb.renderTime, 8) == 0 && pa.idleTime == pb.idleTime);

    // Constructors install the exported vftable; copy ctor and operator= keep it; virtual
    // destructors (all but BoardInfo) put it back.
    for (int c = 0; c < 6; ++c)
    {
        char name[128];
        sprintf(name, "??_7%s@tsii@@6B@", Classes[c]);
        void* vft = (void*)Sym(h, name);
        sprintf(name, "??0%s@tsii@@QAE@XZ", Classes[c]);
        ThisNoArg ctor = (ThisNoArg)Sym(h, name);
        sprintf(name, "??0%s@tsii@@QAE@ABV01@@Z", Classes[c]);
        ThisOneArg cctor = (ThisOneArg)Sym(h, name);
        sprintf(name, "??4%s@tsii@@QAEAAV01@ABV01@@Z", Classes[c]);
        ThisOneArg assign = (ThisOneArg)Sym(h, name);
        void* obj1[2] = { (void*)1, (void*)0x5A5A5A5A };
        void* obj2[2] = { (void*)2, (void*)0x5A5A5A5A };
        void* ret1 = (void*)(UINT_PTR)ctor(obj1, NULL);
        void* ret2 = cctor(obj2, NULL, obj1);
        void* obj3[2] = { (void*)3, (void*)0x5A5A5A5A };
        void* ret3 = assign(obj3, NULL, obj1);
        int dtorOk = -1;
        if (c != 2)
        {
            sprintf(name, "??1%s@tsii@@UAE@XZ", Classes[c]);
            ThisNoArg dtor = (ThisNoArg)Sym(h, name);
            void* obj4[2] = { (void*)4, (void*)0x5A5A5A5A };
            dtor(obj4, NULL);
            dtorOk = obj4[0] == vft;
        }
        printf("%-14s ctor:vft=%d ret=%d  cctor:vft=%d ret=%d  op=:keeps=%d ret=%d  dtor:vft=%d  size-untouched=%d\n",
               Classes[c], obj1[0] == vft, ret1 == obj1, obj2[0] == vft, ret2 == obj2, obj3[0] == (void*)3, ret3 == obj3,
               dtorOk, obj1[1] == (void*)0x5A5A5A5A && obj2[1] == (void*)0x5A5A5A5A);
        // Number of vftable slots that point at the same function as slot 1 (_purecall) and
        // whether slot 0 (the deleting destructor) differs from it.
        void** slots = (void**)vft;
        int nslots = (c == 0) ? 15 : (c == 1) ? 18 : (c == 2) ? 5 : (c == 3) ? 2 : (c == 4) ? 3 : 4;
        void* pure = (c == 2) ? slots[0] : slots[1];
        int same = 0;
        for (int i = 0; i < nslots; ++i)
            same += slots[i] == pure;
        printf("%-14s vftable: %d of %d slots are _purecall\n", Classes[c], same, nslots);
    }
    return 0;
}

// ---- hdinfo --------------------------------------------------------------------------------

static int ModeHdInfo(const char* dll)
{
    HMODULE h = Load(dll);
    ThisNoArg ctor = (ThisNoArg)Sym(h, "??0BoardInfoImpl@tsii@@QAE@XZ");
    void* vft = (void*)Sym(h, "??_7BoardInfoImpl@tsii@@6B@");
    void* obj[1] = { 0 };
    ctor(obj, NULL);
    printf("BoardInfoImpl ctor installs exported vftable %d\n", obj[0] == vft);
    tsii::BoardInfo* bi = (tsii::BoardInfo*)obj;
    int w = -1, hgt = -1;
    bi->getFrameDimensions(w, hgt);
    printf("getFrameDimensions %d x %d\n", w, hgt);
    printf("getNumAudioChannels %d isHD %d isSD %d useFilePlayer %d\n",
           bi->getNumAudioChannels(), bi->isHD(), bi->isSD(), bi->useFilePlayer());
    typedef tsii::BoardInfo* (__cdecl *GetBoardInfoFn)();
    GetBoardInfoFn gbi = (GetBoardInfoFn)Sym(h, "GetBoardInfo");
    tsii::BoardInfo* b1 = gbi();
    tsii::BoardInfo* b2 = gbi();
    printf("GetBoardInfo cached %d vft %d\n", b1 == b2, *(void**)b1 == vft);
    typedef void (__cdecl *VoidFn)();
    ((VoidFn)Sym(h, "InitializeLibTsii"))();
    ((VoidFn)Sym(h, "TerminateLibTsii"))();
    printf("Initialize/TerminateLibTsii return\n");
    return 0;
}

// ---- dispatch ------------------------------------------------------------------------------

typedef tsii::Board* (__cdecl *OpenFn)(tsii::Mode);
typedef tsii::BoardInfo* (__cdecl *GetBoardInfoStaticFn)();
typedef void (__cdecl *SetPlatformFn)(const char*);

struct Dispatcher
{
    HMODULE h;
    SetPlatformFn setPlatform;
    OpenFn open, getBlender, getSwitcher, getOfflineDecoder, getFilePlayer;
    GetBoardInfoStaticFn getBoardInfo;
};

static Dispatcher LoadDispatcher(const char* dir)
{
    char path[MAX_PATH];
    Dispatcher d;
    // Backends are found by bare name: put the directory under test first in the search path.
    SetDllDirectoryA(dir);
    sprintf(path, "%s\\libtsii.dll", dir);
    d.h = Load(path);
    d.setPlatform = (SetPlatformFn)Sym(d.h, "?setPlatform@Board@tsii@@SAXPBD@Z");
    d.open = (OpenFn)Sym(d.h, "?open@Board@tsii@@SAPAV12@W4Mode@2@@Z");
    d.getBlender = (OpenFn)Sym(d.h, "?getBlender@Board@tsii@@SAPAVBlender@2@W4Mode@2@@Z");
    d.getSwitcher = (OpenFn)Sym(d.h, "?getSwitcher@Board@tsii@@SAPAVSwitcher@2@W4Mode@2@@Z");
    d.getOfflineDecoder = (OpenFn)Sym(d.h, "?getOfflineDecoder@Board@tsii@@SAPAVOfflineDecoder@2@W4Mode@2@@Z");
    d.getFilePlayer = (OpenFn)Sym(d.h, "?getFilePlayer@Board@tsii@@SAPAVFilePlayer@2@W4Mode@2@@Z");
    d.getBoardInfo = (GetBoardInfoStaticFn)Sym(d.h, "?getBoardInfo@Board@tsii@@SAPAVBoardInfo@2@XZ");
    return d;
}

// Calls a factory and reports NULL / non-NULL / the exception kind and text.
// tsii::Exception is matched by type name, so exceptions thrown by the VC10 originals are
// caught here as well; what() is virtual and runs in the thrower's module.
static void* Try(const char* label, OpenFn fn, tsii::Mode mode)
{
    void* r = NULL;
    try
    {
        r = fn(mode);
        printf("%s -> %s\n", label, r ? "object" : "NULL");
    }
    catch (tsii::Exception& e)
    {
        printf("%s -> throws tsii::Exception (by value) \"%s\"\n", label, e.what());
    }
    catch (tsii::Exception* e)
    {
        printf("%s -> throws tsii::Exception* \"%s\"\n", label, e->what());
    }
    catch (const char* s)
    {
        printf("%s -> throws const char* \"%s\"\n", label, s);
    }
    catch (...)
    {
        printf("%s -> throws (other)\n", label);
    }
    fflush(stdout);
    return r;
}

static GetBoardInfoStaticFn gGetBoardInfo;
static tsii::Board* __cdecl GetBoardInfoAdapter(tsii::Mode) { return (tsii::Board*)gGetBoardInfo(); }

static int ModeDispatch(const char* dir, const char* scenario)
{
    if (strcmp(scenario, "env-nocard") == 0)
        SetEnvironmentVariableA("TSII_PLATFORM", "NOCARD"), _putenv("TSII_PLATFORM=NOCARD");
    else
        SetEnvironmentVariableA("TSII_PLATFORM", NULL), _putenv("TSII_PLATFORM=");

    Dispatcher d = LoadDispatcher(dir);
    gGetBoardInfo = d.getBoardInfo;

    if (strcmp(scenario, "setplatform-nocard") == 0)
        d.setPlatform("nocard");
    else if (strcmp(scenario, "setplatform-bogus-nohd") == 0)
    {
        // Unknown platform: falls back to libtsii-hd.dll then libtsii-jr.dll; the directory
        // under test is replaced by an empty one so neither is found.
        SetDllDirectoryA("C:\\nonexistent-tsii-dir");
        d.setPlatform("BOGUS");
    }
    else if (strcmp(scenario, "setplatform-i2hd") == 0)
        d.setPlatform("I2HD");
    else if (strcmp(scenario, "setplatform-i2xd-nojr") == 0)
    {
        SetDllDirectoryA("C:\\nonexistent-tsii-dir");
        d.setPlatform("i2xd");
    }

    Try("open(Control)", d.open, tsii::Control);
    Try("open(Status) again", d.open, tsii::Status);
    tsii::BoardInfo* bi = (tsii::BoardInfo*)Try("getBoardInfo()", GetBoardInfoAdapter, tsii::Status);
    if (bi != NULL)
    {
        int w = 0, hgt = 0;
        bi->getFrameDimensions(w, hgt);
        printf("  BoardInfo %dx%d ch=%d hd=%d sd=%d fp=%d\n", w, hgt, bi->getNumAudioChannels(), bi->isHD(), bi->isSD(), bi->useFilePlayer());
        printf("  getBoardInfo cached %d\n", Try("getBoardInfo() again", GetBoardInfoAdapter, tsii::Status) == bi);
    }
    Try("getBlender(Control)", d.getBlender, tsii::Control);
    Try("getOfflineDecoder(Control)", d.getOfflineDecoder, tsii::Control);
    Try("getFilePlayer(Control)", d.getFilePlayer, tsii::Control);
    Try("getSwitcher(Control)", d.getSwitcher, tsii::Control);
    return 0;
}

// ---- vitc ----------------------------------------------------------------------------------

typedef unsigned int (__cdecl *U_UI)(unsigned int, int);
typedef unsigned int (__cdecl *U_4U)(unsigned int, unsigned int, unsigned int, unsigned int);
typedef int (__cdecl *I_UU)(unsigned int, unsigned int);

static int ModeVitc(const char* dll)
{
    HMODULE h = Load(dll);
    U_UI o_toStc = (U_UI)AtVa(h, 0x10014EF0);
    U_UI o_noChk = (U_UI)AtVa(h, 0x100150D0);
    U_UI o_next = (U_UI)AtVa(h, 0x100152A0);
    U_UI o_fromStc = (U_UI)AtVa(h, 0x100154A0);
    U_4U o_t2v = (U_4U)AtVa(h, 0x100156A0);
    U_4U o_t2vNc = (U_4U)AtVa(h, 0x10015450);
    I_UU o_diffBlender = (I_UU)AtVa(h, 0x10017510);
    I_UU o_diffBoard = (I_UU)AtVa(h, 0x1001BEC0);

    long n = 0, bad = 0;
    unsigned int sum = 0;
    // Every field combination in and slightly beyond range, both drop and non-drop.
    for (unsigned int hh = 0; hh < 26; ++hh)
        for (unsigned int mm = 0; mm < 62; ++mm)
            for (unsigned int ss = 0; ss < 62; ss += 1)
                for (unsigned int ff = 0; ff < 32; ++ff)
                    for (int drop = 0; drop < 2; ++drop)
                    {
                        unsigned int v = (hh << 24) | (mm << 16) | (ss << 8) | ff;
                        unsigned int a1 = o_toStc(v, drop), b1 = vitcToSerialTc(v, drop);
                        unsigned int a2 = o_noChk(v, drop), b2 = vitcToSerialTcNoChecks(v, drop);
                        unsigned int a3 = o_next(v, drop), b3 = vitcToNextValidSerialTc(v, drop);
                        unsigned int a4 = o_t2v(hh, mm, ss, ff), b4 = timeToVitc(hh, mm, ss, ff);
                        unsigned int a5 = o_t2vNc(hh, mm, ss, ff), b5 = timeTovitc(hh, mm, ss, ff);
                        n += 5;
                        bad += (a1 != b1) + (a2 != b2) + (a3 != b3) + (a4 != b4) + (a5 != b5);
                        sum = sum * 33 + a1 + a2 * 3 + a3 * 5 + a4 * 7;
                    }
    printf("vitc->serial: %ld comparisons, %ld mismatches, checksum %08X\n", n, bad, sum);

    long n2 = 0, bad2 = 0;
    for (unsigned int stc = 0; stc < 2600000; ++stc)
        for (int drop = 0; drop < 2; ++drop)
        {
            n2++;
            unsigned int a = o_fromStc(stc, drop), b = serialTcToVitc(stc, drop);
            if (a != b) ++bad2;
            // round trip on valid values
            if (drop && stc < TWC_VITC_FRAMES_PER_DAY_DF && vitcToSerialTc(b, 1) != stc) ++bad2;
        }
    // Out-of-range serial codes near the top of the 32-bit range.
    for (unsigned long long big = 0xFFFF0000ull; big <= 0xFFFFFFFFull; big += 977)
        for (int drop = 0; drop < 2; ++drop, ++n2)
            bad2 += o_fromStc((unsigned int)big, drop) != serialTcToVitc((unsigned int)big, drop);
    printf("serial->vitc: %ld comparisons, %ld mismatches (incl. drop-frame round trip)\n", n2, bad2);

    long n3 = 0, bad3 = 0;
    unsigned int x = 1;
    for (int i = 0; i < 2000000; ++i)
    {
        x = x * 1664525u + 1013904223u;
        unsigned int l = (i & 1) ? x % 2589408 : x, r = (x >> 7) % 2589408;
        int b = vitcSnDiff(l, r);
        bad3 += (o_diffBlender(l, r) != b) + (o_diffBoard(l, r) != b);
        n3 += 2;
    }
    printf("vitcSnDiff: %ld comparisons, %ld mismatches\n", n3, bad3);
    printf("examples: vitcToSerialTc(01:00:00;00,df)=%u serialTcToVitc(17982,df)=%08X serialTcToVitc(1800,df)=%08X vitcSnDiff(5,2589400)=%d\n",
           vitcToSerialTc(0x01000000, 1), serialTcToVitc(17982, 1), serialTcToVitc(1800, 1), vitcSnDiff(5, 2589400));
    return 0;
}

// ---- queue ---------------------------------------------------------------------------------

typedef void (__cdecl *QSys)(TwcShmQueueMcb*, int, int);
typedef void (__cdecl *QCli)(TwcShmQueueCcb*, TwcShmQueueMcb*, unsigned char*);
typedef void (__cdecl *QVoid)(TwcShmQueueCcb*);
typedef unsigned char* (__cdecl *QPtr)(TwcShmQueueCcb*);

static int ModeQueue(const char* dll)
{
    HMODULE h = Load(dll);
    QSys o_sys = (QSys)AtVa(h, 0x10011F50);
    QCli o_cli = (QCli)AtVa(h, 0x10011FE0);
    QVoid o_prst = (QVoid)AtVa(h, 0x10012030);
    QVoid o_crst = (QVoid)AtVa(h, 0x100120E0);
    QPtr o_alloc = (QPtr)AtVa(h, 0x10012190);
    QVoid o_put = (QVoid)AtVa(h, 0x10012260);
    QPtr o_get = (QPtr)AtVa(h, 0x10012320);
    QVoid o_free = (QVoid)AtVa(h, 0x100123F0);

    static unsigned char slots[8 * 64];
    TwcShmQueueMcb ma, mb;
    TwcShmQueueCcb pa, ca, pb, cb;
    memset(&ma, 0x77, sizeof(ma));
    memset(&mb, 0x77, sizeof(mb));
    o_sys(&ma, 7, 64);
    TwcShmQueue_SysInit(&mb, 7, 64);
    o_sys(&ma, 3, 3);                       // second SysInit must not reformat
    TwcShmQueue_SysInit(&mb, 3, 3);
    o_cli(&pa, &ma, slots); o_cli(&ca, &ma, slots);
    TwcShmQueue_ClientInit(&pb, &mb, slots); TwcShmQueue_ClientInit(&cb, &mb, slots);
    long ops = 0, bad = 0;
    unsigned int x = 7;
    for (int i = 0; i < 500000; ++i)
    {
        x = x * 1103515245u + 12345u;
        int op = (x >> 16) % 8;
        unsigned char *ra = NULL, *rb = NULL;
        switch (op)
        {
        case 0: case 1: ra = o_alloc(&pa); rb = TwcShmQueue_Alloc(&pb); break;
        case 2: case 3: o_put(&pa); TwcShmQueue_Put(&pb); break;
        case 4: ra = o_get(&ca); rb = TwcShmQueue_Get(&cb); break;
        case 5: o_free(&ca); TwcShmQueue_Free(&cb); break;
        case 6: if ((x & 0xFF) == 0) { o_prst(&pa); TwcShmQueue_ProducerRestart(&pb); } break;
        case 7: if ((x & 0xFF) == 1) { o_crst(&ca); TwcShmQueue_ConsumerRestart(&cb); } break;
        }
        ++ops;
        if (ra != rb || memcmp(&ma, &mb, sizeof(ma)) != 0 || pa.curSlot != pb.curSlot || ca.curSlot != cb.curSlot)
            ++bad;
    }
    printf("TwcShmQueue: %ld random operations, %ld state mismatches, final busy=%d ready=%d\n",
           ops, bad, mb.numBusy, mb.numReady);
    return 0;
}

// ---- rpc -----------------------------------------------------------------------------------

typedef void (__cdecl *PInit)(TwcShmRqPool*);
typedef TwcShmRpcRqLe_s* (__cdecl *PAlloc)(TwcShmRqPool*);
typedef void (__cdecl *PFree)(TwcShmRqPool*, TwcShmRpcRqLe_s*);
typedef int (__cdecl *PSize)(TwcShmRqPool*);
typedef void (__cdecl *AInit)(TwcShmRpcActiveRqMgr*);
typedef void (__cdecl *AAct)(TwcShmRpcActiveRqMgr*, TwcShmRpcRqLe_s*);
typedef TwcShmRpcRqLe_s* (__cdecl *AFind)(TwcShmRpcActiveRqMgr*, int, unsigned char*, int);
typedef TwcShmRpcRqLe_s* (__cdecl *AMatch)(TwcShmRpcActiveRqMgr*, unsigned char*, int (__cdecl*)(unsigned char*, TwcShmRpcRqLe_s*));
typedef int (__cdecl *ASize)(TwcShmRpcActiveRqMgr*);

static int __cdecl OddMatch(unsigned char* ud, TwcShmRpcRqLe_s* rq)
{
    return (rq->rq.base.rqId % (int)(INT_PTR)ud) == 1;
}

// Runs the same scripted sequence on one implementation and appends the observations to out.
static void RpcScript(char* out, PInit pinit, PAlloc palloc, PFree pfree, PFree pfreeS, PSize pfreeSize,
                      AInit ainit, AAct aact, AFind afind, AMatch amatch, ASize asize)
{
    TwcShmRqPool pool;
    TwcShmRpcActiveRqMgr act;
    TwcShmRpcRqLe_s* held[64];
    int nheld = 0;
    memset(&pool, 0x55, sizeof(pool));
    pinit(&pool);
    ainit(&act);
    unsigned int x = 99;
    for (int i = 0; i < 4000; ++i)
    {
        x = x * 1103515245u + 12345u;
        int op = (x >> 16) % 6;
        char line[96] = "";
        if (op <= 1 && nheld < 64)
        {
            TwcShmRpcRqLe_s* rq = palloc(&pool);
            rq->rq.base.clientId = (unsigned char*)(INT_PTR)((x >> 8) & 3);
            aact(&act, rq);
            held[nheld++] = rq;
            sprintf(line, "A%d ", rq->rq.base.rqId);
        }
        else if (op == 2 && nheld > 0)
        {
            int k = (x >> 4) % nheld;
            int id = held[k]->rq.base.rqId;
            TwcShmRpcRqLe_s* f = afind(&act, id, (x & 1) ? NULL : (unsigned char*)(INT_PTR)((x >> 8) & 3), 1);
            if (f != NULL)
            {
                for (int j = 0; j < nheld; ++j) if (held[j] == f) { held[j] = held[--nheld]; break; }
                pfree(&pool, f);
            }
            sprintf(line, "F%d:%d ", id, f != NULL);
        }
        else if (op == 3)
        {
            TwcShmRpcRqLe_s* chain = amatch(&act, (unsigned char*)(INT_PTR)(2 + (x >> 3) % 3), OddMatch);
            int cnt = 0;
            for (TwcShmRpcRqLe_s* p = chain; p; p = (TwcShmRpcRqLe_s*)p->links.next)
            {
                ++cnt;
                for (int j = 0; j < nheld; ++j) if (held[j] == p) { held[j] = held[--nheld]; break; }
            }
            pfreeS(&pool, chain);
            sprintf(line, "M%d ", cnt);
        }
        else
        {
            sprintf(line, "S%d/%d ", asize(&act), pfreeSize(&pool));
        }
        strcat(out, line);
    }
    sprintf(out + strlen(out), "END rqId=%d", pool.rqId);
}

static int ModeRpc(const char* dll)
{
    HMODULE h = Load(dll);
    static char a[200000], b[200000];
    RpcScript(a, (PInit)AtVa(h, 0x10014920), (PAlloc)AtVa(h, 0x10014A10), (PFree)AtVa(h, 0x10014AE0),
                     (PFree)AtVa(h, 0x10014B30), (PSize)AtVa(h, 0x10014BA0), (AInit)AtVa(h, 0x10014C10),
                     (AAct)AtVa(h, 0x10014C60), (AFind)AtVa(h, 0x10014CD0), (AMatch)AtVa(h, 0x10014D90),
                     (ASize)AtVa(h, 0x10014E80));
    RpcScript(b, TwcShmRqPool_Init, TwcShmRqPool_Alloc, TwcShmRqPool_Free, TwcShmRqPool_FreeSList,
                     TwcShmRqPool_GetFreeSize, TwcShmRpcActiveRqMgr_Init, TwcShmRpcActiveRqMgr_ActivateRq,
                     TwcShmRpcActiveRqMgr_FindRq, TwcShmRpcActiveRqMgr_FindMatchingRqs, TwcShmRpcActiveRqMgr_GetSize);
    printf("TwcShmRqPool/ActiveRqMgr: 4000-step script, transcripts %s (%u chars), tail: %s\n",
           strcmp(a, b) == 0 ? "identical" : "DIFFER", (unsigned)strlen(a), a + strlen(a) - 40);
    return 0;
}

int main(int argc, char** argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc >= 2 && strcmp(argv[1], "layout") == 0) return ModeLayout();
    if (argc >= 3 && strcmp(argv[1], "exports") == 0) return ModeExports(argv[2]);
    if (argc >= 3 && strcmp(argv[1], "hdinfo") == 0) return ModeHdInfo(argv[2]);
    if (argc >= 4 && strcmp(argv[1], "dispatch") == 0) return ModeDispatch(argv[2], argv[3]);
    if (argc >= 3 && strcmp(argv[1], "vitc") == 0) return ModeVitc(argv[2]);
    if (argc >= 3 && strcmp(argv[1], "queue") == 0) return ModeQueue(argv[2]);
    if (argc >= 3 && strcmp(argv[1], "rpc") == 0) return ModeRpc(argv[2]);
    fprintf(stderr, "usage: see header of tsiitest.cpp\n");
    return 2;
}

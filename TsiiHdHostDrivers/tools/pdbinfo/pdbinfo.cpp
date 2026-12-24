// pdbinfo: dump what a classic MSVC PDB knows about a native image, through the DIA SDK
// (msdia140.dll from the VS Build Tools, loaded without registration).
//
//   pdbinfo <file.pdb> funcs     RVA, length, decorated name, source file, first/last line per function
//   pdbinfo <file.pdb> publics   RVA and decorated name of every public symbol (incl. __imp_ thunks)
//   pdbinfo <file.pdb> data      RVA, size, name, type of every global/static data symbol
//   pdbinfo <file.pdb> types     every struct/class/union (size, then +offset name size type per
//                                data member, bitfields as +offset:bit.len) and enum (name = value)
//
// Output is tab separated, one symbol per line, sorted by RVA.
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <algorithm>
#include "dia2.h"

// diaguids.lib is not part of the Build Tools' DIA SDK: create the object straight from the DLL.
static HRESULT CreateDia(IDiaDataSource** out)
{
    HMODULE m = LoadLibraryW(L"msdia140.dll");
    if (!m) return HRESULT_FROM_WIN32(GetLastError());
    typedef HRESULT (__stdcall *GetCO)(REFCLSID, REFIID, void**);
    GetCO get = (GetCO)GetProcAddress(m, "DllGetClassObject");
    IClassFactory* cf = nullptr;
    HRESULT hr = get(__uuidof(DiaSource), IID_IClassFactory, (void**)&cf);
    if (FAILED(hr)) return hr;
    hr = cf->CreateInstance(nullptr, __uuidof(IDiaDataSource), (void**)out);
    cf->Release();
    return hr;
}

static std::wstring S(BSTR b) { std::wstring s = b ? b : L""; if (b) SysFreeString(b); return s; }

struct Row { DWORD rva; std::wstring text; };

static std::wstring TypeName(IDiaSymbol* t)
{
    if (!t) return L"?";
    BSTR n = nullptr; DWORD tag = 0; t->get_symTag(&tag);
    if (t->get_name(&n) == S_OK && n) return S(n);
    IDiaSymbol* inner = nullptr;
    if ((tag == SymTagPointerType || tag == SymTagArrayType) && t->get_type(&inner) == S_OK) {
        std::wstring r = TypeName(inner); inner->Release();
        if (tag == SymTagPointerType) return r + L"*";
        ULONGLONG len = 0; t->get_length(&len); return r + L"[" + std::to_wstring(len) + L"B]";
    }
    if (tag == SymTagBaseType) { DWORD bt = 0; ULONGLONG len = 0; t->get_baseType(&bt); t->get_length(&len);
        return L"base" + std::to_wstring(bt) + L"_" + std::to_wstring(len); }
    return L"tag" + std::to_wstring(tag);
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 3) { fwprintf(stderr, L"usage: pdbinfo <pdb> funcs|publics|data\n"); return 2; }
    CoInitialize(nullptr);
    IDiaDataSource* src = nullptr;
    HRESULT hr = CreateDia(&src);
    if (FAILED(hr)) { fwprintf(stderr, L"NoRegCoCreate msdia140.dll failed %08x\n", hr); return 1; }
    if (FAILED(hr = src->loadDataFromPdb(argv[1]))) { fwprintf(stderr, L"loadDataFromPdb %08x\n", hr); return 1; }
    IDiaSession* ses = nullptr; src->openSession(&ses);
    IDiaSymbol* global = nullptr; ses->get_globalScope(&global);
    std::wstring mode = argv[2];
    if (mode == L"types") {
        std::vector<std::pair<std::wstring, std::wstring>> out;
        for (int pass = 0; pass < 2; pass++) {
            IDiaEnumSymbols* en = nullptr;
            global->findChildren(pass == 0 ? SymTagUDT : SymTagEnum, nullptr, nsNone, &en);
            IDiaSymbol* u = nullptr; ULONG got = 0;
            while (en && en->Next(1, &u, &got) == S_OK && got == 1) {
                BSTR bn = nullptr; u->get_name(&bn); std::wstring name = S(bn);
                ULONGLONG len = 0; u->get_length(&len);
                std::wstring body = (pass == 0 ? L"struct " : L"enum ") + name + L" " + std::to_wstring(len) + L"\n";
                IDiaEnumSymbols* fe = nullptr;
                u->findChildren(SymTagData, nullptr, nsNone, &fe);
                IDiaSymbol* f = nullptr; ULONG g = 0;
                while (fe && fe->Next(1, &f, &g) == S_OK && g == 1) {
                    BSTR fn = nullptr; f->get_name(&fn); std::wstring fname = S(fn);
                    DWORD loc = 0; f->get_locationType(&loc);
                    if (pass == 1) {
                        VARIANT v; VariantInit(&v); f->get_value(&v); VariantChangeType(&v, &v, 0, VT_I8);
                        body += L"  " + fname + L" = " + std::to_wstring(v.llVal) + L"\n";
                    } else if (loc == LocIsThisRel || loc == LocIsBitField) {
                        LONG off = 0; f->get_offset(&off);
                        IDiaSymbol* t = nullptr; ULONGLONG tl = 0; std::wstring tn = L"?";
                        if (f->get_type(&t) == S_OK) { t->get_length(&tl); tn = TypeName(t); t->Release(); }
                        std::wstring pos = L"+" + std::to_wstring(off);
                        if (loc == LocIsBitField) { DWORD bp = 0; ULONGLONG bl = 0; f->get_bitPosition(&bp); f->get_length(&bl);
                            pos += L":" + std::to_wstring(bp) + L"." + std::to_wstring(bl); }
                        body += L"  " + pos + L" " + fname + L" " + std::to_wstring(tl) + L" " + tn + L"\n";
                    }
                    f->Release();
                }
                if (fe) fe->Release();
                out.push_back({name, body});
                u->Release();
            }
            if (en) en->Release();
        }
        std::stable_sort(out.begin(), out.end());
        std::wstring last;
        for (auto& o : out) { if (o.second == last) continue; last = o.second; wprintf(L"%ls", o.second.c_str()); }
        return 0;
    }
    std::vector<Row> rows;
    enum SymTagEnum tag = mode == L"funcs" ? SymTagFunction : mode == L"publics" ? SymTagPublicSymbol : SymTagData;
    IDiaEnumSymbols* en = nullptr;
    global->findChildren(tag, nullptr, nsNone, &en);
    IDiaSymbol* s = nullptr; ULONG got = 0;
    while (en && en->Next(1, &s, &got) == S_OK && got == 1) {
        DWORD rva = 0; s->get_relativeVirtualAddress(&rva);
        BSTR bn = nullptr; s->get_name(&bn); std::wstring name = S(bn);
        ULONGLONG len = 0; s->get_length(&len);
        wchar_t buf[64];
        std::wstring line;
        swprintf(buf, 64, L"%08X\t%llu\t", rva, len); line = buf; line += name;
        if (tag == SymTagFunction) {
            IDiaEnumLineNumbers* ln = nullptr;
            std::wstring file; DWORD lo = 0, hi = 0;
            if (len && ses->findLinesByRVA(rva, (DWORD)len, &ln) == S_OK) {
                IDiaLineNumber* l = nullptr; ULONG g = 0;
                while (ln->Next(1, &l, &g) == S_OK && g == 1) {
                    DWORD n = 0; l->get_lineNumber(&n);
                    if (n && n < 0xF00000) { if (!lo || n < lo) lo = n; if (n > hi) hi = n; }
                    if (file.empty()) { IDiaSourceFile* f = nullptr; if (l->get_sourceFile(&f) == S_OK) { BSTR fn; f->get_fileName(&fn); file = S(fn); f->Release(); } }
                    l->Release();
                }
                ln->Release();
            }
            swprintf(buf, 64, L"\t%u\t%u\t", lo, hi);
            line += buf; line += file;
        } else if (tag == SymTagData) {
            IDiaSymbol* t = nullptr; DWORD loc = 0; s->get_locationType(&loc);
            if (loc != LocIsStatic) { s->Release(); continue; }
            if (s->get_type(&t) == S_OK) { ULONGLONG tl = 0; t->get_length(&tl); line = buf; swprintf(buf, 64, L"%08X\t%llu\t", rva, tl); line = buf; line += name; line += L"\t" + TypeName(t); t->Release(); }
        }
        rows.push_back({rva, line});
        s->Release();
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.rva < b.rva; });
    for (auto& r : rows) wprintf(L"%ls\n", r.text.c_str());
    return 0;
}

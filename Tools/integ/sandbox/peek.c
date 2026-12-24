/* os2integ_peek.exe -- what is on the invisible desktop of a run.
 *   os2integ_peek [desktop name (default os2integ)] [png dir]
 * Lists every top-level window (pid, class, title, visible, rect) and the text of its child
 * controls; with a directory, saves each visible window as <dir>\<hwnd>.bmp (PrintWindow).
 * Read-only: sends WM_GETTEXT only. */
#include <windows.h>
#include <stdio.h>

static const wchar_t *g_dir;

static BOOL CALLBACK child(HWND h, LPARAM depth)
{
    wchar_t cls[128], txt[512];
    RECT r;
    GetClassNameW(h, cls, 128);
    txt[0] = 0;
    SendMessageTimeoutW(h, WM_GETTEXT, 512, (LPARAM)txt, SMTO_ABORTIFHUNG, 500, NULL);
    GetWindowRect(h, &r);
    wprintf(L"      child %p %-24s vis=%d id=%d \"%s\"\n", h, cls, IsWindowVisible(h), GetDlgCtrlID(h), txt);
    (void)depth;
    return TRUE;
}

static void save_bmp(HWND h, const RECT *r)
{
    int w = r->right - r->left, ht = r->bottom - r->top;
    HDC sdc, mdc;
    HBITMAP bm;
    BITMAPINFOHEADER bi;
    BITMAPFILEHEADER bf;
    BYTE *bits;
    wchar_t path[MAX_PATH];
    FILE *f;
    if (w <= 0 || ht <= 0 || w > 8192 || ht > 8192) return;
    sdc = GetDC(NULL);
    mdc = CreateCompatibleDC(sdc);
    ZeroMemory(&bi, sizeof bi);
    bi.biSize = sizeof bi;
    bi.biWidth = w;
    bi.biHeight = ht;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    bm = CreateDIBSection(sdc, (BITMAPINFO *)&bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    SelectObject(mdc, bm);
    PrintWindow(h, mdc, 2 /* PW_RENDERFULLCONTENT */);
    GdiFlush();
    swprintf(path, MAX_PATH, L"%s\\%p.bmp", g_dir, h);
    if (!_wfopen_s(&f, path, L"wb")) {
        int stride = ((w * 3 + 3) & ~3);
        bf.bfType = 0x4d42;
        bf.bfOffBits = sizeof bf + sizeof bi;
        bf.bfSize = bf.bfOffBits + stride * ht;
        bf.bfReserved1 = bf.bfReserved2 = 0;
        bi.biSizeImage = stride * ht;
        fwrite(&bf, sizeof bf, 1, f);
        fwrite(&bi, sizeof bi, 1, f);
        fwrite(bits, stride, ht, f);
        fclose(f);
        wprintf(L"      saved %s\n", path);
    }
    DeleteDC(mdc);
    DeleteObject(bm);
    ReleaseDC(NULL, sdc);
}

static BOOL CALLBACK top(HWND h, LPARAM l)
{
    wchar_t cls[128], txt[512];
    DWORD pid = 0;
    RECT r;
    (void)l;
    GetWindowThreadProcessId(h, &pid);
    GetClassNameW(h, cls, 128);
    txt[0] = 0;
    SendMessageTimeoutW(h, WM_GETTEXT, 512, (LPARAM)txt, SMTO_ABORTIFHUNG, 500, NULL);
    GetWindowRect(h, &r);
    if (!IsWindowVisible(h) && !txt[0]) return TRUE;
    wprintf(L"%p pid=%lu %-28s vis=%d [%ld,%ld %ldx%ld] \"%s\"\n", h, pid, cls, IsWindowVisible(h), r.left, r.top,
            r.right - r.left, r.bottom - r.top, txt);
    if (IsWindowVisible(h)) {
        EnumChildWindows(h, child, 1);
        if (g_dir) save_bmp(h, &r);
    }
    return TRUE;
}

int wmain(int argc, wchar_t **argv)
{
    const wchar_t *name = argc > 1 ? argv[1] : L"os2integ";
    HDESK d = OpenDesktopW(name, 0, FALSE, DESKTOP_READOBJECTS | DESKTOP_ENUMERATE);
    g_dir = argc > 2 ? argv[2] : NULL;
    if (!d) { wprintf(L"OpenDesktop %s failed %lu\n", name, GetLastError()); return 1; }
    if (!SetThreadDesktop(d)) { wprintf(L"SetThreadDesktop failed %lu\n", GetLastError()); }
    EnumDesktopWindows(d, top, 0);
    CloseDesktop(d);
    return 0;
}

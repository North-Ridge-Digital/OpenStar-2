// videlicet-artist: a Tcl/Tk host process that runs the ORIGINAL Viz Artist UI scripts (<VIZ_PATH>\main\*.itk, library\everest) with the in-process
// engine behind the `everest` command. Optional target (VIDELICET_ARTIST_HOST, off by default); needs Tcl/Tk 8.6, [incr Tcl]/[incr Tk] 3.4 and Tix 8.4.3
// (tools/artist-tcl builds them). Nothing of Vizrt's is embedded: the scripts are read at run time from --viz-path.
// docs/ARTIST_TCL_HOST.md has the evidence and the status.
#include "color_selector.hpp"
#include "engine_backend.hpp"
#include "theme_remap.hpp"
#include "videlicet/artist_gl.hpp"
#include "videlicet/artist_link.hpp"
#include "videlicet/viz_engine.hpp"
#include "videlicet/viewport.hpp"
#include "videlicet/window_clamp.hpp"

#include <tcl.h>
#include <tk.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <timeapi.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstring>
#include <map>
#include <memory>
#include <atomic>
#include <thread>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {

struct HostState {
    artist::Everest* everest = nullptr;
    artist::EngineBackend* backend = nullptr;
    Tcl_Interp* interp = nullptr;
    bool exit_logged = false;
};
HostState host;

std::vector<std::string> to_vector(int argc, const char* argv[]) { return std::vector<std::string>(argv, argv + argc); }

int tcl_result(Tcl_Interp* interp, const artist::TclResult& r) {
    Tcl_SetResult(interp, const_cast<char*>(r.text.c_str()), TCL_VOLATILE);
    return r.code;
}

int EverestCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) { return tcl_result(interp, host.everest->everest(to_vector(argc, argv))); }
int SendIconCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) { return tcl_result(interp, host.everest->send_icon_request(to_vector(argc, argv))); }

// check_everest_icon_queue (tix4180.dll sub_1002CB60): creates or resizes the photo `name` and fills it with the RGB block.
int CheckIconCmd(ClientData, Tcl_Interp* interp, int, const char*[]) {
    const auto icon = host.everest->check_icon_queue();
    using Kind = artist::IconResult::Kind;
    if (icon.kind == Kind::none) {
        Tcl_ResetResult(interp);
        return TCL_OK;
    }
    if (icon.kind == Kind::error) {
        Tcl_ResetResult(interp);
        Tcl_AppendResult(interp, "ERROR ", icon.name.c_str(), nullptr);
        return TCL_OK;
    }
    Tk_PhotoHandle photo = Tk_FindPhoto(interp, icon.name.c_str());
    if (photo) {
        int w = 0, h = 0;
        Tk_PhotoGetSize(photo, &w, &h);
        if (w != icon.image.width || h != icon.image.height) Tk_PhotoSetSize(interp, photo, icon.image.width, icon.image.height);
    } else {
        const std::string create = "image create photo " + icon.name + " -width " + std::to_string(icon.image.width) + " -height " + std::to_string(icon.image.height);
        if (Tcl_Eval(interp, create.c_str()) == TCL_ERROR) return TCL_OK;
        photo = Tk_FindPhoto(interp, icon.name.c_str());
        if (!photo) return TCL_OK;
    }
    Tk_PhotoImageBlock block{};
    block.pixelPtr = const_cast<unsigned char*>(icon.image.rgb.data());
    block.width = icon.image.width;
    block.height = icon.image.height;
    block.pitch = 3 * icon.image.width;
    block.pixelSize = 3;
    block.offset[0] = 0;
    block.offset[1] = 1;
    block.offset[2] = 2;
    block.offset[3] = 0;
    Tk_PhotoPutBlock(interp, photo, &block, 0, 0, icon.image.width, icon.image.height, TK_PHOTO_COMPOSITE_SET);
    Tcl_ResetResult(interp);
    Tcl_AppendResult(interp, icon.name.c_str(), nullptr);
    return TCL_OK;
}

// find_photo (sub_1002B6D0): "1" if the image exists, else "0".
int FindPhotoCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    if (argc != 2) {
        Tcl_SetResult(interp, const_cast<char*>("Usage: find_photo [name]"), TCL_STATIC);
        return TCL_ERROR;
    }
    Tcl_SetResult(interp, const_cast<char*>(Tk_FindPhoto(interp, argv[1]) ? "1" : "0"), TCL_STATIC);
    return TCL_OK;
}

// Commands of tix4180.dll the host does not provide yet: an explicit error instead of "invalid command name".
int NotImplementedCmd(ClientData data, Tcl_Interp* interp, int, const char*[]) {
    Tcl_AppendResult(interp, static_cast<const char*>(data), " is not implemented in videlicet-artist", nullptr);
    return TCL_ERROR;
}

// update_color_selector (sub_1002B720): the colour editors' bars, hue bar and colour circle (Material, Light, colour band editors) and the screen colour picker, drawn into
// a photo image. The pixels come from src/artist/color_selector.cpp; this puts them with Tk_PhotoPutBlock as the dll does (docs/ARTIST_TCL_HOST.md section 4).
int UpdateColorSelectorCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    namespace cs = artist::color_selector;
    std::vector<std::string> words(argv + 1, argv + argc);
    std::string error;
    if (argc < 3) {Tcl_SetResult(interp, const_cast<char*>(cs::usage_text), TCL_STATIC);return TCL_ERROR;}
    Tk_PhotoHandle photo = Tk_FindPhoto(interp, argv[1]);  // the dll looks the image up before it checks the type's argument count
    if (!photo) {Tcl_SetResult(interp, const_cast<char*>(cs::image_not_found), TCL_STATIC);return TCL_ERROR;}
    const auto request = cs::parse(words, error);
    if (!request) {Tcl_SetResult(interp, const_cast<char*>(error.c_str()), TCL_VOLATILE);return TCL_ERROR;}
    int width = 0, height = 0;
    Tk_PhotoGetSize(photo, &width, &height);
    cs::Picture picture;
    std::string answer;
    switch (request->kind) {
    case cs::Request::Kind::colorbar: picture = cs::colorbar(width, height, request->a, request->b, request->current); break;
    case cs::Request::Kind::hsvbar: picture = cs::hsvbar(width, height, request->a, request->current); break;
    case cs::Request::Kind::colorcircle: picture = cs::colorcircle(width, height, request->a, request->b); break;
    case cs::Request::Kind::colorpicker: {
        if (request->scale <= 0) {  // INFERRED: the dll divides by the scale (a crash for 0); refused here instead
            Tcl_SetResult(interp, const_cast<char*>(cs::usage_colorpicker), TCL_STATIC);
            return TCL_ERROR;
        }
        // the desktop around (x, y): (width / scale + 1) x (height / scale + 1) pixels, centred (GetDC(GetDesktopWindow()) + BitBlt SRCCOPY, then GetPixel)
        const int cw = width / request->scale + 1, ch = height / request->scale + 1;
        HWND desktop = GetDesktopWindow();
        HDC screen = GetDC(desktop);
        HDC memory = CreateCompatibleDC(screen);
        HBITMAP bitmap = CreateCompatibleBitmap(screen, cw, ch);
        HGDIOBJ old = SelectObject(memory, bitmap);
        BitBlt(memory, 0, 0, cw, ch, screen, request->x - cw / 2, request->y - ch / 2, SRCCOPY);
        picture = cs::colorpicker(width, height, request->scale, [&](int x, int y) {return std::uint32_t(GetPixel(memory, x, y));}, answer);
        SelectObject(memory, old);
        ReleaseDC(desktop, screen);
        DeleteDC(memory);
        DeleteObject(bitmap);
        break;
    }
    case cs::Request::Kind::other: Tcl_ResetResult(interp); return TCL_OK;  // an unknown type: accepted, nothing drawn
    }
    if (picture.width > 0 && picture.height > 0) {
        Tk_PhotoImageBlock block{};
        block.pixelPtr = picture.rgb.data();
        block.width = picture.width;
        block.height = picture.height;
        block.pitch = picture.width * 3;
        block.pixelSize = 3;
        block.offset[0] = 0;
        block.offset[1] = 1;
        block.offset[2] = 2;
        block.offset[3] = 3;  // >= pixelSize: no alpha channel (the dll, built for the Tk 8.0 block, has no alpha offset)
        Tk_PhotoPutBlock(interp, photo, &block, 0, 0, picture.width, picture.height, TK_PHOTO_COMPOSITE_SET);
    }
    Tcl_ResetResult(interp);
    if (!answer.empty()) Tcl_AppendResult(interp, answer.c_str(), nullptr);
    return TCL_OK;
}

// The test driver sends REAL input (SendInput), which goes to whatever window is under the pointer or has the focus. It must never land in another program (a user may be working
// on the same machine): a button or key press is refused unless the window under the pointer (button) or the foreground window (key) belongs to this process. Releases are always sent
// so that nothing stays pressed.
bool OwnProcessWindow(HWND window) {
    if (!window) return false;
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    return process == GetCurrentProcessId();
}

// Seconds since the last keyboard or mouse input of any program (the test sessions only take the focus of a machine nobody is using).
double InputIdleSeconds() {
    LASTINPUTINFO info{};
    info.cbSize = sizeof info;
    if (!GetLastInputInfo(&info)) return 0.0;
    return static_cast<double>(GetTickCount() - info.dwTime) / 1000.0;
}
BOOL CALLBACK FindOwnTopLevel(HWND window, LPARAM result) {
    DWORD process = 0;
    GetWindowThreadProcessId(window, &process);
    if (process == GetCurrentProcessId() && IsWindowVisible(window) && GetWindow(window, GW_OWNER) == nullptr) {
        *reinterpret_cast<HWND*>(result) = window;
        return FALSE;
    }
    return TRUE;
}
// Real button and key presses that reach the UI thread (Win32 messages: a user's input or SendInput; `event generate` of the driver makes none). Thread-local hooks
// installed at startup; `artist_input presses` answers "<count> <milliseconds since the last one>" so that the driver can tell a press into its windows that it did not send.
unsigned long g_presses = 0;
DWORD g_last_press = 0;
LRESULT CALLBACK CountMousePress(int code, WPARAM message, LPARAM data) {
    if (code == HC_ACTION && (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN || message == WM_MBUTTONDOWN || message == WM_NCLBUTTONDOWN ||
                              message == WM_NCRBUTTONDOWN || message == WM_MOUSEWHEEL)) {
        ++g_presses;
        g_last_press = GetTickCount();
    }
    return CallNextHookEx(nullptr, code, message, data);
}
LRESULT CALLBACK CountKeyPress(int code, WPARAM key, LPARAM flags) {
    if (code == HC_ACTION && (flags & 0x80000000) == 0) {  // bit 31 clear: a press
        ++g_presses;
        g_last_press = GetTickCount();
    }
    return CallNextHookEx(nullptr, code, key, flags);
}
void InstallPressCounters() {
    SetWindowsHookExW(WH_MOUSE, CountMousePress, nullptr, GetCurrentThreadId());
    SetWindowsHookExW(WH_KEYBOARD, CountKeyPress, nullptr, GetCurrentThreadId());
}

// The window of this program takes the foreground (AttachThreadInput to the current foreground thread, no synthetic keys), but only on an idle machine.
bool TakeForegroundIfIdle() {
    if (InputIdleSeconds() < 60.0) return false;
    HWND own = nullptr;
    EnumWindows(FindOwnTopLevel, reinterpret_cast<LPARAM>(&own));
    if (!own) return false;
    const HWND front = GetForegroundWindow();
    const DWORD front_thread = front ? GetWindowThreadProcessId(front, nullptr) : 0, own_thread = GetCurrentThreadId();
    const bool attach = front_thread && front_thread != own_thread && AttachThreadInput(own_thread, front_thread, TRUE);
    ShowWindow(own, SW_SHOW);
    SetForegroundWindow(own);
    if (attach) AttachThreadInput(own_thread, front_thread, FALSE);
    return OwnProcessWindow(GetForegroundWindow());
}

// artist_input (test driver aid of this host, not a command of tix4180.dll): real mouse and key events through SendInput, so that the editors' native render windows get the
// same Win32 messages a user's mouse and keyboard produce. `artist_input move X Y` (screen pixels), `button left|middle|right down|up`, `key <virtual key> down|up`,
// `focus <decimal hwnd>`, `screen` (answers "<width> <height>"), `idle` (milliseconds since the desktop's last input, GetLastInputInfo), `presses` (real button / key presses that reached this thread).
int ArtistInputCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    const std::string what = argc > 1 ? argv[1] : "";
    INPUT input{};
    if (what == "screen" && argc == 2) {
        const std::string text = std::to_string(GetSystemMetrics(SM_CXSCREEN)) + " " + std::to_string(GetSystemMetrics(SM_CYSCREEN));
        Tcl_SetResult(interp, const_cast<char*>(text.c_str()), TCL_VOLATILE);
        return TCL_OK;
    }
    if (what == "idle" && argc == 2) {
        // milliseconds since the desktop's last keyboard or mouse input (any process, injected input included): the driver notes input it did not send itself
        LASTINPUTINFO last{};
        last.cbSize = sizeof(last);
        if (!GetLastInputInfo(&last)) {
            Tcl_SetResult(interp, const_cast<char*>("artist_input idle: GetLastInputInfo failed"), TCL_STATIC);
            return TCL_ERROR;
        }
        const std::string text = std::to_string(static_cast<unsigned long>(GetTickCount() - last.dwTime));
        Tcl_SetResult(interp, const_cast<char*>(text.c_str()), TCL_VOLATILE);
        return TCL_OK;
    }
    if (what == "presses" && argc == 2) {
        const std::string text = std::to_string(g_presses) + " " + std::to_string(g_presses ? static_cast<unsigned long>(GetTickCount() - g_last_press) : 0UL);
        Tcl_SetResult(interp, const_cast<char*>(text.c_str()), TCL_VOLATILE);
        return TCL_OK;
    }
    if (what == "focus" && argc == 3) {
        const auto hwnd = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(std::strtoull(argv[2], nullptr, 0)));
        SetFocus(hwnd);
        return TCL_OK;
    }
    if (what == "move" && argc == 4) {
        input.type = INPUT_MOUSE;
        input.mi.dx = static_cast<LONG>(std::atoi(argv[2]) * 65535.0 / (GetSystemMetrics(SM_CXSCREEN) - 1) + 0.5);
        input.mi.dy = static_cast<LONG>(std::atoi(argv[3]) * 65535.0 / (GetSystemMetrics(SM_CYSCREEN) - 1) + 0.5);
        input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
    } else if (what == "button" && argc == 4) {
        const std::string b = argv[2], d = argv[3];
        input.type = INPUT_MOUSE;
        if (b == "left") input.mi.dwFlags = d == "down" ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
        else if (b == "middle") input.mi.dwFlags = d == "down" ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP;
        else if (b == "right") input.mi.dwFlags = d == "down" ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP;
        else {
            Tcl_SetResult(interp, const_cast<char*>("artist_input button left|middle|right down|up"), TCL_STATIC);
            return TCL_ERROR;
        }
    } else if (what == "key" && argc == 4) {
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = static_cast<WORD>(std::atoi(argv[2]));
        input.ki.dwFlags = std::string(argv[3]) == "up" ? KEYEVENTF_KEYUP : 0;
    } else {
        Tcl_SetResult(interp, const_cast<char*>("usage: artist_input move X Y | button <b> down|up | key VK down|up | focus HWND | screen | idle | presses"), TCL_STATIC);
        return TCL_ERROR;
    }
    const bool press = (what == "button" && std::string(argv[3]) == "down") || (what == "key" && std::string(argv[3]) != "up");
    if (what == "button" && press) {
        POINT pointer{};
        GetCursorPos(&pointer);
        if (!OwnProcessWindow(WindowFromPoint(pointer))) {
            Tcl_SetResult(interp, const_cast<char*>("artist_input refused: the window under the pointer is not a window of this program (another program is in front)"), TCL_STATIC);
            return TCL_ERROR;
        }
    }
    if (what == "key" && press && !OwnProcessWindow(GetForegroundWindow()) && !TakeForegroundIfIdle()) {
        Tcl_SetResult(interp, const_cast<char*>("artist_input refused: the foreground window is not a window of this program (another program has the focus)"), TCL_STATIC);
        return TCL_ERROR;
    }
    SendInput(1, &input, sizeof input);
    return TCL_OK;
}

// artist_frame (test driver aid): the last frame painted into an editor's render window, compared in memory. `snapshot <name> <hwnd>`, `diff <a> <b>` answers
// "<differing pixels> <min x> <min y> <max x> <max y> <width> <height>", `pixel <name> <x> <y>` answers "r g b" (y down), `save <name> <file.ppm>`.
struct FrameCopy {
    int width = 0, height = 0;
    std::vector<unsigned char> bgra;
};
std::map<std::string, FrameCopy> frame_copies;
bool CopyWindowFrame(HWND window, int& width, int& height, std::vector<unsigned char>& bgra);
int ArtistFrameCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    const std::string what = argc > 1 ? argv[1] : "";
    const auto fail = [&](const char* text) {
        Tcl_SetResult(interp, const_cast<char*>(text), TCL_STATIC);
        return TCL_ERROR;
    };
    if (what == "snapshot" && argc == 4) {
        FrameCopy copy;
        if (!CopyWindowFrame(reinterpret_cast<HWND>(static_cast<std::uintptr_t>(std::strtoull(argv[3], nullptr, 0))), copy.width, copy.height, copy.bgra)) return fail("no frame painted in that window");
        frame_copies[argv[2]] = std::move(copy);
        return TCL_OK;
    }
    if (what == "diff" && argc == 4) {
        const auto a = frame_copies.find(argv[2]), b = frame_copies.find(argv[3]);
        if (a == frame_copies.end() || b == frame_copies.end()) return fail("unknown snapshot");
        if (a->second.width != b->second.width || a->second.height != b->second.height) return fail("snapshots differ in size");
        long count = 0;
        int min_x = a->second.width, min_y = a->second.height, max_x = -1, max_y = -1;
        for (int y = 0; y < a->second.height; ++y)
            for (int x = 0; x < a->second.width; ++x) {
                const std::size_t i = (static_cast<std::size_t>(y) * a->second.width + x) * 4;
                if (a->second.bgra[i] != b->second.bgra[i] || a->second.bgra[i + 1] != b->second.bgra[i + 1] || a->second.bgra[i + 2] != b->second.bgra[i + 2]) {
                    ++count;
                    min_x = std::min(min_x, x); min_y = std::min(min_y, y); max_x = std::max(max_x, x); max_y = std::max(max_y, y);
                }
            }
        const std::string text = std::to_string(count) + " " + std::to_string(min_x) + " " + std::to_string(min_y) + " " + std::to_string(max_x) + " " + std::to_string(max_y) + " " +
                                 std::to_string(a->second.width) + " " + std::to_string(a->second.height);
        Tcl_SetResult(interp, const_cast<char*>(text.c_str()), TCL_VOLATILE);
        return TCL_OK;
    }
    if (what == "pixel" && argc == 5) {
        const auto a = frame_copies.find(argv[2]);
        if (a == frame_copies.end()) return fail("unknown snapshot");
        const int x = std::atoi(argv[3]), y = std::atoi(argv[4]);
        if (x < 0 || y < 0 || x >= a->second.width || y >= a->second.height) return fail("pixel outside the frame");
        const std::size_t i = (static_cast<std::size_t>(y) * a->second.width + x) * 4;
        const std::string text = std::to_string(a->second.bgra[i + 2]) + " " + std::to_string(a->second.bgra[i + 1]) + " " + std::to_string(a->second.bgra[i]);
        Tcl_SetResult(interp, const_cast<char*>(text.c_str()), TCL_VOLATILE);
        return TCL_OK;
    }
    if (what == "save" && argc == 4) {
        const auto a = frame_copies.find(argv[2]);
        if (a == frame_copies.end()) return fail("unknown snapshot");
        FILE* f = std::fopen(argv[3], "wb");
        if (!f) return fail("cannot write the file");
        std::fprintf(f, "P6\n%d %d\n255\n", a->second.width, a->second.height);
        for (std::size_t i = 0; i + 3 < a->second.bgra.size(); i += 4) {
            const unsigned char rgb[3] = {a->second.bgra[i + 2], a->second.bgra[i + 1], a->second.bgra[i]};
            std::fwrite(rgb, 1, 3, f);
        }
        std::fclose(f);
        return TCL_OK;
    }
    return fail("usage: artist_frame snapshot <name> <hwnd> | diff <a> <b> | pixel <name> <x> <y> | save <name> <file.ppm>");
}

// ---- window placement (include/videlicet/window_clamp.hpp) ---------------------------------------------------------------------------------------------------
// The work areas (monitor without the task bar) of the monitors, the primary one first. ARTIST_VIRTUAL_SCREEN=<w>x<h> is the harness's explicit opt-in to a screen larger than the
// machine's (stubs.tcl): then no window is limited to a monitor.
std::vector<artist::Rect> WorkAreas() {
    std::vector<artist::Rect> works;
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR monitor, HDC, LPRECT, LPARAM data) -> BOOL {
            auto& list = *reinterpret_cast<std::vector<artist::Rect>*>(data);
            MONITORINFO info{};
            info.cbSize = sizeof info;
            if (!GetMonitorInfoA(monitor, &info)) return TRUE;
            const artist::Rect work{info.rcWork.left, info.rcWork.top, info.rcWork.right - info.rcWork.left, info.rcWork.bottom - info.rcWork.top};
            if (info.dwFlags & MONITORINFOF_PRIMARY) list.insert(list.begin(), work);
            else list.push_back(work);
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&works));
    if (works.empty()) {
        RECT rect{0, 0, 1024, 768};
        SystemParametersInfoA(SPI_GETWORKAREA, 0, &rect, 0);
        works.push_back({rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top});
    }
    return works;
}
bool VirtualScreenRequested() {
    const char* value = std::getenv("ARTIST_VIRTUAL_SCREEN");
    return value && *value;
}
std::string RectText(const artist::Rect& r) { return std::to_string(r.x) + " " + std::to_string(r.y) + " " + std::to_string(r.w) + " " + std::to_string(r.h); }

// artist_work_area [x y w h]: the work area of the primary monitor, or of the monitor that the rectangle belongs to; "x y w h"
int ArtistWorkAreaCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    const auto works = WorkAreas();
    artist::Rect chosen = works.front();
    if (argc == 5) chosen = works[artist::pick_work_area({std::atoi(argv[1]), std::atoi(argv[2]), std::atoi(argv[3]), std::atoi(argv[4])}, works)];
    Tcl_SetResult(interp, const_cast<char*>(RectText(chosen).c_str()), TCL_VOLATILE);
    return TCL_OK;
}
// artist_clamp x y w h: the rectangle moved and shrunk into the work area of the monitor it mostly lies on; "x y w h"
int ArtistClampCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    if (argc != 5) {
        Tcl_SetResult(interp, const_cast<char*>("usage: artist_clamp x y w h"), TCL_STATIC);
        return TCL_ERROR;
    }
    const artist::Rect r = artist::clamp_to_monitors({std::atoi(argv[1]), std::atoi(argv[2]), std::atoi(argv[3]), std::atoi(argv[4])}, WorkAreas());
    Tcl_SetResult(interp, const_cast<char*>(RectText(r).c_str()), TCL_VOLATILE);
    return TCL_OK;
}
// artist_window_rect <hwnd>: "left top width height" of the window on the screen followed by "x y w h" of the work area of the monitor it mostly lies on (a read out, no change)
int ArtistWindowRectCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    if (argc != 2) {
        Tcl_SetResult(interp, const_cast<char*>("usage: artist_window_rect <hwnd>"), TCL_STATIC);
        return TCL_ERROR;
    }
    const auto hwnd = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(std::strtoull(argv[1], nullptr, 0)));
    RECT rect;
    if (!IsWindow(hwnd) || !GetWindowRect(hwnd, &rect)) {
        Tcl_SetResult(interp, const_cast<char*>("not a window"), TCL_STATIC);
        return TCL_ERROR;
    }
    const artist::Rect window{rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top};
    const auto works = WorkAreas();
    const std::string text = RectText(window) + " " + RectText(works[artist::pick_work_area(window, works)]);
    Tcl_SetResult(interp, const_cast<char*>(text.c_str()), TCL_VOLATILE);
    return TCL_OK;
}

// sub_1002C9F0: the window loses its caption and system menu entries and is reframed.
void RemoveBorder(std::uintptr_t handle) {
    const auto hwnd = reinterpret_cast<HWND>(handle);
    LONG style = GetWindowLongA(hwnd, GWL_STYLE);
    SetWindowLongA(hwnd, GWL_STYLE, style & 0xFF3FFFFF);
    if (HMENU menu = GetSystemMenu(hwnd, FALSE)) {
        DeleteMenu(menu, SC_MOVE, MF_BYCOMMAND);
        DeleteMenu(menu, SC_SIZE, MF_BYCOMMAND);
        DeleteMenu(menu, SC_MAXIMIZE, MF_BYCOMMAND);
    }
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

// `everest process <hwnd>`: dispatch the pending messages of that window until WM_QUIT-like message 18 (sub_1002C370).
void ProcessWindow(std::uintptr_t handle) {
    MSG msg;
    const auto hwnd = reinterpret_cast<HWND>(handle);
    while (PeekMessageA(&msg, hwnd, 0, 0xFFFF, PM_REMOVE)) {
        if (msg.message == 18) break;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

// ---- the editors' render windows (Editor::Open_Editor_Window 005AA910: OCS_open with style 0x50000000 = WS_CHILD | WS_VISIBLE, parent = the UI's frame) ----
// viz.exe draws into an OpenGL window of its own. This host has the engine render offscreen (Engine::redraw_editors) and paints the frame with GDI, which keeps
// the engine free of window handling and works in a child window of a Tk frame without sharing a pixel format with anything.
struct EditorWindow {
    int width = 0, height = 0;
    std::vector<unsigned char> bgra;  // top down
    int frame_width = 0, frame_height = 0;
};
std::map<HWND, EditorWindow> editor_windows;

bool CopyWindowFrame(HWND window, int& width, int& height, std::vector<unsigned char>& bgra) {
    // `window` is the render window or its parent (the Tk frame the script knows)
    auto it = editor_windows.find(window);
    if (it == editor_windows.end())
        for (it = editor_windows.begin(); it != editor_windows.end(); ++it)
            if (GetParent(it->first) == window) break;
    if (it == editor_windows.end() || it->second.bgra.empty()) return false;
    width = it->second.frame_width;
    height = it->second.frame_height;
    bgra = it->second.bgra;
    return true;
}

// OCS::GetKeyboardState 006C2F00: the key word of every mouse event (bits as in videlicet::viewport::key), polled with GetKeyState.
unsigned EditorKeyState() {
    struct Entry { int vk; unsigned bit; };
    static const Entry table[] = {{162, viewport::key::left_ctrl}, {164, viewport::key::left_alt}, {16, viewport::key::shift}, {67, viewport::key::c}, {90, viewport::key::z},
                                  {88, viewport::key::x}, {70, viewport::key::f}, {79, viewport::key::o}, {73, viewport::key::i}, {80, viewport::key::p}, {85, viewport::key::u},
                                  {86, viewport::key::v}, {78, viewport::key::n}, {163, viewport::key::right_ctrl}, {165, viewport::key::right_alt}};
    unsigned keys = 0;
    for (const auto& entry : table)
        if (GetKeyState(entry.vk) & 0x8000) keys |= entry.bit;
    return keys;
}

double EditorTime() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// OCS::WindowProc 006C3160: a button press takes the keyboard focus and captures the mouse (OCS::SetInputFocus / CaptureMouse); the release gives the capture back.
void ForwardMouse(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (!host.backend) return;
    viewport::Event event;
    event.x = static_cast<short>(LOWORD(lparam));
    event.y = static_cast<short>(HIWORD(lparam));
    event.flags = static_cast<unsigned>(wparam) & 0xffffu;
    event.keys = EditorKeyState();
    event.time = EditorTime();
    switch (msg) {
        case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: case WM_RBUTTONDOWN:
            SetFocus(hwnd);
            SetCapture(hwnd);
            event.kind = viewport::Event::Kind::button_down;
            break;
        case WM_LBUTTONUP: case WM_MBUTTONUP: case WM_RBUTTONUP:
            if (GetCapture() == hwnd && !(wparam & (MK_LBUTTON | MK_MBUTTON | MK_RBUTTON))) ReleaseCapture();
            event.kind = viewport::Event::Kind::button_up;
            break;
        default:
            event.kind = viewport::Event::Kind::move;
            break;
    }
    host.backend->editor_input(reinterpret_cast<std::uintptr_t>(hwnd), event);
}

void ForwardKey(HWND hwnd, UINT msg, WPARAM wparam) {
    if (!host.backend) return;
    viewport::Event event;
    event.kind = (msg == WM_KEYUP || msg == WM_SYSKEYUP) ? viewport::Event::Kind::key_up : viewport::Event::Kind::key_down;
    event.virtual_key = static_cast<unsigned>(wparam);
    event.keys = EditorKeyState();
    event.time = EditorTime();
    host.backend->editor_input(reinterpret_cast<std::uintptr_t>(hwnd), event);
}

// artist_editor_event (test driver aid, no operating system input): `artist_editor_event <hwnd> down|up|move <x> <y> [left|middle|right]` gives an editor's render window the mouse
// event its window procedure would have forwarded (client pixels, y down), straight to the engine; nothing is sent to the desktop. The window handle is what WINDOW_OPEN_ON_PARENT answered.
int ArtistEditorEventCmd(ClientData, Tcl_Interp* interp, int argc, const char* argv[]) {
    if (argc < 5 || argc > 6) {
        Tcl_SetResult(interp, const_cast<char*>("usage: artist_editor_event HWND down|up|move X Y [left|middle|right]"), TCL_STATIC);
        return TCL_ERROR;
    }
    const std::string kind = argv[2], button = argc == 6 ? argv[5] : "left";
    HWND hwnd = reinterpret_cast<HWND>(static_cast<std::uintptr_t>(std::strtoull(argv[1], nullptr, 0)));
    if (!host.backend || editor_windows.find(hwnd) == editor_windows.end()) {
        Tcl_SetResult(interp, const_cast<char*>("artist_editor_event: not an editor render window"), TCL_STATIC);
        return TCL_ERROR;
    }
    viewport::Event event;
    event.x = std::atoi(argv[3]);
    event.y = std::atoi(argv[4]);
    event.flags = button == "middle" ? 0x10u : button == "right" ? 0x2u : 0x1u;  // MK_MBUTTON / MK_RBUTTON / MK_LBUTTON
    if (kind == "up") event.flags = 0;
    event.keys = 0;
    event.time = EditorTime();
    event.kind = kind == "down" ? viewport::Event::Kind::button_down : kind == "up" ? viewport::Event::Kind::button_up : viewport::Event::Kind::move;
    host.backend->editor_input(reinterpret_cast<std::uintptr_t>(hwnd), event);
    return TCL_OK;
}

LRESULT CALLBACK EditorWndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            RECT rect;
            GetClientRect(hwnd, &rect);
            const auto it = editor_windows.find(hwnd);
            if (it != editor_windows.end() && !it->second.bgra.empty()) {
                BITMAPINFO info{};
                info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                info.bmiHeader.biWidth = it->second.frame_width;
                info.bmiHeader.biHeight = -it->second.frame_height;
                info.bmiHeader.biPlanes = 1;
                info.bmiHeader.biBitCount = 32;
                info.bmiHeader.biCompression = BI_RGB;
                StretchDIBits(dc, 0, 0, rect.right, rect.bottom, 0, 0, it->second.frame_width, it->second.frame_height, it->second.bgra.data(), &info, DIB_RGB_COLORS, SRCCOPY);
            } else {
                FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: case WM_RBUTTONDOWN:
        case WM_LBUTTONUP: case WM_MBUTTONUP: case WM_RBUTTONUP: case WM_MOUSEMOVE:
            ForwardMouse(hwnd, msg, wparam, lparam);
            return 0;
        case WM_KEYUP: case WM_SYSKEYUP: case WM_KEYDOWN: case WM_SYSKEYDOWN:
            ForwardKey(hwnd, msg, wparam);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

std::uintptr_t OpenEditorWindow(std::uintptr_t parent, int width, int height) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc{};
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = EditorWndProc;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
        wc.lpszClassName = "VidelicetEditorView";
        if (!RegisterClassA(&wc)) return 0;
        registered = true;
    }
    const auto parent_window = reinterpret_cast<HWND>(parent);
    if (parent && !IsWindow(parent_window)) return 0;
    // a window of its own (no Tk frame to hold it) is kept inside the primary monitor's work area, whatever the output size is
    artist::Rect placed{0, 0, width, height};
    if (!parent && !VirtualScreenRequested()) placed = artist::clamp_to_monitors(placed, {WorkAreas().front()});
    HWND hwnd = CreateWindowExA(0, "VidelicetEditorView", "", parent ? (WS_CHILD | WS_VISIBLE) : WS_OVERLAPPEDWINDOW | WS_VISIBLE, placed.x, placed.y, placed.w, placed.h, parent_window,
                                nullptr, GetModuleHandleA(nullptr), nullptr);
    if (!hwnd) return 0;
    editor_windows[hwnd] = EditorWindow{width, height, {}, 0, 0};
    return reinterpret_cast<std::uintptr_t>(hwnd);
}

void ResizeEditorWindow(std::uintptr_t window, int width, int height) {
    const auto hwnd = reinterpret_cast<HWND>(window);
    SetWindowPos(hwnd, nullptr, 0, 0, width, height, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE);
}

void CloseEditorWindow(std::uintptr_t window) {
    const auto hwnd = reinterpret_cast<HWND>(window);
    editor_windows.erase(hwnd);
    DestroyWindow(hwnd);
}

void ShowEditorWindow(std::uintptr_t window, bool show) { ShowWindow(reinterpret_cast<HWND>(window), show ? SW_SHOW : SW_HIDE); }

// OCS::IsVisible: a window whose Tk frame is not mapped (the side views outside the Views mode) is not drawn
bool EditorWindowVisible(std::uintptr_t window) { return IsWindowVisible(reinterpret_cast<HWND>(window)) != FALSE; }

void PaintEditorFrames(const std::vector<viz::Engine::EditorFrame>& frames) {
    for (const auto& frame : frames) {
        const auto hwnd = reinterpret_cast<HWND>(frame.window);
        const auto it = editor_windows.find(hwnd);
        if (it == editor_windows.end() || frame.image.width == 0) continue;
        auto& window = it->second;
        window.frame_width = static_cast<int>(frame.image.width);
        window.frame_height = static_cast<int>(frame.image.height);
        window.bgra.resize(frame.image.rgba.size());
        for (std::size_t i = 0; i + 3 < frame.image.rgba.size(); i += 4) {
            window.bgra[i] = frame.image.rgba[i + 2];
            window.bgra[i + 1] = frame.image.rgba[i + 1];
            window.bgra[i + 2] = frame.image.rgba[i];
            window.bgra[i + 3] = 255;
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        UpdateWindow(hwnd);
    }
}

// --exit-after-ms: a watchdog thread marks an async handler, which Tcl runs between two commands of the interpreter thread even when a script
// is stuck in a loop; it logs the Tcl stack (where the UI was) and exits.
void debug_trace_line(const char* format, ...);
void FlushDebugTrace();

Tcl_AsyncHandler watchdog_handler = nullptr;
std::atomic<bool> watchdog_fired{false};
int WatchdogProc(ClientData, Tcl_Interp* interp, int) {
    FlushDebugTrace();
    // Tcl_AsyncInvoke from the event loop can pass a null interp (the async handler was made with Tcl_AsyncCreate, not tied to an interpreter):
    // the host's interpreter is the one to evaluate in (calling Tcl_Eval(NULL, ...) crashed in TclEvalEx when a run hit --exit-after-ms in the event loop).
    Tcl_Eval(interp ? interp : host.interp,
             "puts stderr \"\\[artist\\] time limit reached; Tcl stack:\"\n"
             "for {set i [info level]} {$i > 0} {incr i -1} {puts stderr \"  level $i: [string range [info level $i] 0 160]\"}\n"
             "exit");
    return TCL_OK;
}

void TimerTick(ClientData data);

// Measurement lines of ARTIST_FRAME_LOG / ARTIST_TIMER_LOG are buffered and written out once at exit: a write to stderr per frame or tick blocks for hundreds of
// milliseconds while a build saturates the disk and would distort the very timing being measured.
std::string debug_trace;
void FlushDebugTrace() {
    if (debug_trace.empty()) return;
    std::fwrite(debug_trace.data(), 1, debug_trace.size(), stderr);
    std::fflush(stderr);
    debug_trace.clear();
}
struct DebugTraceFlush {
    ~DebugTraceFlush() { FlushDebugTrace(); }
} debug_trace_flush;
// `artist_trace_flush`: writes the buffered ARTIST_FRAME_LOG / ARTIST_TIMER_LOG lines now (a Tcl `exit` may spend seconds in widget teardown before the
// destructor above runs; measurement drivers call this before they exit).
int ArtistTraceFlushCmd(ClientData, Tcl_Interp*, int, const char*[]) {
    FlushDebugTrace();
    return TCL_OK;
}
void debug_trace_line(const char* format, ...) {
    char line[256];
    va_list args;
    va_start(args, format);
    const int n = std::vsnprintf(line, sizeof line, format, args);
    va_end(args);
    if (n <= 0) return;
    debug_trace.append(line, std::min(static_cast<std::size_t>(n), sizeof line - 1));
    debug_trace.push_back('\n');
}

void TimerTick(ClientData data) {
    if (watchdog_fired) {  // idle in the event loop: the async handler only runs between commands
        std::cerr << "[artist] time limit reached (idle in the event loop)\n";
        Tcl_Eval(host.interp, "exit");
        return;
    }
    static const bool timer_log = [] { const char* v = std::getenv("ARTIST_TIMER_LOG"); return v && *v && std::string(v) != "0"; }();
    static const auto timer_log_start = std::chrono::steady_clock::now();
    const auto tick_start = std::chrono::steady_clock::now();
    const int fields_run = host.backend->pump();
    const auto tick_pumped = std::chrono::steady_clock::now();
    if (timer_log) {
        debug_trace_line("[artist] tick t=%.1f fields=%d pump=%.2f", std::chrono::duration<double, std::milli>(tick_start - timer_log_start).count(),
                         fields_run, std::chrono::duration<double, std::milli>(tick_pumped - tick_start).count());
    }
    if (std::getenv("ARTIST_HEARTBEAT")) {  // diagnostics: proves the timer chain is alive
        static auto last_beat = std::chrono::steady_clock::now();
        if (std::chrono::steady_clock::now() - last_beat >= std::chrono::seconds(5)) {
            std::cerr << "[artist] heartbeat" << std::endl;
            last_beat = std::chrono::steady_clock::now();
        }
    }
    {   // the editors' render windows: a new frame per frame slot of the engine's field pump — one frame per two fields, 29.97 fps for the 59.94 fields/s of 1080P_2997
        // (the original's Communication::Check_Command calls EDITORPOOL::update_sceneeditors every field and SCENE_EDITOR::update redraws when the scene changed or
        // its camera is animated; Engine::redraw_editors makes the same decision per editor: dirty, edit generation, pose stamp). ARTIST_NO_REDRAW=1 turns it off.
        // ARTIST_FRAME_LOG=1: one line per painted editor frame on stderr (t = since the first tick, dt = since the previous frame).
        static const bool frame_log = [] { const char* v = std::getenv("ARTIST_FRAME_LOG"); return v && *v && std::string(v) != "0"; }();
        static const auto frame_log_start = std::chrono::steady_clock::now();
        static auto frame_log_last = frame_log_start;
        static unsigned long long frame_log_count = 0;
        static unsigned long long frame_slots_seen = 0;
        const unsigned long long frame_slot = host.backend->fields_executed() / 2;
        if (frame_slot > frame_slots_seen) {
            frame_slots_seen = frame_slot;
            if (!std::getenv("ARTIST_NO_REDRAW")) {
                const bool trace = std::getenv("ARTIST_HEARTBEAT") != nullptr;
                const auto render_start = std::chrono::steady_clock::now();
                auto frames = host.backend->redraw_editors();
                const auto render_end = std::chrono::steady_clock::now();
                if (trace && !frames.empty()) std::cerr << "[artist] redraw: " << frames.size() << " frame(s) rendered" << std::endl;
                PaintEditorFrames(frames);
                const auto paint_end = std::chrono::steady_clock::now();
                if (timer_log) {
                    debug_trace_line("[artist] redraw t=%.1f frames=%zu render=%.2f paint=%.2f",
                                     std::chrono::duration<double, std::milli>(render_start - timer_log_start).count(), frames.size(),
                                     std::chrono::duration<double, std::milli>(render_end - render_start).count(),
                                     std::chrono::duration<double, std::milli>(paint_end - render_end).count());
                }
                if (trace && !frames.empty()) std::cerr << "[artist] redraw: painted" << std::endl;
                if (frame_log && !frames.empty()) {
                    const auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
                    ++frame_log_count;
                    for (const auto& frame : frames) {
                        debug_trace_line("[artist] frame=%llu editor=%d t=%.1f dt=%.1f render=%.1f paint=%.1f size=%ux%u", frame_log_count, frame.editor,
                                         ms(frame_log_start, paint_end), ms(frame_log_last, paint_end), ms(render_start, render_end), ms(render_end, paint_end),
                                         frame.image.width, frame.image.height);
                    }
                    frame_log_last = paint_end;
                }
            }
        }
    }
    if (host.backend->exit_requested()) {
        if (!host.exit_logged) std::cerr << "[artist] the engine received MAIN EXIT\n";
        host.exit_logged = true;
        Tcl_Eval(host.interp, "exit");
        return;
    }
    // the next tick is when the next engine field is due (1 ms timer resolution, timeBeginPeriod in main): the pump runs at the unit's field rate and the
    // frame slots of two fields at 29.97 fps, instead of the 15.6 ms quantised 8 ms timer with a 100 ms frame gate this host had before.
    const int next_delay = host.backend->ms_until_next_field();
    if (timer_log) {
        debug_trace_line("[artist] tick end t=%.1f next=%d", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - timer_log_start).count(), next_delay);
    }
    Tcl_CreateTimerHandler(next_delay, TimerTick, data);
}

// ---- UI themes (docs/ARTIST_THEMES.md; tools/artist-tcl/themes.tcl decides, src/artist/theme_remap.cpp holds the tables) --------------------------------------------
// The explicit colours the scripts give their widgets are rewritten on their way into Tk. `artist_theme hook <cmd>...` replaces the object procedure of widget
// creation commands (button, frame, tixHList, tixDisplayStyle ...); every widget they create gets its command's object procedure replaced too (the command keeps its
// name, token and delete procedure, so Tk, Tix's `rename $w $w:root` and `destroy` are unaffected). Only the subcommands that take options are scanned.
artist::theme::Remapper theme_remap;
std::map<std::string, int> theme_census;  // "class option {value}" -> count, while `artist_theme census on`

struct ThemeHooked {
    Tcl_ObjCmdProc* proc = nullptr;
    ClientData data = nullptr;
    Tcl_CmdDeleteProc* del = nullptr;
    ClientData del_data = nullptr;
};

// Calls the original procedure with the colour options from word `first` on remapped (the original words when nothing changed).
int ThemeCall(const ThemeHooked& h, Tcl_Interp* interp, int objc, Tcl_Obj* const objv[], int first) {
    if (objc <= first + 1) return h.proc(h.data, interp, objc, objv);
    std::vector<std::string> words;
    words.reserve(static_cast<std::size_t>(objc));
    bool any = false;
    for (int i = 0; i < objc; ++i) {
        words.emplace_back(Tcl_GetString(objv[i]));
        if (i >= first && artist::theme::option_class(words.back()) >= 0) any = true;
    }
    if (!any || theme_remap.remap(words, static_cast<std::size_t>(first)) == 0) return h.proc(h.data, interp, objc, objv);
    std::vector<Tcl_Obj*> args(static_cast<std::size_t>(objc));
    for (int i = 0; i < objc; ++i) {
        args[i] = words[i] == Tcl_GetString(objv[i]) ? objv[i] : Tcl_NewStringObj(words[i].c_str(), -1);
        Tcl_IncrRefCount(args[i]);
    }
    const int code = h.proc(h.data, interp, objc, args.data());
    for (Tcl_Obj* o : args) Tcl_DecrRefCount(o);
    return code;
}

void ThemeDeleteProc(ClientData cd) {
    auto* h = static_cast<ThemeHooked*>(cd);
    if (h->del) h->del(h->del_data);
    delete h;
}

// Replaces the object procedure of the command `name` (fully qualified) by `proc`; false when there is no such command, it is not an object command, or it is hooked.
bool ThemeHookCommand(Tcl_Interp* interp, const std::string& name, Tcl_ObjCmdProc* proc) {
    Tcl_CmdInfo info{};
    if (!Tcl_GetCommandInfo(interp, name.c_str(), &info) || !info.isNativeObjectProc || !info.objProc) return false;
    if (info.objProc == proc) return false;
    auto* h = new ThemeHooked{info.objProc, info.objClientData, info.deleteProc, info.deleteData};
    info.objProc = proc;
    info.objClientData = h;
    info.deleteProc = ThemeDeleteProc;
    info.deleteData = h;
    Tcl_SetCommandInfo(interp, name.c_str(), &info);
    return true;
}

int ThemeInstanceProc(ClientData cd, Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]) {
    const auto& h = *static_cast<ThemeHooked*>(cd);
    if (objc < 3 || !artist::theme::scans_subcommand(Tcl_GetString(objv[1]))) return h.proc(h.data, interp, objc, objv);
    // text `tag configure <tag> ...`, HList `add <entry> ...`, canvas `create <type> <coords> ...`: scanning from word 2 finds the options wherever they start
    return ThemeCall(h, interp, objc, objv, 2);
}

int ThemeCreateProc(ClientData cd, Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]) {
    const auto& h = *static_cast<ThemeHooked*>(cd);
    const int code = ThemeCall(h, interp, objc, objv, 2);  // <class> <path> -option value ...; tixDisplayStyle <itemtype> -option value ...
    if (code == TCL_OK) {
        const std::string made = Tcl_GetStringResult(interp);  // the new widget's path, or the display style's command name
        if (!made.empty() && made.find(' ') == std::string::npos) ThemeHookCommand(interp, "::" + made, ThemeInstanceProc);
    }
    return code;
}

// artist_theme table <class> {from to ...} | hook <command>... | patch <widget>... | lookup <option> <value> | census on|off|get | clear
int ArtistThemeCmd(ClientData, Tcl_Interp* interp, int objc, Tcl_Obj* const objv[]) {
    const auto fail = [interp](const std::string& text) {
        Tcl_SetObjResult(interp, Tcl_NewStringObj(text.c_str(), -1));
        return TCL_ERROR;
    };
    const std::string what = objc > 1 ? Tcl_GetString(objv[1]) : "";
    if (what == "table" && objc == 4) {
        const int cls = artist::theme::class_from_name(Tcl_GetString(objv[2]));
        if (cls < 0) return fail(std::string("unknown colour class ") + Tcl_GetString(objv[2]));
        int n = 0;
        Tcl_Obj** items = nullptr;
        if (Tcl_ListObjGetElements(interp, objv[3], &n, &items) != TCL_OK) return TCL_ERROR;
        if (n % 2) return fail("the table is a list of from / to pairs");
        std::vector<std::pair<std::string, std::string>> pairs;
        for (int i = 0; i + 1 < n; i += 2) pairs.emplace_back(Tcl_GetString(items[i]), Tcl_GetString(items[i + 1]));
        theme_remap.set_table(cls, std::move(pairs));
        Tcl_SetObjResult(interp, Tcl_NewWideIntObj(static_cast<Tcl_WideInt>(theme_remap.size(cls))));
        return TCL_OK;
    }
    if (what == "hook" || what == "patch") {
        int hooked = 0;
        for (int i = 2; i < objc; ++i) {
            std::string name = Tcl_GetString(objv[i]);
            if (!name.starts_with("::")) name = "::" + name;
            hooked += ThemeHookCommand(interp, name, what == "hook" ? ThemeCreateProc : ThemeInstanceProc) ? 1 : 0;
        }
        Tcl_SetObjResult(interp, Tcl_NewIntObj(hooked));
        return TCL_OK;
    }
    if (what == "lookup" && objc == 4) {
        const std::string* to = theme_remap.lookup(Tcl_GetString(objv[2]), Tcl_GetString(objv[3]));
        Tcl_SetObjResult(interp, Tcl_NewStringObj(to ? to->c_str() : Tcl_GetString(objv[3]), -1));
        return TCL_OK;
    }
    if (what == "census" && objc == 3) {
        const std::string mode = Tcl_GetString(objv[2]);
        if (mode == "on") {
            theme_remap.census = [](int cls, std::string_view option, std::string_view value) {
                ++theme_census[std::string(artist::theme::class_name(cls)) + " " + std::string(option) + " {" + std::string(value) + "}"];
            };
        } else if (mode == "off") {
            theme_remap.census = nullptr;
        } else if (mode == "get") {
            Tcl_Obj* list = Tcl_NewListObj(0, nullptr);
            for (const auto& [key, count] : theme_census) {
                Tcl_ListObjAppendElement(interp, list, Tcl_NewStringObj(key.c_str(), -1));
                Tcl_ListObjAppendElement(interp, list, Tcl_NewIntObj(count));
            }
            Tcl_SetObjResult(interp, list);
        } else {
            return fail("artist_theme census on|off|get");
        }
        return TCL_OK;
    }
    if (what == "clear" && objc == 2) {
        theme_remap.clear();
        return TCL_OK;
    }
    if (what == "gl" && objc == 5) {
        // the UI colours of the object editor windows (src/artist_gl.cpp EditorPalette): font editor background, glyphs, image editor background, as #rrggbb
        std::array<std::array<float, 3>, 3> c{};
        for (int i = 0; i < 3; ++i) {
            unsigned r = 0, g = 0, b = 0;
            if (std::sscanf(Tcl_GetString(objv[2 + i]), "#%2x%2x%2x", &r, &g, &b) != 3) return fail("artist_theme gl wants #rrggbb colours");
            c[i] = {r / 255.0f, g / 255.0f, b / 255.0f};
        }
        artist_gl::set_editor_palette({c[0], c[1], c[2]});
        return TCL_OK;
    }
    return fail("usage: artist_theme table <class> {from to ...} | hook <command>... | patch <widget>... | lookup <option> <value> | census on|off|get | clear | gl <font bg> <font ink> <image bg>");
}

// Written at startup, before anything of the unit's scripts runs. Logs every unknown command at the point where it fails.
constexpr const char* prologue_packages = R"TCL(
package require Itcl
package require Itk
)TCL";
// After the compat layer, which hooks `source` and must be in place before Tix loads its library.
constexpr const char* prologue = R"TCL(
package require Tix
# the unit's own Tix bitmaps (a superset of the stock ones: tixExControl's reset.xbm is Vizrt's)
# Tix 4.1.8 applied its colour scheme when it was loaded; 8.4.3 only on request (the scripts read option get ... background label)
tix initstyle
catch {tix addbitmapdir "$env(VIZ_PATH)/library/tix/bitmaps"}
proc artist_log {text} {puts stderr "\[artist\] $text"}
rename ::unknown ::artist_tcl_unknown
proc ::unknown {args} {
    set code [catch {uplevel 1 [list ::artist_tcl_unknown {*}$args]} res opts]
    if {$code == 1 && [string match "invalid command name*" $res]} {
        artist_log "MISSING COMMAND: [lindex $args 0]   (in: [string range [info level -1] 0 100])"
    }
    return -options $opts $res
}
proc ::bgerror {msg} {
    artist_log "background error: $msg"
    artist_log "errorInfo: $::errorInfo"
}
)TCL";

void usage() {
    std::cerr << "videlicet-artist --viz-path <dir with main\\ and library\\> --pool <viz data directory> [--config-dir <dir with VIZ.cfg and *.dp>]\n"
                 "                 [--save-root <writable scratch directory for saved scenes>] [--plugin-catalog <plugin registrations>] [--path-alias <from>=<to>]... [--tcl-prefix <Tcl/Tk install prefix>] [--compat <tix_compat.tcl>] [--theme <classic|lab-dark|lab-white|name|file.json>] [--exit-after-ms <n>] [--eval <tcl script> | --eval-file <file>] [--verbose]\n";
}

}  // namespace

// Windows' default timer resolution is 15.6 ms: a Tk timer wait of 8 ms (and the 16.7 ms field period) is then rounded up to whole 15.6 ms ticks and the engine's
// field pump and the editors' redraw lag behind. 1 ms for the lifetime of the host (timeEndPeriod restores it on a normal return; Tcl `exit` ends the process).
struct TimerResolution {
    UINT ms;
    explicit TimerResolution(UINT period) : ms(period) { timeBeginPeriod(ms); }
    ~TimerResolution() { timeEndPeriod(ms); }
};

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    fs::path viz_path, pool, config_dir, prefix, compat, save_root, plugin_catalog;
    std::vector<std::pair<std::string, fs::path>> aliases;
#ifdef VIDELICET_ARTIST_TCL_DIR
    compat = fs::path(VIDELICET_ARTIST_TCL_DIR) / "tix_compat.tcl";
#endif
#ifdef VIDELICET_TCL_PREFIX
    prefix = VIDELICET_TCL_PREFIX;
#endif
    int exit_after_ms = 0;
    bool verbose = false;
    std::string extra, theme;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto value = [&]() -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument("missing value for " + arg);
            return argv[++i];
        };
        try {
            if (arg == "--viz-path") viz_path = value();
            else if (arg == "--pool") pool = value();
            else if (arg == "--config-dir") config_dir = value();
            else if (arg == "--tcl-prefix") prefix = value();
            else if (arg == "--save-root") save_root = value();
            else if (arg == "--plugin-catalog") plugin_catalog = value();
            else if (arg == "--compat") compat = value();
            else if (arg == "--path-alias") {
                const auto text = value();
                const auto eq = text.find('=');
                if (eq == std::string::npos) throw std::invalid_argument("--path-alias needs <from>=<to>");
                aliases.emplace_back(text.substr(0, eq), fs::path(text.substr(eq + 1)));
            }
            else if (arg == "--theme") theme = value();
            else if (arg == "--exit-after-ms") exit_after_ms = std::stoi(value());
            else if (arg == "--eval") extra = value();
            else if (arg == "--eval-file") extra = "source {" + fs::path(value()).generic_string() + "}";
            else if (arg == "--verbose") verbose = true;
            else {
                usage();
                return 2;
            }
        } catch (const std::exception& e) {
            std::cerr << e.what() << "\n";
            usage();
            return 2;
        }
    }
    if (viz_path.empty() || pool.empty() || prefix.empty()) {
        usage();
        return 2;
    }
    TimerResolution timer_resolution(1);
    if (!fs::is_directory(viz_path / "main") || !fs::is_directory(viz_path / "library")) {
        std::cerr << "--viz-path must contain main\\ and library\\ (a scratch copy: the scripts write logs and caches there)\n";
        return 2;
    }

    // Environment the scripts read (startup.itk: VIZ_PATH, RENDERER_ARGS, PEAK_APP_NAME; the library scripts of the unit are not used for
    // Tcl/Tk/itcl/itk/Tix: those come from <prefix>).
    const auto set_env = [](const char* name, const std::string& value) { _putenv_s(name, value.c_str()); };
    set_env("VIZ_PATH", viz_path.generic_string());
    set_env("PEAK_APP_NAME", "EVEREST");
    set_env("RENDERER_ARGS", " ");  // an empty value would delete the variable on Windows; startup.itk reads it as a list
    set_env("RENDERER_PROCESS", "viz");
    set_env("RENDERER_PROCESSOR", "0");
    set_env("TCL_LIBRARY", (prefix / "lib" / "tcl8.6").generic_string());
    set_env("TK_LIBRARY", (prefix / "lib" / "tk8.6").generic_string());
    set_env("TCLLIBPATH", (prefix / "lib").generic_string());

    viz::EngineOptions options;
    // The unit's VIZ.cfg names its own install ("C:/Program Files/vizrt/viz"): answered as the scratch VIZ_PATH, so the Import editor and the other
    // path fields never list a directory of this machine's C: drive (a deployment mapping, like the clip aliases of `serve`). The data root below
    // the install (scene-saved clip/image names such as ...\viz\data\audio\...) maps to the unit's pool, where those files actually live; mapping it
    // to the scratch VIZ_PATH left every VIZSound clip unopenable.
    options.path_aliases.emplace_back("C:/Program Files/vizrt/viz/data", pool);
    options.path_aliases.emplace_back("C:/Program Files (x86)/vizrt/viz/data", pool);
    options.path_aliases.emplace_back("C:/Program Files/vizrt/viz", viz_path);
    options.path_aliases.emplace_back("C:/Program Files (x86)/vizrt/viz", viz_path);
    for (auto& alias : aliases) options.path_aliases.push_back(std::move(alias));
    // the render area of the scene editor is the output size (1920x1080 for the 1080P systems): on a monitor that cannot hold it the GUI gets a preview of the same aspect that
    // fits half of the work area (the original runs on a window of the output's size). Not with the harness's explicit virtual screen.
    if (!VirtualScreenRequested()) {
        const auto work = WorkAreas().front();
        options.editor_size_limit = std::make_pair(work.w / 2, work.h / 2);
    }
    options.editor_windows = viz::EditorWindowHost{OpenEditorWindow, ResizeEditorWindow, ShowEditorWindow, CloseEditorWindow, EditorWindowVisible};
    options.editor_graphics = artist_gl::editor_graphics();  // the editor's drawing: icons, object editor windows, overlays (docs/SPLIT.md)
    options.save_root = save_root;
    options.plugin_catalog = plugin_catalog;
    options.pool = pool;
    options.config_directory = config_dir.empty() ? pool.parent_path() : config_dir;
    const fs::path options_config_dir = options.config_directory;
    std::unique_ptr<viz::Engine> engine;
    try {
        engine = std::make_unique<viz::Engine>(std::move(options));
    } catch (const std::exception& e) {
        std::cerr << "engine: " << e.what() << "\n";
        return 1;
    }
    artist::EngineBackend backend(*engine, verbose);
    artist::Everest everest(backend);
    everest.process_window = ProcessWindow;
    everest.remove_window_border = RemoveBorder;
    host.everest = &everest;
    host.backend = &backend;

    Tcl_FindExecutable(argv[0]);
    Tcl_Interp* interp = Tcl_CreateInterp();
    host.interp = interp;
    if (Tcl_Init(interp) != TCL_OK) {
        std::cerr << "Tcl_Init: " << Tcl_GetStringResult(interp) << "\n";
        return 1;
    }
    if (Tk_Init(interp) != TCL_OK) {
        std::cerr << "Tk_Init: " << Tcl_GetStringResult(interp) << "\n";
        return 1;
    }
    Tcl_CreateCommand(interp, "everest", EverestCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "send_everest_icon_request", SendIconCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "check_everest_icon_queue", CheckIconCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "find_photo", FindPhotoCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "update_color_selector", UpdateColorSelectorCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "artist_input", ArtistInputCmd, nullptr, nullptr);
    InstallPressCounters();  // this is the Tk thread: its hooks see the real presses the UI receives
    Tcl_CreateCommand(interp, "artist_frame", ArtistFrameCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "artist_trace_flush", ArtistTraceFlushCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "artist_editor_event", ArtistEditorEventCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "artist_work_area", ArtistWorkAreaCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "artist_clamp", ArtistClampCmd, nullptr, nullptr);
    Tcl_CreateCommand(interp, "artist_window_rect", ArtistWindowRectCmd, nullptr, nullptr);
    Tcl_CreateObjCommand(interp, "artist_theme", ArtistThemeCmd, nullptr, nullptr);

    const auto lib = (prefix / "lib").generic_string();
    Tcl_SetVar(interp, "auto_path", lib.c_str(), TCL_GLOBAL_ONLY | TCL_LIST_ELEMENT | TCL_APPEND_VALUE);
    if (Tcl_Eval(interp, prologue_packages) != TCL_OK) {
        std::cerr << "packages: " << Tcl_GetStringResult(interp) << "\n" << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
        return 1;
    }
    if (!compat.empty()) {
        const std::string load = "source {" + compat.generic_string() + "}";
        if (Tcl_Eval(interp, load.c_str()) != TCL_OK)
            std::cerr << "[artist] compat layer: " << Tcl_GetStringResult(interp) << "\n" << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
    }
    if (Tcl_Eval(interp, prologue) != TCL_OK) {
        std::cerr << "prologue: " << Tcl_GetStringResult(interp) << "\n" << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
        return 1;
    }
    if (!compat.empty()) {
        const std::string load = "source {" + (compat.parent_path() / "stubs.tcl").generic_string() + "}";
        if (Tcl_Eval(interp, load.c_str()) != TCL_OK)
            std::cerr << "[artist] stubs: " << Tcl_GetStringResult(interp) << "\n" << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
        // UI themes (docs/ARTIST_THEMES.md): the option database and the colour remap are in place before startup.itk adds its options and builds its widgets.
        // Viz Classic (the default) changes nothing; the setting lives beside the configuration (<config-dir>/videlicet-artist-ui.cfg), --theme overrides it.
        Tcl_SetVar(interp, "::artist_theme_request", theme.c_str(), TCL_GLOBAL_ONLY);
        Tcl_SetVar(interp, "::artist_config_dir", fs::absolute(options_config_dir).generic_string().c_str(), TCL_GLOBAL_ONLY);
        const std::string themes = "source {" + (compat.parent_path() / "themes.tcl").generic_string() + "}";
        if (Tcl_Eval(interp, themes.c_str()) != TCL_OK)
            std::cerr << "[artist] themes: " << Tcl_GetStringResult(interp) << "\n" << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
    }
    if (exit_after_ms > 0) {
        watchdog_handler = Tcl_AsyncCreate(WatchdogProc, nullptr);
        std::thread([exit_after_ms] {
            std::this_thread::sleep_for(std::chrono::milliseconds(exit_after_ms));
            watchdog_fired = true;
            Tcl_AsyncMark(watchdog_handler);
        }).detach();
    }
    Tcl_CreateTimerHandler(8, TimerTick, nullptr);

    std::cerr << "[artist] sourcing " << (viz_path / "main" / "startup.itk").generic_string() << "\n";
    const std::string startup = "source {" + (viz_path / "main" / "startup.itk").generic_string() + "}";
    if (Tcl_Eval(interp, startup.c_str()) != TCL_OK) {
        std::cerr << "[artist] startup.itk stopped: " << Tcl_GetStringResult(interp) << "\n"
                  << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
        if (extra.empty()) {
            if (exit_after_ms <= 0) Tk_MainLoop();  // leave the window up for a look
            return 3;
        }
    } else {
        std::cerr << "[artist] startup.itk finished\n";
    }
    if (Tcl_Eval(interp, "if {[llength [info commands ::artist_theme::after_startup]]} {::artist_theme::after_startup}") != TCL_OK)
        std::cerr << "[artist] themes: " << Tcl_GetStringResult(interp) << "\n";
    if (!extra.empty() && Tcl_Eval(interp, extra.c_str()) != TCL_OK)
        std::cerr << "[artist] --eval: " << Tcl_GetStringResult(interp) << "\n" << Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY) << "\n";
    Tk_MainLoop();
    return 0;
}

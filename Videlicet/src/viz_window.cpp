#include "viz_window.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdlib>
#include <stdexcept>
#include <vector>

namespace videlicet::viz {
namespace {
LRESULT CALLBACK window_procedure(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
    if(message==WM_CLOSE) {DestroyWindow(window);return 0;}
    if(message==WM_DESTROY) {SetWindowLongPtrW(window,GWLP_USERDATA,1);return 0;}
    if(message==WM_KEYDOWN && wparam==VK_ESCAPE) {DestroyWindow(window);return 0;}
    return DefWindowProcW(window,message,wparam,lparam);
}
BOOL CALLBACK collect_monitor(HMONITOR,HDC,LPRECT rect,LPARAM data) {
    reinterpret_cast<std::vector<RECT>*>(data)->push_back(*rect);
    return TRUE;
}
}
struct LiveWindow::Impl {
    HWND window=nullptr;
    std::vector<std::uint8_t> bgra;
};
LiveWindow::LiveWindow(int monitor,unsigned width,unsigned height):impl_(std::make_unique<Impl>()) {
    const auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.style=CS_OWNDC; // The output context keeps this window's DC across frames.
    wc.lpfnWndProc=window_procedure;wc.hInstance=instance;wc.lpszClassName=L"VidelicetProgramOutput";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    RegisterClassW(&wc); // A second registration in-process is harmless.
    RECT rect{100,100,100+LONG(width),100+LONG(height)};
    DWORD style=WS_POPUP|WS_VISIBLE;
    if(monitor>=0) {
        std::vector<RECT> monitors;
        EnumDisplayMonitors(nullptr,nullptr,collect_monitor,reinterpret_cast<LPARAM>(&monitors));
        if(monitor>=int(monitors.size())) throw std::invalid_argument("--window monitor index out of range ("+std::to_string(monitors.size())+" monitors)");
        rect=monitors[std::size_t(monitor)];
    } else style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_VISIBLE;
    // VIDELICET_WINDOW_HIDDEN=1: the same window and the same per-field work, never shown (measurements on a shared desktop).
    if(const char* hidden=std::getenv("VIDELICET_WINDOW_HIDDEN"); hidden && *hidden=='1') style&=~DWORD(WS_VISIBLE);
    if(!(style&WS_POPUP)) AdjustWindowRect(&rect,style,FALSE);
    impl_->window=CreateWindowExW(monitor>=0?WS_EX_TOPMOST:0,wc.lpszClassName,L"Videlicet program output",style,
                                  rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
    if(!impl_->window) throw std::runtime_error("cannot create the program output window");
}
LiveWindow::~LiveWindow() {if(impl_->window && IsWindow(impl_->window)) DestroyWindow(impl_->window);}
void* LiveWindow::handle() const {return impl_->window;}
bool LiveWindow::pump() {
    MSG message;
    while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {TranslateMessage(&message);DispatchMessageW(&message);}
    return impl_->window && IsWindow(impl_->window) && GetWindowLongPtrW(impl_->window,GWLP_USERDATA)==0;
}
void LiveWindow::present(const render::Image& image) {
    if(!image.width || !image.height || image.rgba.size()!=std::size_t(image.width)*image.height*4) return;
    auto& bgra=impl_->bgra;bgra.resize(image.rgba.size());
    for(std::size_t i=0;i<bgra.size();i+=4) {
        bgra[i]=image.rgba[i+2];bgra[i+1]=image.rgba[i+1];bgra[i+2]=image.rgba[i];bgra[i+3]=255;
    }
    BITMAPINFO info{};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=LONG(image.width);
    info.bmiHeader.biHeight=-LONG(image.height); // top-down rows
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    RECT client{};GetClientRect(impl_->window,&client);
    const auto dc=GetDC(impl_->window);
    SetStretchBltMode(dc,HALFTONE);
    StretchDIBits(dc,0,0,client.right,client.bottom,0,0,int(image.width),int(image.height),
                  bgra.data(),&info,DIB_RGB_COLORS,SRCCOPY);
    ReleaseDC(impl_->window,dc);
}
}

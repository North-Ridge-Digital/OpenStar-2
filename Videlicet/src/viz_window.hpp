#pragma once
#include "videlicet/render.hpp"
#include <memory>

namespace videlicet::viz {
// Borderless live program-output window for `serve --window`. The program
// frame is blitted from the render context straight into this window's back
// buffer (Engine::present); the GDI present() below is only the fallback when
// the window cannot take the context's pixel format. A capture target for
// on-air output until video-board output exists; not a Viz output device model.
class LiveWindow {
public:
    // monitor < 0: a plain 720x480-sized window; otherwise fullscreen on that
    // monitor index (EnumDisplayMonitors order).
    LiveWindow(int monitor,unsigned width,unsigned height);
    ~LiveWindow();
    LiveWindow(const LiveWindow&)=delete;
    LiveWindow& operator=(const LiveWindow&)=delete;
    // Pumps window messages; false once the window has been closed.
    bool pump();
    void present(const render::Image& image);
    void* handle() const; // HWND
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}

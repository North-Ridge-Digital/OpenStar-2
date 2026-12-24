// Field-clock probe: how evenly can this machine wake a 59.94 Hz loop?
// usage: timer_probe <mode> [timeBeginPeriod 0|1]; mode 0 Sleep, 1 high-resolution
// waitable timer, 2 busy spin. Prints the interval distribution per 150 fields.
#include <windows.h>
#include <timeapi.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char** argv) {
    const int mode = argc > 1 ? std::atoi(argv[1]) : 0;
    if (argc > 2 && std::atoi(argv[2])) timeBeginPeriod(1);
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 0x2, TIMER_ALL_ACCESS);
    auto next = std::chrono::steady_clock::now();
    auto last = next;
    std::vector<double> dts;
    for (int i = 0; i < 900; ++i) {
        next += std::chrono::microseconds(16683);
        const auto now = std::chrono::steady_clock::now();
        if (mode == 0) {
            if (next > now) Sleep(DWORD(std::chrono::duration_cast<std::chrono::milliseconds>(next - now).count()));
        } else if (mode == 1) {
            const auto d = next - now;
            if (d.count() > 0) {
                LARGE_INTEGER due;
                due.QuadPart = -(std::chrono::duration_cast<std::chrono::nanoseconds>(d).count() / 100);
                SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
                WaitForSingleObject(timer, INFINITE);
            }
        } else {
            while (std::chrono::steady_clock::now() < next) {}
        }
        const auto n2 = std::chrono::steady_clock::now();
        dts.push_back(std::chrono::duration<double, std::milli>(n2 - last).count());
        last = n2;
        if ((i + 1) % 150 == 0) {
            std::vector<double> s(dts.end() - 150, dts.end());
            std::sort(s.begin(), s.end());
            std::printf("%d p10 %.1f p50 %.1f p90 %.1f max %.1f\n", i + 1, s[15], s[75], s[135], s[149]);
        }
    }
}

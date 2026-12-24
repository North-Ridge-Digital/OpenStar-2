#include "engine_backend.hpp"

#include <iostream>
#include <utility>

namespace videlicet::artist {
namespace {
std::string icon_name(const std::string& request) {
    const auto space = request.find(' ');
    return space == std::string::npos ? request : request.substr(0, space);
}
}  // namespace

void EngineBackend::put_command(std::string command) {
    if (verbose_) std::cerr << "[artist] < " << command << "\n";
    engine_.queue_gui(std::move(command));
}

int EngineBackend::pump(int max_fields) {
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1001.0 / 60000.0));
    if (next_field_ == Clock::time_point{}) next_field_ = now;
    int ran = 0;
    while (next_field_ <= now && ran < max_fields) {
        const auto wall = std::chrono::system_clock::now();
        const auto accurate = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(wall.time_since_epoch()).count());
        engine_.field(viz::wall_timecode(wall, false), accurate);
        ++fields_;
        next_field_ += period;
        ++ran;
        for (auto& message : engine_.take_gui_messages()) {
            if (verbose_) std::cerr << "[artist] > " << message << "\n";
            messages_.push_back(std::move(message));
        }
        engine_.take_replies();     // nobody is connected to the ext_queue
        engine_.take_datagrams();
        for (const auto& line : engine_.take_log()) std::cerr << "[videlicet] " << line << "\n";
    }
    // a long stall (a scene load) delays the next field, no burst catch-up
    if (now - next_field_ > std::chrono::milliseconds(100)) next_field_ = now;
    return ran;
}

int EngineBackend::ms_until_next_field() const {
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    if (next_field_ == Clock::time_point{} || next_field_ <= now) return 1;
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(next_field_ - now).count();
    // round up: the timer must not fire before the field is due
    const auto exact = std::chrono::duration<double, std::milli>(next_field_ - now).count();
    const int delay = static_cast<int>(ms) + (static_cast<double>(ms) < exact ? 1 : 0);
    return delay < 1 ? 1 : delay;
}

std::vector<std::string> EngineBackend::poll_messages() {
    pump();
    return std::exchange(messages_, {});
}

// Process_Icon 0054F5E0: the icon of a database object is the `.icon` file next to its pool file (Pool::get_icon_for_location 006123D0, ICON::Load 005CC380), sent as the object name
// and the RGB image. What the engine would render for the request (an object loaded and not saved, the renderer, built in objects: PICTURE / create_icon) is not reconstructed: those
// requests are answered as an object without icon (width and height 0), which the script treats as `ERROR <name>` and leaves its placeholder image.
void EngineBackend::put_icon_request(std::string request) {
    IconReply reply;
    reply.name = icon_name(request);
    if (const auto icon = engine_.icon_for_request(request)) {
        reply.width = icon->width;
        reply.height = icon->height;
        reply.rgb = icon->rgb;
    }
    icons_.push_back(std::move(reply));
}

std::vector<IconReply> EngineBackend::poll_icons() { return std::exchange(icons_, {}); }

}  // namespace videlicet::artist

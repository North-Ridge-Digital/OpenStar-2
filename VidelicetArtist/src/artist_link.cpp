#include "videlicet/artist_link.hpp"

#include <cstdlib>


namespace videlicet::artist {
namespace {
constexpr int tcl_ok = 0, tcl_error = 1;
TclResult usage(const char* text) { return {tcl_error, text}; }
}  // namespace

// sub_1002C370 (tix4180.dll 1002C370).
TclResult Everest::everest(const std::vector<std::string>& argv) {
    const auto argc = argv.size();
    if (argc == 1) return usage("Usage: everest [open put get] ?parameters?");
    if (argc < 2) return {tcl_ok, ""};
    const auto& sub = argv[1];
    if (sub == "put") {
        if (argc != 3) return usage("Usage: everest [put get] ?parameters?");
        // The DLL sends strlen+1 bytes (the NUL terminates the command) and answers the empty string; before `open` the socket
        // is invalid, the send fails and the command only prints its error (result stays empty).
        if (opened_) backend_.put_command(argv[2]);
        return {tcl_ok, ""};
    }
    if (sub == "get") {
        // select() with a zero timeout: nothing readable gives ""; else one NUL terminated message per call, the rest stays buffered.
        if (inbox_front_ >= inbox_.size()) {
            inbox_.clear();
            inbox_front_ = 0;
            if (opened_) inbox_ = backend_.poll_messages();
        }
        if (inbox_front_ < inbox_.size()) return {tcl_ok, inbox_[inbox_front_++]};
        return {tcl_ok, ""};
    }
    if (sub == "open") {
        opened_ = backend_.connect();
        return opened_ ? TclResult{tcl_ok, ""} : TclResult{tcl_error, ""};
    }
    if (sub == "process") {
        if (argc != 3) return usage("Usage: everest process ?windowid?");
        const auto handle = static_cast<std::uintptr_t>(std::strtoull(argv[2].c_str(), nullptr, 10));  // atoi
        if (handle == 0) return {tcl_error, "Invalid Window Handle"};
        if (process_window) process_window(handle);
        return {tcl_ok, ""};
    }
    if (sub == "RemoveWindowBorder") {
        if (argc != 3) return usage("Usage: everest RemoveWindowBorder ?windowid?");
        const auto handle = static_cast<std::uintptr_t>(std::strtoull(argv[2].c_str(), nullptr, 16));  // strtol(.., 16)
        if (handle == 0) return {tcl_error, "Invalid Window Handle"};
        if (remove_window_border) remove_window_border(handle);
        return {tcl_ok, ""};
    }
    return usage("Usage: everest [put get] ?parameters?");
}

// sub_1002CA60 (tix4180.dll 1002CA60): the request text is "name" or "name width height".
TclResult Everest::send_icon_request(const std::vector<std::string>& argv) {
    std::string text;
    if (argv.size() == 2) text = argv[1];
    else if (argv.size() == 4) text = argv[1] + " " + argv[2] + " " + argv[3];
    else return usage("Usage: get_everest_icon objectname [width height]");
    if (opened_) backend_.put_icon_request(std::move(text));
    return {tcl_ok, ""};
}

// sub_1002CB60 (tix4180.dll 1002CB60): the DLL reads the name of an icon, then for a real icon 4 header bytes (width and height,
// big endian 16 bit each) and the RGB bytes; a zero width or height is answered to the script as `ERROR <name>`.
IconResult Everest::check_icon_queue() {
    auto& pending = icons_;
    if (opened_)
        for (auto& icon : backend_.poll_icons()) pending.push_back(std::move(icon));
    IconResult result;
    if (pending.empty() || !opened_) return result;
    auto icon = std::move(pending.front());
    pending.pop_front();
    result.name = icon.name;
    if (icon.width == 0 || icon.height == 0) {
        result.kind = IconResult::Kind::error;
    } else {
        result.kind = IconResult::Kind::image;
        result.image = std::move(icon);
    }
    return result;
}

}  // namespace videlicet::artist

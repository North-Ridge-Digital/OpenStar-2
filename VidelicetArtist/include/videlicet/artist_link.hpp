#pragma once
// The Tcl commands the Viz Artist UI gets from `tix4180.dll` (Everest_Init 1002B5F0), without Tcl: argument parsing, usage errors and the
// message queues, so the logic is unit-testable in the normal build. The Tcl glue (src/artist/host.cpp) only converts argv/results.
// Evidence: tix4180.dll decompile (docs/ARTIST_TCL_HOST.md): `everest` sub_1002C370, `send_everest_icon_request` sub_1002CA60,
// `check_everest_icon_queue` sub_1002CB60. The DLL speaks over two TCP connections to viz.exe (command port 6999, icon port 6998; both
// `TcpQueue`s of Communication::Init 0054C230); here the Backend is whatever stands in for viz.exe.
#include <cstdint>
#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::artist {

// One reply on the icon channel (Communication::send_icon_cb 0054D040/0054D240): the object location, and an RGB image or none.
struct IconReply {
    std::string name;
    int width = 0, height = 0;           // 0 x 0: the object has no icon (answered to the GUI as `ERROR <name>`)
    std::vector<unsigned char> rgb;      // width * height * 3
};

// What stands behind the two sockets.
class Backend {
public:
    virtual ~Backend() = default;
    virtual bool connect() = 0;                                      // `everest open`
    virtual void put_command(std::string command) = 0;               // `everest put`: one command, without its NUL
    virtual std::vector<std::string> poll_messages() = 0;            // runs the engine as far as real time allows; replies without NULs
    virtual void put_icon_request(std::string request) = 0;          // `send_everest_icon_request`
    virtual std::vector<IconReply> poll_icons() = 0;
};

struct TclResult {
    int code = 0;        // TCL_OK 0, TCL_ERROR 1 (the decompiled commands return exactly these)
    std::string text;    // interp->result
};

// What `check_everest_icon_queue` produced.
struct IconResult {
    enum class Kind { none, image, error } kind = Kind::none;
    std::string name;
    IconReply image;     // Kind::image
};

class Everest {
public:
    explicit Everest(Backend& backend) : backend_(backend) {}
    // Window operations of `everest process|RemoveWindowBorder <handle>` are platform code.
    std::function<void(std::uintptr_t)> process_window;
    std::function<void(std::uintptr_t)> remove_window_border;

    // argv[0] is "everest".
    TclResult everest(const std::vector<std::string>& argv);
    // argv[0] is "send_everest_icon_request": `name` or `name width height`.
    TclResult send_icon_request(const std::vector<std::string>& argv);
    IconResult check_icon_queue();
    bool opened() const { return opened_; }

private:
    Backend& backend_;
    bool opened_ = false;
    std::vector<std::string> inbox_;  // messages read from the backend, handed out one per `everest get`
    std::size_t inbox_front_ = 0;
    std::deque<IconReply> icons_;     // icon replies read from the backend, handed out one per `check_everest_icon_queue`
};

}  // namespace videlicet::artist

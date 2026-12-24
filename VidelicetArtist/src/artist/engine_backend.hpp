#pragma once
#include "videlicet/artist_link.hpp"
#include "videlicet/viz_engine.hpp"

#include <chrono>
#include <string>
#include <vector>

namespace videlicet::artist {

// viz.exe for the Artist UI: the in-process engine behind the two sockets. The engine runs one field (59.94 Hz) per elapsed field period
// whenever the UI polls (`everest get` spins in `write_and_wait`, so replies come at the engine's real pace) and from a Tcl timer while
// the UI is idle.
class EngineBackend : public Backend {
public:
    explicit EngineBackend(viz::Engine& engine, bool verbose = false) : engine_(engine), verbose_(verbose) {}
    bool connect() override { return true; }
    void put_command(std::string command) override;
    std::vector<std::string> poll_messages() override;
    void put_icon_request(std::string request) override;
    std::vector<IconReply> poll_icons() override;
    // Runs the fields that are due (at most `max_fields`); returns the number run.
    int pump(int max_fields = 4);
    // Fields the engine has run through this backend (pump is called by the Tcl timer and by every poll): the frame slots of the editors' windows are every
    // second field (29.97 fps at the 59.94 fields/s of 1080P_2997).
    unsigned long long fields_executed() const { return fields_; }
    // Milliseconds (rounded up, at least 1) until the field after those pump() ran is due.
    int ms_until_next_field() const;
    bool exit_requested() const { return engine_.exit_requested(); }
    std::vector<viz::Engine::EditorFrame> redraw_editors() { return engine_.redraw_editors(); }
    bool editor_input(std::uintptr_t window, const viewport::Event& event) { return engine_.editor_input(window, event); }

private:
    viz::Engine& engine_;
    bool verbose_;
    unsigned long long fields_ = 0;
    std::chrono::steady_clock::time_point next_field_{};
    std::vector<std::string> messages_;
    std::vector<IconReply> icons_;
};

}  // namespace videlicet::artist

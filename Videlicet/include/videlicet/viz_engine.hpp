#pragma once
#include "videlicet/editor_graphics.hpp"
#include "videlicet/render.hpp"
#include "videlicet/viewport.hpp"
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <utility>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Viz command dispatcher and engine state for `videlicet serve`.
// Evidence and the supported/pending inventory: docs/VIZ_COMMAND_PROTOCOL.md.
namespace videlicet::viz {

// The windows of the editors (Editor::Open_Editor_Window 005AA910): viz.exe creates a native child window of the UI's frame (OCS_open style
// 0x50000000 = WS_CHILD | WS_VISIBLE, parent = the window id the UI sends). The engine has no windowing code of its own, so the embedding application
// provides these. Without them WINDOW_OPEN_ON_PARENT answers "visual not possible", the engine's own error text.
struct EditorWindowHost {
    std::function<std::uintptr_t(std::uintptr_t parent,int width,int height)> open;
    std::function<void(std::uintptr_t window,int width,int height)> resize;
    std::function<void(std::uintptr_t window,bool show)> show;
    std::function<void(std::uintptr_t window)> close;
    // OCS::IsVisible (SCENE_EDITOR::update 006489B0 draws nothing for a window that is not visible): empty = always drawn.
    std::function<bool(std::uintptr_t window)> visible;
};

struct EngineOptions {
    EditorWindowHost editor_windows;
    // The editor's drawing (icons, object editor windows, overlays): VidelicetArtist provides it (videlicet/editor_graphics.hpp). Empty: those pieces are not drawn.
    EditorGraphics editor_graphics;
    // The plugin registrations (tests/recon/plugin_catalog_build.py output; docs/ARTIST_SCENE_OPEN.md): `BUILT_IN*<kind>*<plugin>*PARAMETER GET`, the plugin lists of
    // `GET_BUILT_IN` and the plugin schemas of the scene editing sessions come from it. Empty: the lists fall back to the corpus census, PARAMETER GET is not reconstructed.
    std::filesystem::path plugin_catalog;
    // Where the scene editor may write scenes (SCENE SAVE / SAVE_AS). Empty: saving is refused. Never inside `pool` or `config_directory`: the pools of a unit
    // are read only to this project.
    std::filesystem::path save_root;
    std::filesystem::path pool;              // <viz>\data (scene/, image/, ...).
    // A pool the RenderController drives (a scratch copy, never a unit's own data folder): `SCENE*<folder>/_runtime/<name> DELETE` from a TCP client removes the
    // runtime copy's files as Pool::Delete 0060F530 does (VizConnection.ClearAllScenes). Off: the command answers not reconstructed. Nothing else of the pool is written.
    bool delete_runtime_scenes=false;
    std::filesystem::path config_directory;  // VIZ.cfg and DataPool *.dp; default: pool parent.
    // Where `MAIN*CONFIGURATION SAVE` writes the configuration (the whole VIZ.cfg the engine's CONFIGURATION_DATA::Save would write). Empty: <save root>\config\VIZ.cfg, and
    // without a save root the command is refused. Never inside config_directory or the pool: the unit's VIZ.cfg is read only to this project.
    std::filesystem::path config_save_path;
    // DataPool type definitions (*.dp) instead of config_directory's, for scenes
    // authored against a different schema generation than the pool's install.
    std::filesystem::path datapool_config_directory;
    std::optional<render::VideoConfiguration> video;
    // The largest render area the editors' windows may have (the work area of the monitor, scaled by the host). The GUI sizes the render area of the scene editor to
    // `MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET`, which is the output size (1920 x 1080 for the 1080P systems) and does not fit a small monitor: with a limit the answer is a
    // preview of the same aspect that fits into it. Not set: the output size, as the engine answers.
    std::optional<std::pair<int,int>> editor_size_limit;
    // gp_SYSTEM->lpOrigDevMode: the desktop mode FULLSCREEN and the USER_DEFINED position styles read (Set_Output 005661C0). Not set: the host's
    // current primary display mode (System::System 00665E30 calls EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS)); unknown keeps those answers pending.
    std::optional<std::pair<int,int>> desktop_size;
    // The engine's step rate (Hz). Not set: 1 / VID_refresh_rate of config_directory's VIZ.cfg (Set_Output 005661C0 of its output_system:
    // 29.97 on the SD, i2HD and i2xD units, whose TSii VideoOutStar counts VITC frames; docs/ENGINE_FIELD_RATE.md), else 59.94.
    std::optional<double> field_rate;
    // The retrace counter (System::Get_Vertical_Retrace_Counter 664B20) that director time and V<n> timed commands follow.
    // false (offline, tests, program_host): +1 per field() call, deterministic. true (serve, on air): the counter is field()'s
    // timecode frame count, as VideoOutStar::WaitForNextField 725B10 sets it from the TSii board's VITC (frame + 30 * seconds),
    // so a slow field makes it jump by more than one and director time keeps the wall clock's pace (docs/ENGINE_FIELD_RATE.md).
    bool retrace_from_timecode=false;
    unsigned datapool_device=7;              // The i2 client addresses DataPool as DEVICE*7.
    unsigned audio_device=4;                 // VIZ.cfg SECTION DEVICE name4: I2AudioControl.
    // Mixed program audio, 48 kHz interleaved stereo, delivered once per field.
    std::function<void(const float* interleaved,std::size_t frames)> audio_sink;
    // Deployment path mapping for clip files (e.g. the i2's
    // "C:\Program Files\vizrt\viz\data" onto a local pool). Not engine behavior;
    // a clip path starting with `from` (case-insensitive, either slash) is
    // rewritten to start with `to`. Empty: paths are opened as given.
    std::vector<std::pair<std::string,std::filesystem::path>> path_aliases;
    // Optional stand-in for the STAR live input, ducked by I2AudioControl.
    std::filesystem::path audio_input;
    std::vector<std::filesystem::path> map_directories; // Where CWMClient CMR basemaps are looked up by name.
    // `MAIN*HARDWARE*GRAPHICS GET` answers System::graphics_name (glGetString(GL_RENDERER) in the engine; the Artist UI shows it).
    std::string graphics_name="Videlicet";
    // Wall clock the scenes' System_time plugins read. Empty: the system clock.
    // Offline program rendering supplies its virtual clock here.
    std::function<std::chrono::system_clock::time_point()> wall_clock;
    // An action key in TASK mode (AN_KEY_ACTION::execute 448060, mode 1) does not go to the interpreter: each of its
    // commands is handed to the C runtime's system() in a thread of its own (threadRunCommand 447CA0, _beginthread), i.e. it
    // runs an operating system command line. The engine hands the trimmed text to this runner and does not wait. Empty
    // (the default): the command is not run and the log says so; a host that wants the original behaviour supplies a
    // runner (see run_task_action), knowing that a scene's action keys then run shell commands.
    std::function<void(const std::string& command)> task_runner;
};

// threadRunCommand 447CA0 after system() answered -1: the error_cb text. "Could not execute ACTION <command>", which the
// errno texts (2, 7, 8, 12) then replace (OTC_String::operator=, not +=), as compiled.
std::string task_action_error(const std::string& command,int error_number);
// What threadRunCommand does, for a host's task_runner: system(command) on a detached thread; on -1 `report` receives
// task_action_error (called on that thread). An empty command runs nothing (the strlen > 0 test).
void run_task_action(const std::string& command,std::function<void(const std::string&)> report);

struct Datagram {std::string host;std::uint16_t port=0;std::string payload;}; // payload includes its NUL.
struct Reply {std::uint64_t connection=0;std::string payload;};              // payload includes its NUL.

class Engine {
public:
    explicit Engine(EngineOptions options);
    ~Engine();
    Engine(const Engine&)=delete;
    Engine& operator=(const Engine&)=delete;

    // TcpQueue::AddCommandToQueue: one complete NUL-free command from a connection.
    void queue(std::uint64_t connection,std::string command,std::uint32_t client_address=0x0100007Fu);
    // Communication::Check_Command 554F30: at most one timed command, otherwise one
    // queued TCP command; then background loads, director clocks and feedback.
    void field(std::uint32_t timecode_frames,std::uint64_t accurate_time_ms);
    // The rate field() is meant to be called at (Hz): EngineOptions::field_rate, else 1 / VID_refresh_rate of the unit's VIZ.cfg
    // (docs/ENGINE_FIELD_RATE.md). Every field advances the director clocks by one period of this rate.
    double field_rate() const;
    // The GUI's own command queue (Communication::command_queue, TCP port 6999 in viz.exe): the Viz Artist UI process sends its
    // commands here (`everest put`). Read once per field after the ext_queue (Check_Command 554F30 LABEL_49), no control-mode gate;
    // answers ("<n> <text>") come back from take_gui_messages() without their NUL.
    void queue_gui(std::string command);
    std::vector<std::string> take_gui_messages();
    std::vector<Reply> take_replies();
    std::vector<Datagram> take_datagrams();
    std::vector<std::string> take_log();
    // Synchronous gated execution for tests: reply text without the NUL, or nullopt.
    std::optional<std::string> execute(std::string_view command,std::uint32_t timecode_frames=0,
                                       std::uint32_t client_address=0x0100007Fu);
    // Runs every due background load immediately (tests; the serve loop uses field()).
    void complete_background_loads();
    // RENDERER SNAPSHOT: occupied layers drawn back to front into one
    // framebuffer (RENDER_EDITOR::do_redraw 62A8A0), then read back.
    render::Image snapshot(unsigned width,unsigned height);
    // The program frame read into a TSii frame slot (render::ProgramOutput::read_slot_order): top-down RGBA as stock leaves it there, key in alpha.
    void read_program_slot(unsigned width,unsigned height,std::uint8_t* destination);
    // The same program frame blitted to a window (an HWND), no readback.
    // False if that window cannot take the render context's pixel format.
    bool present(void* window,unsigned width,unsigned height);
    // The editors' render windows: for every editor window whose scene changed since its last frame, the scene drawn at the window size (the engine's offscreen
    // renderer; the embedding application blits the pixels, docs/ARTIST_SCENE_OPEN.md). Empty when nothing changed.
    struct EditorFrame {std::uintptr_t window=0;int editor=0;render::Image image;};
    std::vector<EditorFrame> redraw_editors();
    // A mouse or key event of an editor's render window (OCS::WindowProc 006C3160 -> SCENE_EDITOR::OnXButtonDown / OnMouseMove / OnXButtonUp / OnKeyUp), docs/ARTIST_VIEWPORT.md. True when the
    // event was handled. The messages the editor sends to the GUI (EDIT_CONTAINER, TRANSFORMATION ...) come out of take_gui_messages().
    bool editor_input(std::uintptr_t window,const viewport::Event& event);
    // Test and tooling access to the document of a scene open in an editor (the A2 editing session behind it): the payload bytes of the scene as the
    // writer produces them now, empty when the scene is not being edited.
    std::vector<std::uint8_t> edited_scene_payload(const std::string& scene_location) const;
    // The icon channel (Communication::Process_Icon 0054F5E0 -> Pool::get_icon_for_location 006123D0): the request is "<POOL>*<location> [width height]". For an object of the
    // SCENE, GEOM, MATERIAL, IMAGE and FONT pools that is in the database the answer is the `.icon` file next to the pool file (ICON::Load 005CC380), read only: what the editor
    // saved below the save root first, then the pool. Icons of objects that are loaded and not saved (PICTURE / create_icon renders them), of the renderer and of built in objects are
    // not reconstructed: nullopt (the UI shows its placeholder).
    struct IconImage {int width=0,height=0;std::vector<std::uint8_t> rgb;};
    std::optional<IconImage> icon_for_request(const std::string& request) const;
    // Diagnostics for `serve --window` profiling: time spent in the phases of the
    // last program frame (summed over layers) and the on-air scene names by layer.
    struct FrameProfile {double system_ms=0,temo_ms=0,render_ms=0,present_ms=0;};
    const FrameProfile& last_frame_profile() const;
    std::string on_air_summary() const;
    bool exit_requested() const;
    std::uint32_t field_counter() const;  // the retrace counter (see EngineOptions::retrace_from_timecode)
    // I2AudioControl input level (percent) after the last field.
    float input_level() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

struct ServerOptions {
    std::uint16_t port=6100;   // TcpQueue::Open default.
    // CommandFeedBack::ReOpenPort 00546340: the feedback datagrams leave from a CVSocket bound to UDP 17476 (0x4444), on all
    // interfaces (127.0.0.1 with bind_localhost). 0 = an unbound socket (ephemeral source port).
    std::uint16_t feedback_port=17476;
    bool local_timecode=false; // Timecode clock from local time instead of UTC.
    // The field timecode (and on-air retrace counter): the TSii's 29.97 drop-frame VITC as the pipeline simulates it
    // (vitc_from_time_of_day, then vitc_retrace_counter, as WaitForNextField 725B10). --wall-timecode: the i2 client's own
    // wall-clock label instead (DateTimeFrames, non-drop), for replays that emulate a controller without the TSii board.
    bool drop_frame_vitc=true;
    // --tsii: the IntelliStar's TSii output (docs/TSII_OUTPUT.md). The program frame of every field goes to I2jPipeline
    // through libtsii-jr's Blender, the field clock is Blender::getFrame and the counter the slot's VITC
    // (VideoOutStar::WaitForNextField 00725B10). Blocks at start until the pipeline is up, as viz.exe does.
    bool tsii=false;
    bool bind_localhost=false; // Listen on 127.0.0.1 only (default: all interfaces, like the engine).
    bool verbose=false;        // Log every command and reply.
    // Live program-output window (--window [monitor]): -1 windowed, >=0 fullscreen
    // on that monitor. Frames render only when time remains before the next
    // field boundary; the rest are counted as dropped, never delaying fields.
    std::optional<int> window_monitor;
    unsigned window_width=720,window_height=480;
};
// Blocking TCP/UDP loop (Winsock). Returns when MAIN EXIT is received.
int run_server(EngineOptions engine,ServerOptions server);
// CVizApp::m_bIsRunning = false: run_server's loop ends after the current field and it returns 0 (any thread may call it).
void request_server_stop();
// The viz.exe front's console control handler, CVizApp::_consoleCtrlHandler 006E50B0 (installed by CVizApp::Initialize 006E5800 on the console it allocates):
// Ctrl+C, Ctrl+Break and close ask "Do you want to quit viz|engine?" and swallow the event (Yes ends the loop); logoff and shutdown end the loop.
void install_console_ctrl_handler();
// Wall-clock timecode as the i2 client labels frames: HH:mm:ss plus
// (uint)(ms*29.97/1000+0.5) (TWC.Util DateTimeFrames), on a 30-count base.
std::uint32_t wall_timecode(std::chrono::system_clock::time_point now,bool local);
// The VITC count of that moment (vitc_from_time_of_day + vitc_retrace_counter).
std::uint32_t vitc_timecode(std::chrono::system_clock::time_point now,bool local);

} // namespace videlicet::viz

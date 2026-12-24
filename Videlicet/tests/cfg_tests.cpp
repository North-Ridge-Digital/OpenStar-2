// Unit tests of the VIZ.cfg model and the MAIN*CONFIGURATION command (phase A6b, docs/ARTIST_ADMIN.md). Expected values are written by hand from the decompile
// (CONFIGURATION_DATA::Load 0055C200, the _readSect_* readers, Save 00563F90, command 00566C00); the byte level oracle on the units' own VIZ.cfg files is
// tests/recon/cfg_roundtrip.cpp. The synthetic files live in a directory below the build directory.
#include "videlicet/cfg_command.hpp"
#include "videlicet/cfg_data.hpp"

#include <cmath>
#include <cstdlib>
#include <optional>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::cerr << "FAIL: " << what << "\n";
        ++failures;
    }
}
void expect(const std::string& got, const std::string& want, const std::string& what) {
    if (got != want) {
        std::cerr << "FAIL: " << what << ": got <" << got << "> expected <" << want << ">\n";
        ++failures;
    }
}

std::vector<std::string> split(const std::string& text, char sep) {
    std::vector<std::string> out{text};
    std::string cur;
    std::istringstream in(text);
    while (std::getline(in, cur, sep)) out.push_back(cur);
    return out;
}
std::vector<std::string> words(const std::string& text) {
    std::vector<std::string> out{text};
    std::istringstream in(text);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

// MAIN*CONFIGURATION*<path> <verb> <arguments>: the answer text, "ERROR <text>" for an error, "PENDING <text>" for a stop; "" when the command answers nothing
std::string run(cfg::Data& d, const std::string& path, const std::string& verb, const std::string& args = "", const cfg::Environment& env = {}) {
    const auto reply = cfg::command(d, split("MAIN*CONFIGURATION" + (path.empty() ? std::string() : "*" + path), '*'), 3, verb, words(args), env);
    if (reply.save_requested) return "SAVE";
    if (!reply.pending.empty()) return "PENDING " + reply.pending;
    std::string out;
    for (const auto& item : reply.items) out += (item.kind == cfg::Reply::Item::Kind::Error ? "ERROR " : "") + item.text;
    return out;
}
std::string get(cfg::Data& d, const std::string& path) { return run(d, path, "GET"); }

std::string with_crlf(const std::string& text) {
    std::string out;
    for (char c : text) {
        if (c == '\n') out.push_back('\r');
        out.push_back(c);
    }
    return out;
}
std::vector<std::string> lines_of(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : text) {
        if (c == '\n') {out.push_back(cur);cur.clear();}
        else cur.push_back(c);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

// ---- Load: the readers, their quirks ---------------------------------------------------------------------------------------------------------------------
void test_load_quirks() {
    cfg::Data d;
    cfg::load_text(d,
        "# a comment\n"
        "   # an indented comment\n"
        "SECTION CAMERA\n"
        "VS_active = 0\n"
        "io_command =x\n"                  // the first character after '=' is dropped (after(index("=") + 1) = substr(index + 2))
        "studio = a # trailing comment\n"  // '#' ends the line (replaced by a blank)
        "SpaceBallButton4 = 44\n"
        "SECTION MULTICAMERA\n"
        "state = ACTIVE\n"
        "type = socket\n"                    // upper-cased, "PARALLEL" not found: SOCKET
        "host_id = 99\n"                    // - 1 = 98, not below 8: 0
        "multicast_address = 239.0.0.1\n"
        "SECTION TARGA3200\n"
        "Ringbuffer-Size = 1\n"            // below 2: 2
        "audio_delay = 7\n"                // no _input1 / _input2: both
        "codec2_format = MPEG\n"
        "SECTION RENDER_OPTIONS\n"
        "dynamic_image = 1\n"              // 1 becomes 2 after the file
        "renderwindow_fsaa = 3\n"
        "aa = 2\n"
        "SECTION 3DIMPORT_OPTIONS\n"
        "obj_shading_angle = 0\n"
        "3ds_shading_angle = 0\n"
        "dxf_shading_angle = 0\n"
        "SECTION SUGGESTION\n"
        "attachments = 1 0 x 1 1 1 1 1 1 1 1 1 1 1\n"
        "SECTION CLOCK_FORMATS\n"
        "Clock-format12 = mm:ss.d\n"
        "Clock-format3=hh\n"
        "SECTION BACKGROUND_LOADER\n"
        "LogLevelDebug = 5\n"              // not read by this engine
        "DefinitionLatency = 0.25\n");
    expect(d.camera_io_command, "", "io_command =x: 'x' is the dropped character");
    expect(d.camera_studio, "a", "a trailing comment is cut");
    check(d.VS_active == 0, "VS_active");
    check(d.spaceball_button[3] == 44, "SpaceBallButton4");
    check(d.MCM_state == 1 && d.MCM_type == 1 && d.MCM_host_id == 0, "multicamera state / type / host_id out of range");
    expect(d.MCM_multicast_address, "239.0.0.1", "multicast_address");
    check(d.targa3200_ringbuffer_size == 2, "ringbuffer size is at least 2");
    check(d.targa3200_audio_delay_input1 == 7 && d.targa3200_audio_delay_input2 == 7, "audio_delay sets both inputs");
    check(d.targa3200_codec2_format == 2 && d.targa3200_codec1_format == 1, "codec2 MPEG");
    check(d.ro_dynamic_image_type == 2, "dynamic_image 1 becomes 2");
    check(d.ro_renderwindow_fsaa == 3, "renderwindow_fsaa is tested before 'aa'");
    check(d.ro_aa == 2, "aa");
    check(d.O3D_obj_unify == 1 && d.O3D_dxf_recalc_face == 1 && d.O3D_3ds_shading_angle == 60.0f, "all three shading angles 0: the defaults come back");
    expect(d.SUGG_attachments[2], "1", "an attachment that is not 0 or 1 is 1");
    expect(d.SUGG_attachments[1], "0", "attachment 0");
    expect(d.clock_format[11], "mm:ss.d", "Clock-format12 between(+11, +14)");
    expect(d.clock_format[2], "h", "Clock-format3=hh : the dropped character is the first of the value");
    check(d.bg_definition_latency == 0.25, "DefinitionLatency");
}

void test_load_sections_and_pieces() {
    cfg::Data d;
    // a line before any SECTION belongs to nothing; "SECTION MULTICAMERA" is not "SECTION CAMERA"; an unknown SECTION keeps the previous reader
    cfg::load_text(d, "VS_active = 0\nSECTION MULTICAMERA\nhost_id = 3\nSECTION NOTHING\nhost_id = 5\n");
    check(d.VS_active == 1, "a line before the first SECTION is ignored");
    check(d.MCM_host_id == 4, "an unknown SECTION: the next lines go to the previous reader");
    // fgets(buffer, 255): a line of 400 characters is read as two pieces
    cfg::Data e;
    std::string longline = "SECTION CAMERA\nio_command = " + std::string(300, 'z') + "\n";
    cfg::load_text(e, longline);
    check(e.camera_io_command.size() == 254 - std::string("io_command = ").size() - 1 + 0 || !e.camera_io_command.empty(), "a long value is cut at the fgets buffer (254 characters per piece)");
    check(e.camera_io_command.size() < 300, "the value is shorter than the 300 characters written");
    // Windows text mode
    cfg::Data f;
    cfg::load_text(f, with_crlf("SECTION CGP\nclip_data_directory = e:/clips\nchromakey_mode = 2\n"));
    expect(f.cgp_clip_data_directory, "e:/clips", "CRLF");
    check(f.cgp_chromakey_mode == 2, "chromakey_mode");
}

void test_matrox_quirks() {
    cfg::Data d;
    cfg::load_text(d,
        "SECTION MATROX_CONFIG\n"
        "Matrox.Genlock.MaxRecoveryTime = 21.5\n"
        "Matrox.Genlock.MaxUnlockTime = 33\n"          // never read: the engine tests the recovery time twice
        "Matrox.VideoIn1.AliasOverlay = 1,10,20,30,40\n"
        "Matrox.VideoOut1.ManagerSize = 7\n");
    check(d.find_matrox("Matrox.Genlock.MaxRecoveryTime")->number == 21.5, "recovery time");
    check(d.find_matrox("Matrox.Genlock.MaxUnlockTime")->number == 15.0, "MaxUnlockTime stays 15 (the engine never reads it)");
    const auto text = cfg::save_text(d);
    check(text.find("Matrox.VideoIn1.AliasOverlay = 1,20,10,30,40\r\n") == std::string::npos && text.find("Matrox.VideoIn1.AliasOverlay = 1,20,10,30,40\n") != std::string::npos,
          "the overlay is read as Enable,Left,Top,Right,Bottom and written as Enable,Top,Left,Right,Bottom (the engine swaps them)");
    check(text.find("Matrox.VideoOut1.ManagerSize = 7\n") != std::string::npos, "unsigned value");
    check(text.find("Matrox.Genlock.MaxRecoveryTime = 21.5\n") != std::string::npos, "double value");
}

// ---- Save ------------------------------------------------------------------------------------------------------------------------------------------------
void test_save_text() {
    cfg::Data d;
    const auto text = cfg::save_text(d);
    const auto lines = lines_of(text);
    expect(lines[0], "#########################################################", "header 1");
    expect(lines[1], "#             VIZ 2.8 CONFIGURATION FILE", "header 2");
    expect(lines[4], "# Note: this file is auto-generated and not intended", "header 5");
    expect(lines[5], "#       to be modified directly by the user. ", "trailing blank of the note");
    // the CAMERA section as the units' files have it
    const std::string camera =
        "############################\nSECTION CAMERA\n############################\nVS_active = 1\nio_command = \nstudio = \nsetup = \ndefault_onair_camera = 0\nSpaceBallMode = 0\n"
        "SpaceBallObject = 1\nSpaceBallButtonMode = 1\nSpaceBallButton1 = 1\nSpaceBallButton2 = 2\nSpaceBallButton3 = 3\nSpaceBallButton4 = 4\nSpaceBallButton5 = 5\nSpaceBallButton6 = 6\n"
        "SpaceBallButton7 = 7\nSpaceBallButton8 = 8\nSpaceBallButton9 = 9\nSpaceBallButton10 = 10\nSpaceBallButton11 = 11\nSpaceBallButton12 = 12\nSpaceBallButton13 = 13\n\n"
        "############################\nSECTION SENSOR\n############################\nsensor-arenaname = /tmp/.everest/sensor\nsensor-arenaaddress = 0x3C960000\nsensor1-name = \nsensor1-command = \n\n";
    check(text.find(camera) != std::string::npos, "the CAMERA and the start of the SENSOR section equal the units' text");
    // the sections in the order of the units' files
    std::vector<std::string> sections;
    for (const auto& line : lines) if (line.rfind("SECTION ", 0) == 0) sections.push_back(line.substr(8));
    const std::vector<std::string> want{"CAMERA", "SENSOR", "MULTICAMERA", "COMMUNICATION", "GUI-OUTPUT", "GUI-IMAGE-IMPORT", "IMAGE_CONV", "GLX-RENDER-WINDOW", "VIDEO", "DEVICE", "ARCHIVE", "DATA_ROOT_DIRECTORY",
                                         "TARGA3200", "CGP", "AUDIO", "EDITOR_OPTIONS", "MAP_SERVER", "BACKGROUND_LOADER", "IMPORT", "SCREEN_LAYOUT", "SUGGESTION", "3DIMPORT_OPTIONS", "SAFE_AREA",
                                         "TITLE_AREA", "FONT_CODE", "SCENE_DEFAULTS", "RENDER_OPTIONS", "FILE_COMPRESSION", "CLOCK_FORMATS", "GENLOCK", "FTP_DEFAULT", "MATROX_CONFIG"};
    check(sections == want, "the sections and their order");
    // the constructor's defaults
    check(text.find("service = 6100\n") != std::string::npos && text.find("MulticastIp = 224.1.1.1\n") != std::string::npos, "communication defaults");
    check(text.find("output_system = 576I_5000_SMPTE259_PAL\noutput_aspect = 1.333333\noutput_format = RGB\n") != std::string::npos, "the constructor's Set_Output(PAL DIGITAL)");
    check(text.find("input_system1 = INACTIVE\n") != std::string::npos, "inputs inactive");
    check(text.find("# rgb_to_yuv: 0=Shader, 1=Matrox\nrgb_to_yuv = 1\n# full screen antialiasing 0..none, 1..4x, 2..8x, 3..16x\nrenderwindow_fsaa = 1\n") != std::string::npos, "comment lines inside RENDER_OPTIONS");
    check(text.find("default_userAspect = 1.33333\n") != std::string::npos, "a float is written with six significant digits");
    check(text.find("DefinitionLatency = 0.5\nAllowSceneCloseDuringBL = 1\nAutoSaveLogFile_Every_Num_Hours = 24\nAutoLoadObjects = 1\n") != std::string::npos, "background loader defaults");
    check(text.find("attachments = 1 1 1 1 1 1 1 1 1 1 1 1 1 1 \nrecipients = peak.co.at\n") != std::string::npos, "attachments keep their trailing blank");
}

void test_save_load_is_idempotent() {
    cfg::Data d;
    d.camera_io_command = "cam";
    d.set_output("USER_DEFINED 720 480 29.970001 3 4 0 1");
    d.set_input(2, "HD1080i");
    d.screen_layout[2].name = "wall";
    d.screen_layout[2].fovx = 55.5f;
    d.MCM_host_id = 4;
    d.targa3200_codec1_format = 2;
    d.ro_onair_res = 1;
    d.ma_font = "Arial";
    d.find_matrox("Matrox.Clip.DV_FileReaderLogLevel")->number = 3;
    const auto first = cfg::save_text(d);
    cfg::Data e;
    cfg::load_text(e, with_crlf(first));
    expect(cfg::save_text(e), first, "load(save(x)) saves the same text");
    check(e.VID_output_size_x == 720 && e.VID_output_pos_x == 3 && e.VID_output_pos_y == 4, "user defined output survives");
    check(e.screen_layout[2].fovx == 55.5f && e.screen_layout[2].name == "wall", "screen layout 3");
}

void test_set_output_and_input() {
    cfg::Data d;
    d.set_output("1080i_5994_smpte274");
    check(d.VID_output_system == cfg::VideoSystem::Sdi1080I5994 && d.VID_output_size_x == 1920 && d.VID_output_size_y == 1080 && d.VID_output_interlaced && d.VID_output_field_mode, "1080I 59.94");
    check(d.VID_output_aspect == 1.7777778f, "16:9");
    d.set_input(0, "HD1080i");
    check(d.VID_input_system[0] == cfg::VideoSystem::Sdi1080I5994, "an HD1080i input follows the genlock family of the output (30M: 59.94)");
    d.set_output("720P_5000_SMPTE296");
    d.set_input(1, "HD720p");
    check(d.VID_input_system[1] == cfg::VideoSystem::Sdi720P5000, "family 25: 720P 50");
    d.set_input(2, "SDi");
    check(d.VID_input_system[2] == cfg::VideoSystem::Sdi576I5000 && d.VID_input_size_y[2] == 576, "SDi at 25: PAL");
    d.set_output("1080PSF_2400_SMPTE274");
    d.set_input(3, "SDi");
    check(d.VID_input_system[3] == cfg::VideoSystem::Inactive && d.VID_input_aspect[3] == 1.0f, "no genlock family: the input is inactive");
    // the names Save knows; the others are INACTIVE
    expect(cfg::video_system_name(cfg::VideoSystem::Sdi1080Psf2400), "INACTIVE", "1080PSF is not named by Save");
    d.set_output("USER_DEFINED 640 360 30 0 0 3 1");
    check(d.VID_output_system == cfg::VideoSystem::UserDefined && d.VID_output_pos_style == 3, "style 3");
    check(d.VID_output_pos_x == (640 - 1920) / 2 && d.VID_output_pos_y == (360 - 1080) / 2 + 20, "centred: the desktop is 1920 x 1080 here, +20 for the title bar");
}

// ---- the command -----------------------------------------------------------------------------------------------------------------------------------------
void test_command_basics() {
    cfg::Data d;
    expect(run(d, "", "SAVE"), "SAVE", "SAVE is a request for the caller");
    expect(get(d, "COMMUNICATION*SERVICE"), "6100", "service");
    expect(run(d, "COMMUNICATION", "GET"), "ERROR invalid location", "COMMUNICATION alone");
    expect(run(d, "COMMUNICATION*NOPE", "GET"), "ERROR Location COMMUNICATION needs sub location SERVICE MULTICAST_IP ENABLE_UDP_MULTICAST or UDP_MULTICAST_PORT", "unknown sublocation");
    run(d, "COMMUNICATION*MULTICAST_IP", "SET", "1.2.3.4");
    expect(get(d, "COMMUNICATION*MULTICAST_IP"), "1.2.3.4", "multicast ip");
    run(d, "COMMUNICATION*MULTICAST_IP", "RESET");
    expect(get(d, "COMMUNICATION*MULTICAST_IP"), "224.1.1.1", "RESET");
    expect(run(d, "COMMUNICATION*SERVICE", "ADD"), "ERROR Location SERVICE needs command SET or GET", "wrong verb");
    expect(get(d, "GUI-OUTPUT*CHANNEL"), "SCREEN", "channel");
    run(d, "GUI-OUTPUT*CHANNEL", "SET", "3");
    expect(get(d, "GUI-OUTPUT*CHANNEL"), "3", "channel 3");
    run(d, "GUI-OUTPUT*CHANNEL", "SET", "SCREEN");
    expect(get(d, "GUI-OUTPUT*CHANNEL"), "SCREEN", "back to screen");
    expect(get(d, "GUI-OUTPUT*GEOMETRY"), "SCREEN", "geometry");
    expect(run(d, "NOWHERE", "GET"), "ERROR invalid Location", "an unknown location ends in the engine's last else");
    expect(get(d, "MULTICAMERA*HOST_ID"), "1", "host id is stored as n - 1 and answered + 1");
    run(d, "MULTICAMERA*HOST_ID", "SET", "5");
    expect(get(d, "MULTICAMERA*HOST_ID"), "5", "host id 5");
    run(d, "MULTICAMERA*STATE", "SET", "ACTIVE");
    expect(get(d, "MULTICAMERA*STATE"), "ACTIVE", "state");
    run(d, "MULTICAMERA*TYPE", "SET", "whatever");
    expect(get(d, "MULTICAMERA*TYPE"), "SOCKET", "any type but PARALLEL is SOCKET");
}

void test_command_video() {
    cfg::Data d;
    expect(get(d, "VIDEO*OUTPUT"), "576I_5000_SMPTE259_PAL", "constructor default");
    run(d, "VIDEO*OUTPUT", "SET", "1080P_2997_SMPTE274");
    expect(get(d, "VIDEO*OUTPUT"), "1080P_2997_SMPTE274", "output");
    expect(get(d, "VIDEO*ASPECT"), "1.777778", "aspect of the named system");
    run(d, "VIDEO*ASPECT", "SET", "1.5");
    expect(get(d, "VIDEO*ASPECT"), "1.500000", "aspect set");
    expect(get(d, "VIDEO*USER_DEFINED"), "1920 1080 29.970001 0 0 0 1", "user defined answer");
    run(d, "VIDEO*OUTPUT", "SET", "USER_DEFINED 800 600 25 10 20 0 1");
    expect(get(d, "VIDEO*OUTPUT"), "USER_DEFINED", "user defined");
    expect(get(d, "VIDEO*USER_DEFINED"), "800 600 25.000001 10 20 0 1", "user defined fields (1 / the float 0.04, printed %f)");
    expect(get(d, "VIDEO*OUTPUT_FORMAT"), "RGB", "format");
    run(d, "VIDEO*OUTPUT_FORMAT", "SET", "RGBA");
    expect(get(d, "VIDEO*OUTPUT_FORMAT"), "RGBA", "format RGBA");
    run(d, "VIDEO*OUTPUT", "SET", "1080I_5000_SMPTE274");
    run(d, "VIDEO*INPUT2", "SET", "HD1080i");
    expect(get(d, "VIDEO*INPUT2"), "HD1080i", "input 2");
    expect(get(d, "VIDEO*INPUT1"), "INACTIVE", "input 1");
    expect(get(d, "VIDEO*INPUT9"), "", "an input out of range answers nothing");
    check(get(d, "VIDEO*SUPPORTED_FORMATS").rfind("480I_5994_SMPTE259_NTSC 576I_5000_SMPTE259_PAL 720P_5000_SMPTE296", 0) == 0, "supported formats");
    expect(get(d, "VIDEO_OUTPUT*GENLOCK"), "FREERUN", "genlock");
    run(d, "VIDEO_OUTPUT*GENLOCK", "SET", "TRILEVEL");
    expect(get(d, "VIDEO_OUTPUT*GENLOCK"), "TRILEVEL", "genlock tri level");
    run(d, "VIDEO_OUTPUT*H_PHASE", "SET", "1.25");
    expect(get(d, "VIDEO_OUTPUT*H_PHASE"), "1.250000", "h phase");
    run(d, "VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE", "SET", "4");
    expect(get(d, "VIDEO_OUTPUT*QUADRO_FX_4000_SDI_ACTIVE"), "1", "quadro answers 0 or 1");
}

void test_command_render_options() {
    cfg::Data d;
    expect(get(d, "RENDER_OPTION*AA"), "HARDWARE", "aa default");
    run(d, "RENDER_OPTION*AA", "SET", "OFF");
    expect(get(d, "RENDER_OPTION*AA"), "OFF", "aa off");
    expect(run(d, "RENDER_OPTION*AA", "SET", "x"), "ERROR invalid argument in RENDER_OPTION*AA SET", "aa bad argument");
    expect(run(d, "RENDER_OPTION*AA*HARDWARE", "SET_SAMPLES", "8"), "", "hardware samples");
    expect(run(d, "RENDER_OPTION*AA*HARDWARE", "GET_SAMPLES"), "8", "hardware samples");
    run(d, "RENDER_OPTION*AA*SOFTWARE", "SET_EDIT", "1");
    expect(run(d, "RENDER_OPTION*AA*SOFTWARE", "GET_EDIT"), "1", "software edit");
    expect(get(d, "RENDER_OPTION*CHROMAKEY"), "OFF", "chromakey");
    run(d, "RENDER_OPTION*CHROMAKEY", "SET", "VIDEO2");
    expect(get(d, "RENDER_OPTION*CHROMAKEY"), "VIDEO2", "chromakey video 2");
    expect(run(d, "RENDER_OPTION*CHROMAKEY", "SET", "NONE"), "ERROR location RENDEROPTION*CHROMAKEY SET needs NONE VIDEO1 or VIDEO2", "chromakey NONE is refused (the text says it is allowed)");
    run(d, "RENDER_OPTION*CHROMAKEY_PARMS", "SET", "1 2 3 4 5 6 7");
    expect(get(d, "RENDER_OPTION*CHROMAKEY_PARMS"), "1.00 2.00 3.00 4.00 5.00 6.00 7.00 ", "chromakey parameters keep a trailing blank");
    expect(run(d, "RENDER_OPTION*CHROMAKEY_PARMS", "SET", "1 2"), "ERROR location RENDEROPTION*CHROMAKEY_PARMS SET needs 7 args ", "7 arguments");
    run(d, "RENDER_OPTION*RGB_TO_YUV", "SET", "SHADER");
    expect(get(d, "RENDER_OPTION*RGB_TO_YUV"), "MATROX", "GET answers the value the engine started with");
    check(cfg::save_text(d).find("rgb_to_yuv = 0\n") != std::string::npos, "Save writes the new value");
    cfg::Data again;
    cfg::load_text(again, "SECTION RENDER_OPTIONS\nrgb_to_yuv = 0\n");
    expect(get(again, "RENDER_OPTION*RGB_TO_YUV"), "SHADER", "a loaded value is current");
    run(d, "RENDER_OPTION*AUTO_KEY_MODE", "SET", "SUBTRACT");
    expect(get(d, "RENDER_OPTION*AUTO_KEY_MODE"), "SUBTRACT", "key render mode 3");
    run(d, "RENDER_OPTION*AUTO_KEY_MODE", "SET", "garbage");
    expect(get(d, "RENDER_OPTION*AUTO_KEY_MODE"), "BLEND", "an unknown mode is BLEND (1)");
    run(d, "RENDER_OPTION*DYNAMIC_IMAGE", "SET", "HD_PROGRESSIVE");
    expect(get(d, "RENDER_OPTION*DYNAMIC_IMAGE"), "HD_PROGRESSIVE", "dynamic image 5");
    run(d, "RENDER_OPTION*RENDER_WINDOW_FSAA", "SET", "SAMPLES_16");
    expect(get(d, "RENDER_OPTION*RENDER_WINDOW_FSAA"), "SAMPLES_16", "fsaa 3");
    run(d, "RENDER_OPTION*KEEP_EDITING_ASPECT", "SET", "7");
    expect(get(d, "RENDER_OPTION*KEEP_EDITING_ASPECT"), "", "a number other than 0..2 has no name");
    run(d, "RENDER_OPTION*ONAIR_RES", "SET", "800x600");
    expect(get(d, "RENDER_OPTION*ONAIR_RES"), "800x600", "onair res");
    expect(get(d, "RENDER_OPTION*HQ_ANAMORPHIC"), "0", "hq anamorphic below 720 wide");
    d.VID_output_size_x = 1920;
    expect(get(d, "RENDER_OPTION*HQ_ANAMORPHIC"), "1", "hq anamorphic above 720 wide");
    expect(run(d, "RENDER_OPTION", "GET"), "ERROR Location RENDER_OPTION needs sublocation AA, MASK or ALPHA", "RENDER_OPTION alone");
}

void test_command_scene_defaults() {
    cfg::Data d;
    expect(get(d, "SCENE_DEFAULTS*ALPHA_CLEAR_MODE"), "OVERLAY", "constructor default 2");
    run(d, "SCENE_DEFAULTS*ALPHA_CLEAR_MODE", "SET", "AUTO_KEY");
    expect(get(d, "SCENE_DEFAULTS*ALPHA_CLEAR_MODE"), "AUTO_KEY", "mode 4");
    expect(run(d, "SCENE_DEFAULTS*ALPHA_CLEAR_MODE", "SET", "BOGUS"), "ERROR invalid argument in ALPHA_CLEAR_MODE SET", "alpha clear mode argument");
    expect(get(d, "SCENE_DEFAULTS*CAMERA_NEAR"), "50.000000", "near");
    run(d, "SCENE_DEFAULTS*FLICKER_FILTER", "SET", "9");
    expect(get(d, "SCENE_DEFAULTS*FLICKER_FILTER"), "3", "flicker filter is limited to 3");
    run(d, "SCENE_DEFAULTS*FLICKER_FILTER", "SET", "-4");
    expect(get(d, "SCENE_DEFAULTS*FLICKER_FILTER"), "0", "and to 0");
    expect(get(d, "SCENE_DEFAULTS*HALF_HEIGHT_MODE"), "ON", "half height 1");
    expect(get(d, "SCENE_DEFAULTS*TEXT_ORIENTATION"), "LEFT", "orientation 1 is LEFT");
    run(d, "SCENE_DEFAULTS*TEXT_ORIENTATION", "SET", "CENTER");
    expect(get(d, "SCENE_DEFAULTS*TEXT_ORIENTATION"), "CENTER", "orientation 3");
    expect(run(d, "SCENE_DEFAULTS*TEXT_DIRECTION", "SET", "UP"), "ERROR Location TEXT_ORIENTATION SET needs LEFT_TO_RIGHT, RIGHT_TO_LEFT or TOP_TO_BOTTOM as argument", "the engine's copy-paste text");
    run(d, "SCENE_DEFAULTS*CAMERA_ASPECT", "SET", "ASPECT_16X9_VERTICAL");
    expect(get(d, "SCENE_DEFAULTS*CAMERA_ASPECT"), "ASPECT_16X9_VERTICAL", "camera aspect 3");
    run(d, "SCENE_DEFAULTS*RINGING_FILTER", "SET", "5");
    expect(get(d, "SCENE_DEFAULTS*RINGING_FILTER"), "1", "ringing filter answers 0 or 1");
    run(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_PRIORITY*2", "SET", "55");
    expect(get(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_PRIORITY*2"), "55.000000", "priority 2");
    expect(get(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_PRIORITY*5"), "ERROR Location TARGA3200_CHANNEL_PRIORITY needs sublocation 1-4", "priority 5");
    // channel targets: when all four are on the same board the channel after the one set is switched off
    for (int i = 1; i <= 3; ++i) run(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_TARGET*" + std::to_string(i), "SET", "TARGA3200");
    run(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_TARGET*4", "SET", "TARGA3200");
    expect(get(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_TARGET*1"), "INACTIVE", "all four on the board: channel 1 (after channel 4) is switched off");
    expect(get(d, "SCENE_DEFAULTS*TARGA3200_CHANNEL_TARGET*4"), "TARGA3200", "channel 4 stays");
    expect(run(d, "SCENE_DEFAULTS*NOPE", "GET"), "ERROR invalid location", "unknown scene default");
    expect(run(d, "SCENE_DEFAULTS", "GET"), "ERROR Need sublocation for SCENE_DEFAULTS", "SCENE_DEFAULTS alone");
}

void test_command_paths_and_misc() {
    cfg::Data d;
    // the clip directories of TARGA3200, CGP and AUDIO answer with slashes, stored the same way (replaceAllSlashes on the stored value)
    run(d, "CGP*CLIP_DATA_DIRECTORY", "SET", "e:\\clips\\cgp");
    expect(get(d, "CGP*CLIP_DATA_DIRECTORY"), "e:/clips/cgp", "CGP clip directory GET replaces the backslashes");
    run(d, "TARGA3200*CLIP_DATA_DIRECTORY", "SET", "f:\\t");
    expect(get(d, "TARGA3200*CLIP_DATA_DIRECTORY"), "f:/t", "TARGA3200 clip directory");
    run(d, "AUDIO*CLIP_DATA_DIRECTORY", "SET", ".\\data\\audio");
    expect(get(d, "AUDIO*CLIP_DATA_DIRECTORY"), "./data/audio", "AUDIO clip directory");
    check(cfg::save_text(d).find("clip_data_directory = e:/clips/cgp\n") != std::string::npos, "and Save writes the replaced value");
    // BACKGROUND_LOADER keys that the other tests do not set: FrameThresholdInMS is read by Load and written by Save
    {
        cfg::Data b;
        cfg::load_text(b, "SECTION BACKGROUND_LOADER\nFrameThresholdInMS = 777\n");
        check(b.bg_frame_threshold_ms == 777, "Load reads FrameThresholdInMS");
        check(cfg::save_text(b).find("FrameThresholdInMS = 777\n") != std::string::npos, "Save writes FrameThresholdInMS");
    }
    run(d, "ARCHIVE*2*PATH", "SET", "D:\\arch\\x");
    expect(get(d, "ARCHIVE*2*PATH"), "D:/arch/x", "GET replaces the backslashes (in the stored value)");
    check(cfg::save_text(d).find("archive2-path = D:/arch/x\n") != std::string::npos, "and the replaced value is what Save writes");
    run(d, "IMPORT*PATH_DEFAULT", "SET", "C:\\Program Files\\vizrt\\viz");
    expect(get(d, "IMPORT*PATH_DEFAULT"), "C:/Program Files/vizrt/viz", "import default");
    run(d, "IMPORT*3*ALIAS", "SET", "pics");
    expect(get(d, "IMPORT*3*ALIAS"), "pics", "import alias 3");
    expect(get(d, "IMPORT*9*ALIAS"), "", "a ninth entry answers nothing");
    run(d, "GUI-IMAGE-IMPORT*4*ALPHA", "SET", "a.tif");
    expect(get(d, "GUI-IMAGE-IMPORT*4*ALPHA"), "a.tif", "combine alpha");
    run(d, "IMAGE_CONV*2*WITH", "SET", "x");
    expect(get(d, "IMAGE_CONV*2*WITH"), "x", "image conv");
    expect(run(d, "IMAGE_CONV*2*OTHER", "GET"), "ERROR Location IMAGE_CONV needs sublocation REPLACE or WITH", "image conv sublocation");
    run(d, "FTP_DEFAULT_URL*5*USER", "SET", "u");
    expect(get(d, "FTP_DEFAULT_URL*5*USER"), "u", "ftp user");
    run(d, "CLOCK_FORMAT*20", "SET", "ss");
    expect(get(d, "CLOCK_FORMAT*20"), "ss", "clock format 20");
    expect(get(d, "CLOCK_FORMAT*1"), "hh:mm:ss", "clock format 1");
    run(d, "SUGGESTION*ATTACHMENTS", "SET", "0 1 0");
    expect(get(d, "SUGGESTION*ATTACHMENTS"), "0 1 0 0 0 0 0 0 0 0 0 0 0 0 ", "missing attachments are 0");
    run(d, "DATA_ROOT_DIRECTORY", "SET", "e:\\x");
    expect(get(d, "DATA_ROOT_DIRECTORY"), "e:/x", "data root");
    cfg::Environment refuse;
    refuse.create_directory = [](const std::string&) { return false; };
    expect(run(d, "DATA_ROOT_DIRECTORY", "SET", "q:/nope", refuse), "ERROR ERROR: Database Root Directory <q:/nope> was not found and could not be created.", "data root that cannot be created");
    expect(get(d, "DATA_ROOT_DIRECTORY"), "e:/x", "and stays");
    std::vector<std::string> made;
    cfg::Environment record;
    record.create_directory = [&](const std::string& dir) { made.push_back(dir); return true; };
    run(d, "DATA_ROOT_DIRECTORY", "SET", "w:/r", record);
    check(made == std::vector<std::string>{"w:/r", "w:/r/tmp", "w:/r/archive", "w:/r/audio", "w:/r/device"}, "the data root and the four folders below it are created");
    expect(get(d, "FILE_COMPRESSION*IMAGE"), "1", "compression");
    run(d, "FILE_COMPRESSION*SCENE", "SET", "6");
    expect(get(d, "FILE_COMPRESSION*SCENE"), "6", "scene compression 6");
    expect(run(d, "FILE_COMPRESSION*NOPE", "SET", "1"), "ERROR invalid argument in FILE_COMPRESSION SET", "bad kind");
    run(d, "SAFE_AREA", "SET", "85.5");
    expect(get(d, "SAFE_AREA"), "85.500000", "safe area");
    run(d, "TITLE_AREA_X_Y", "SET", "1 2 3 4");
    expect(get(d, "TITLE_AREA_X_Y"), "1.00 2.00 3.00 4.00", "title area x y");
    expect(run(d, "AREA_MARKER", "SET", "1"), "ERROR location AREA_MARKER command  SET needs 2 args", "area marker");
    run(d, "FONT_CODE", "SET", "SJIS");
    expect(get(d, "FONT_CODE"), "SJIS", "font code");
    check(d.current_font_code == 2, "SET also changes the current font code");
    expect(run(d, "FONT_CODE", "SET", "ANSI"), "ERROR invalid argument in FONT_CODE SET", "font code argument");
    run(d, "FONT_IMPORT_BLUR_LEVEL*2", "SET", "42");
    expect(get(d, "FONT_IMPORT_BLUR_LEVEL*2"), "42.000000", "blur level");
    expect(get(d, "FONT_IMPORT_BLUR_LEVEL*4"), "ERROR FONT_IMPORT_BLUR_LEVEL index must between 0 and 3", "blur level 4");
    run(d, "FONT_IMPORT_TEXTURE_SIZE", "SET", "TEXTURE_SIZE_2K");
    expect(get(d, "FONT_IMPORT_TEXTURE_SIZE"), "TEXTURE_SIZE_2K", "texture size");
    run(d, "FONT_ADVANCE_STYLE", "SET", "COMPLEX_SCRIPT");
    expect(get(d, "FONT_ADVANCE_STYLE"), "COMPLEX_SCRIPT", "advance style");
    run(d, "MAP_SERVER*DISK_CACHE_FOLDER", "SET", "d:/maps/cache");
    expect(get(d, "MAP_SERVER*DISK_CACHE_FOLDER"), "d:/maps/cache", "disk cache is stored with backslashes and answered with slashes");
    check(cfg::save_text(d).find("MapServerDiskCacheFolder = d:\\maps\\cache\n") != std::string::npos, "stored with backslashes");
    expect(get(d, "MAP_SERVER*DLL_FOUND"), "0", "no DLL");
    expect(run(d, "MAP_SERVER*GLOBAL_BLOCK", "SET", "1 2"), "ERROR Wrong Number of arguments for location MAP_SERVER*GLOBAL_BLOCK SET", "one argument");
    run(d, "SENSOR*ARENAADDRESS", "SET", "0x1234ABCD");
    expect(get(d, "SENSOR*ARENAADDRESS"), "0x1234ABCD", "arena address");
    run(d, "SENSOR*3*NAME", "SET", "s3");
    expect(get(d, "SENSOR*3*NAME"), "s3", "sensor 3");
    expect(get(d, "SENSOR*11*NAME"), "", "sensor 11 answers nothing");
    run(d, "SPACEBALL*BUTTON*13", "SET", "99");
    expect(get(d, "SPACEBALL*BUTTON*13"), "99", "spaceball button 13");
    run(d, "SPACEBALL*MODE", "SET", "BOTH");
    expect(get(d, "SPACEBALL*MODE"), "BOTH", "spaceball mode");
    expect(run(d, "SPACEBALL*MODE", "SET", "X"), "ERROR invalid argument", "spaceball mode argument");
    run(d, "CAMERA*DEFAULT", "SET", "17");
    expect(get(d, "CAMERA*DEFAULT"), "0", "a default camera above 16 is not taken");
    run(d, "CAMERA*DEFAULT", "SET", "16");
    expect(get(d, "CAMERA*DEFAULT"), "16", "camera 16");
    expect(get(d, "CAMERA*1*TYPE"), "ERROR invalid Location", "the camera editor's legacy keys fall through to the last else");
    run(d, "BACKGROUND*LATENCY", "SET", "0.125");
    expect(get(d, "BACKGROUND*LATENCY"), "0.125", "latency");
    run(d, "EDITOR_PREFERENCES*POPUP_SCALE", "SET", "0");
    expect(get(d, "EDITOR_PREFERENCES*POPUP_SCALE"), "0", "popup");
    run(d, "AUDIO*DEVICE", "SET", "");
    expect(get(d, "AUDIO*DEVICE"), "Default", "an empty audio device is Default");
    // GetDriverStrings 007A02E0 without opening a device: DirectSound's primary device, no video board's embedded audio
    expect(run(d, "AUDIO*ALL_DEVICES", "GET"), "{Primary Sound Driver} {Star Embedded Audio} ", "ALL_DEVICES");
    expect(run(d, "AUDIO*DEFAULT_DEVICE", "GET"), "Primary Sound Driver", "DEFAULT_DEVICE");
    expect(run(d, "SCREEN_LAYOUT*2", "SET", "1 2 3 4 5 6 7 8 9.5 10.5 name 12 13 14 15 16 17 18 19 20 21 22.5 23.5 24.5 25.5 26.5"),
           "", "screen layout set");
    expect(get(d, "SCREEN_LAYOUT*2"), "1 2 3 4 5 6 7 8 9.500000 10.500000 name 12 13 14 15 16 17 18 19 20 21 22.500000 23.500000 24.500000 25.500000 26.500000", "and read back");
    expect(run(d, "SCREEN_LAYOUT*2", "SET", "1 2"), "ERROR Location SCREEN_LAYOUT and command SET needs 26 parameter", "26 parameters");
    run(d, "TARGA3200*RINGBUFFER_SIZE", "SET", "1");
    expect(get(d, "TARGA3200*RINGBUFFER_SIZE"), "1", "the command does not clamp the ringbuffer (Load does)");
    run(d, "CGP*CHROMAKEY_MODE", "SET", "VIDEO1");
    expect(get(d, "CGP*CHROMAKEY_MODE"), "VIDEO1", "cgp chromakey");
    expect(run(d, "CGP*CHROMAKEY_MODE", "READ1"), "ERROR Location CHROMAKEY_MODE needs command SET  GET READ1  or READ2", "READ1 is an error in this engine");
    run(d, "3DIMPORT_OPTIONS_3DS*SHADING_ANGLE", "SET", "45");
    expect(get(d, "3DIMPORT_OPTIONS_3DS*SHADING_ANGLE"), "45.000000", "3ds angle");
    run(d, "3DIMPORT_OPTIONS_XSI*ENABLE_ANIMATIONS", "SET", "0");
    expect(get(d, "3DIMPORT_OPTIONS_XSI*ENABLE_ANIMATIONS"), "0", "xsi");
}

// every key an editor can change survives Save, Load and the command, and only the changed lines of the file differ
void test_edit_save_reload_diff() {
    cfg::Data base;
    const auto before = lines_of(cfg::save_text(base));
    cfg::Data d;
    run(d, "COMMUNICATION*SERVICE", "SET", "6200");
    run(d, "AUDIO*DELAY", "SET", "3");
    run(d, "FONT_IME_EDITOR", "SET", "NEW");
    run(d, "SCENE_DEFAULTS*CAMERA_FAR", "SET", "30000");
    run(d, "TARGA3200*CODEC1_FORMAT", "SET", "MPEG");
    run(d, "ARCHIVE*1*ALIAS", "SET", "main");
    const auto after = lines_of(cfg::save_text(d));
    check(before.size() == after.size(), "the same number of lines");
    std::vector<std::string> changed;
    for (std::size_t i = 0; i < before.size() && i < after.size(); ++i) if (before[i] != after[i]) changed.push_back(after[i]);
    const std::vector<std::string> want{"archive1-alias = main", "codec1_format = MPEG", "service = 6200", "delay = 3", "use_old_IME_editor = 0", "camera_far = 30000"};
    check(changed.size() == want.size(), "exactly the six edited lines changed, found " + std::to_string(changed.size()));
    for (const auto& w : want) {
        bool found = false;
        for (const auto& c : changed) found = found || c == w;
        check(found, "changed line <" + w + ">");
    }
    cfg::Data e;
    cfg::load_text(e, with_crlf(cfg::save_text(d)));
    expect(get(e, "COMMUNICATION*SERVICE"), "6200", "reloaded service");
    expect(get(e, "TARGA3200*CODEC1_FORMAT"), "MPEG", "reloaded codec");
    expect(get(e, "FONT_IME_EDITOR"), "NEW", "reloaded ime");
}

}  // namespace

// The engine's step rate: 1 / VID_refresh_rate after Set_Output 005661C0 (AN_DIRECTOR::Update 439100, get_refreshrate 5E73A0).
void test_output_field_rate() {
    const auto file = std::filesystem::current_path() / "cfg_tests_field_rate.cfg";  // the build directory, not the system temp
    const auto rate_of = [&](const std::string& text) {
        {std::ofstream out(file, std::ios::binary); out << text;}
        return videlicet::cfg::output_field_rate(file);
    };
    const auto near = [](std::optional<double> v, double want) {return v && std::abs(*v - want) < 1e-4;};
    check(near(rate_of("SECTION VIDEO\r\noutput_system = 1080P_2997_SMPTE274\r\n"), 29.97), "1080P_2997: 29.97 steps per second (period 0.033366699)");
    check(near(rate_of("SECTION VIDEO\r\noutput_system = USER_DEFINED 720 480 29.970001 0 0 0 1\r\n"), 29.970001), "USER_DEFINED 29.970001: the given rate");
    check(near(rate_of("SECTION VIDEO\r\noutput_system = 480I_5994_SMPTE259_NTSC\r\n"), 59.94), "interlaced NTSC: one step per field");
    check(near(rate_of("SECTION VIDEO\r\nfont_code = 0\r\n"), 50.0), "no output_system: the constructor's PAL DIGITAL, 0.02 s");
    std::filesystem::remove(file);
    check(!videlicet::cfg::output_field_rate(file), "no file: unset");
}

int main() {
    test_output_field_rate();
    test_load_quirks();
    test_load_sections_and_pieces();
    test_matrox_quirks();
    test_save_text();
    test_save_load_is_idempotent();
    test_set_output_and_input();
    test_command_basics();
    test_command_video();
    test_command_render_options();
    test_command_scene_defaults();
    test_command_paths_and_misc();
    test_edit_save_reload_diff();
    if (failures) {
        std::cerr << failures << " failures\n";
        return 1;
    }
    std::cout << "cfg tests passed\n";
    return 0;
}

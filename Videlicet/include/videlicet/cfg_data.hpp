#pragma once
// CONFIGURATION_DATA of viz.exe 2.8 (the VIZ.cfg model), reconstructed platform free from the decompile (phase A6b, docs/ARTIST_ADMIN.md):
//   Load 0055C200 + the _readSect_* readers, Save 00563F90 + WriteLine<T> / SaveMatroxConfig 00563490, the constructor 00575A90 (defaults),
//   Set_Output 005661C0 / Set_Input 0055C4D0, and the editor protocol CONFIGURATION_DATA::command 00566C00 (cfg_command.cpp).
// Nothing here touches a unit: Load reads the file it is given, Save writes the file it is given (the caller keeps the refusals).
#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::cfg {

// EVizVideoSystem_t: the members the cfg code names (the numeric values are not needed: every use is by name).
enum class VideoSystem {
    Inactive, Comp576I5000, Comp480I5994, Sdi480I5994, Sdi576I5000, Sdi720P5994, Sdi720P6000, Sdi720P5000, Sdi720P3000, Sdi720P2997, Sdi720P2500, Sdi720P2400,
    Sdi720P2398, Sdi1035I5994, Sdi1035I6000, Sdi1080I5000Smpte295, Sdi1080I5000, Sdi1080I5994, Sdi1080I6000, Sdi1080Psf23976, Sdi1080Psf2400, Sdi1080Psf2500,
    Sdi1080P23976, Sdi1080P2400, Sdi1080P2500, Sdi1080P2997, Sdi1080P3000, FullScreen, UserDefined
};
// EVizVideoSystem_t2EVizGenlockFamily_t 007192A0
enum class GenlockFamily { Inactive, F25, F30M, F30 };
GenlockFamily genlock_family(VideoSystem system);

struct ScreenLayout {  // SCREEN_LAYOUT 00555870
    std::string name = "-";
    int total_size_x = 0, total_size_y = 0, renderer_pos_x = 0, renderer_pos_y = 0, camera_pos_x = 0, camera_pos_y = 0, camera_size_x = 0, camera_size_y = 0;
    float camera_pan = 0, camera_tilt = 0;
    int main_screen_x = 0, main_screen_y = 0, main_left = 0, main_right = 0, curr_screen_x = 0, curr_screen_y = 0, curr_left = 0, curr_right = 0, eyepoint_h = 0, type = 0;
    float fovx = 0, fovy = 0, rot_offset = 0, rot_left = 0, rot_right = 0;
};

// One CVConfigValue<T> of CVConfigMatrox (0055D460): the cfg name, the kind its WriteLine / reader use and the value (kept as the engine's C++ type would hold it).
struct MatroxValue {
    enum class Kind { Bool, Int, Long, UInt, ULong, Double, Overlay } kind;
    std::string name;
    double number = 0;  // Bool / Int / Long / UInt / ULong / Double
    bool enable = false; int left = 0, top = 0, right = 0, bottom = 0;  // Overlay
};

struct Data {
    // CAMERA
    int VS_active = 1;
    std::string camera_io_command, camera_studio, camera_setup;
    int default_onair_camera = 0, m_iSpaceBallMode = 0, m_iSpaceBallObject = 1;
    int spaceball_button_mode = 1;
    std::array<int, 13> spaceball_button{};
    // SENSOR
    std::string sensor_arenaname = "/tmp/.everest/sensor";
    std::uint32_t sensor_arenaaddress = 1016463360u;
    std::array<std::string, 10> sensor_name, sensor_command;
    // MULTICAMERA
    int MCM_state = 0, MCM_type = 0, MCM_host_id = 0;
    std::string MCM_multicast_address, MCM_multicast_service = "11000";
    // COMMUNICATION
    std::string servicename = "6100", multicast_ip;
    int enable_udp_multicast = 0, udp_port = 6100;
    // GUI-OUTPUT / GUI-IMAGE-IMPORT / IMAGE_CONV
    int GUI_output_channel = -9999;
    std::array<std::string, 9> combine_rgb, combine_alpha, image_conv_replace, image_conv_with;
    // VIDEO
    VideoSystem VID_output_system = VideoSystem::Sdi576I5000;
    int VID_output_size_x = 720, VID_output_size_y = 576, VID_output_pos_x = 0, VID_output_pos_y = 0, VID_output_pos_style = 0, VID_editor_locked_to_output_size = 1;
    int EDITOR_output_size_x = 720, EDITOR_output_size_y = 576, VID_output_format = 0;
    float VID_refresh_rate = 0.02f, VID_output_aspect = 1.3333334f;
    bool VID_output_interlaced = true, VID_output_field_mode = false;
    std::array<VideoSystem, 4> VID_input_system{};
    std::array<int, 4> VID_input_size_x{}, VID_input_size_y{};
    std::array<float, 4> VID_input_aspect{};
    std::string VID_command_edit, VID_command_onair;
    // DEVICE / ARCHIVE / IMPORT / DATA_ROOT_DIRECTORY
    std::array<std::string, 10> DEVICE_file_name;
    std::array<std::string, 5> archive_alias, archive_path, import_alias, import_path;
    std::string import_default, data_root_directory = "./data";
    // TARGA3200
    std::string targa3200_clip_data_directory = "d:/";
    int targa3200_delay = 2, targa3200_ringbuffer_size = 5, targa3200_favc_field_dominance = 0, targa3200_preshape = 0;
    bool targa3200_ringbuffer_enabled = true, targa3200_favc = false, targa3200_audio_input1 = false, targa3200_audio_input2 = false;
    float targa3200_audio_delay_input1 = 2, targa3200_audio_delay_input2 = 2;
    int targa3200_codec1_format = 1, targa3200_codec2_format = 1;
    // CGP / AUDIO
    std::string cgp_clip_data_directory = "c:/";
    int cgp_chromakey_mode = -1;
    int audio_active = 1;
    std::string audio_clip_data_directory = "./data/audio", audio_device = "Default";
    float audio_delay = 0;
    // EDITOR_OPTIONS
    int ed_scale_pivot_mode = 0, ed_scale_direction_mode = 0;
    bool ed_popup_scale = true, ed_popup_rotation = true, ed_popup_center = true, ed_popup_anim = true, ed_popup_extrusion = true, ed_popup_properties = true,
         ed_interactive_mode = false, ed_keep_mouse_over = false;
    // MAP_SERVER (+ MapAttribution)
    bool ms_active = false, ms_cache_active = true, ms_global_block = false;
    std::string ms_server_ip, ms_user_name = "guest", ms_password, ms_default_project, ms_disk_cache_folder = "c:/temp";
    int ms_default_image_width = 512, ms_default_image_height = 512, ms_cache_size = 32, ms_disk_cache_days_to_keep = 15;
    int ma_style = 0; bool ma_bold = true, ma_italic = false; std::string ma_font = "Verdana";
    // BACKGROUND_LOADER
    int bg_thread_priority = 0, bg_allow_scene_close = 1, bg_auto_load_objects = 1, bg_log_level_no_console = 1, bg_fill_star_buffer = 1, bg_log_print_time_ms = 100,
        bg_frame_threshold_ms = 500, bg_use_low_fragmentation_heap = 0, bg_save_compressed_image_data = 1, bg_use_pob = 0;
    double bg_definition_latency = 0.5;
    float bg_auto_save_log_file = 24;
    // SCREEN_LAYOUT / SUGGESTION
    std::array<ScreenLayout, 5> screen_layout;
    std::string SUGG_name, SUGG_company, SUGG_email, SUGG_recipients = "peak.co.at";
    std::array<std::string, 14> SUGG_attachments;
    // 3DIMPORT_OPTIONS
    int O3D_obj_unify = 1, O3D_obj_recalc_face = 0, O3D_dxf_unify = 1, O3D_dxf_recalc_face = 1, O3D_3ds_unify = 1, O3D_3ds_recalc_face = 1, O3D_xsi_classic_scaling = 0,
        O3D_xsi_enable_animations = 1;
    float O3D_obj_shading_angle = 60, O3D_dxf_shading_angle = 60, O3D_3ds_shading_angle = 60;
    // SAFE_AREA / TITLE_AREA (the _x_y / x_1 .. y_2 members and the area markers are not in VIZ.cfg: run time state of the command)
    float safe_area_size = 90, title_area_size = 80;
    float safe_area_size_x = 90, safe_area_size_y = 90, title_area_size_x_1 = 80, title_area_size_x_2 = 80, title_area_size_y_1 = 80, title_area_size_y_2 = 80;
    float area_marker_horizontal = 100, area_marker_vertical = 100;
    bool use_area_coordinates = false;
    bool oem_keep_front_geom_icon = false;  // OemPreferences (not in VIZ.cfg)
    // FONT_CODE
    int font_code = 0, current_font_code = 0, default_text_alignment = 0, use_old_IME = 1, use_fonts_thread = 0, use_complex_script_incoding = 0, font_import_texture_size = 0,
        font_texture_quality = 0;
    bool font_import_use_options = false;
    float font_white_level = 60;
    std::array<float, 4> font_import_blur_level{200, 400, 600, 800};
    // SCENE_DEFAULTS
    int default_alpha_clear_mode = 2, default_half_height_mode = 1, default_flicker_filter = 2, default_targa3200_internal_keyer = 0, default_text_orientation = 1,
        default_text_object_bbox = 1, default_text_direction = 0, default_camera_aspect = 0, default_animation_style = 0, default_ringing_filter = 1;
    float default_near = 50, default_far = 20000, default_user_aspect = 1.3333334f;
    bool default_path_animation_speed = false, default_path_animation_path = true;
    std::array<float, 4> default_targa3200_channel_priority{10, 20, 30, 40};
    std::array<int, 4> default_targa3200_channel_target{};
    // RENDER_OPTIONS
    int ro_aa = 0, ro_aa_hardware_samples = 4, ro_aa_software_samples = 16, ro_onair_res = 0, ro_onair_demo_mode = 0, ro_onair_full_screen_mode = 0, ro_onair_no_videoout = 0,
        ro_line_aa = 1, ro_ecs = 0, ro_force_sleep = 0, ro_keep_editing_aspect = 0, ro_use_displaylist = 1, ro_use_shaders = 1, ro_use_chromakey = 0, ro_renderwindow_state = 0,
        ro_preshaped_key = 1, ro_dynamic_image_type = 2, ro_auto_key_mode = 0, ro_rgb2yuv_new = 1, ro_rgb2yuv = 1, ro_renderwindow_fsaa = 1;
    bool ro_aa_software_edit = false, ro_aa_software_on_air = false, ro_mask = true, ro_alpha = true, ro_rampler_active = false, ro_hq_anamorphic = false,
         ro_use_nv_frame_counter = true, ro_force_nvpb = false, ro_rgb2yuv_changed = false;
    float ro_rampler_memory = 256;
    std::array<float, 7> chromakey_params{0, 0, 0, 0, 0, 1, 0};
    // FILE_COMPRESSION / CLOCK_FORMATS
    int scene_compress = 1, geom_compress = 1, font_compress = 1, image_compress = 1, archive_compress = 1, material_compress = 1;
    std::array<std::string, 20> clock_format;
    // GENLOCK
    int video_output_genlock = 0, video_output_qfx4k_sdi_active = 0;
    float video_output_h_phase = 0, video_output_v_phase = 0;
    // FTP_DEFAULT
    std::array<std::string, 5> ftp_default_name, ftp_default_user, ftp_default_pass, ftp_default_url;
    // MATROX_CONFIG (CVConfigMatrox): in the order Save writes them
    std::vector<MatroxValue> matrox;

    // gp_SYSTEM->lpOrigDevMode (the host's desktop mode) that the output_system line of a loaded file is read with; not part of the file
    int desktop_width = 1920, desktop_height = 1080;

    Data();  // CONFIGURATION_DATA::CONFIGURATION_DATA 00575A90
    // Set_Output 005661C0 (the host's desktop size is what FULLSCREEN and the USER_DEFINED position styles read: gp_SYSTEM->lpOrigDevMode)
    void set_output(std::string line, int desktop_width = 1920, int desktop_height = 1080);
    // Set_Input 0055C4D0
    void set_input(int channel, std::string line);
    MatroxValue* find_matrox(const std::string& name);
    const MatroxValue* find_matrox(const std::string& name) const;
};

// Load 0055C200: false when the file cannot be opened. Lines are read like fgets(buffer, 255): a longer line is processed in pieces.
bool load(Data& data, const std::filesystem::path& file);
void load_text(Data& data, const std::string& text);
// The engine's step rate, 1 / VID_refresh_rate after Set_Output 005661C0 of the file's output_system: AN_DIRECTOR::Update 439100
// advances current_frame by the retrace-counter delta and its time is current_frame * VID_refresh_rate (get_refreshrate 5E73A0).
// Empty when the file or its output_system is missing, or the period is outside (0, 1).
std::optional<double> output_field_rate(const std::filesystem::path& viz_cfg);
// Save 00563F90: the text the engine writes (every section, always in this order).
std::string save_text(const Data& data);
// false when the file cannot be created (fopen "w").
bool save(const Data& data, const std::filesystem::path& file);

// The engine's own name of the video system (Save's switch, `VIDEO OUTPUT GET`); systems the switch does not name are INACTIVE.
const char* video_system_name(VideoSystem system);

}  // namespace videlicet::cfg

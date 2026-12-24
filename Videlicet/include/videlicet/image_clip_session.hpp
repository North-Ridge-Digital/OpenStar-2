#pragma once
#include "image_clip.hpp"
#include "image_clip_import.hpp"
#include "image_clip_loader.hpp"
#include "image_clip_scan.hpp"
#include "image_clip_selection.hpp"
#include "picture_data.hpp"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace videlicet::runtime {class Instance;}
namespace videlicet::runtime::image_clip {
// FROM=TO prefix mapping for deployment paths (an i2's
// "C:\Program Files\TWC\i2\Data" onto a mounted copy). Not engine behavior:
// everest_config_convert_path only resolves the engine's own roots.
using PathAliases=std::vector<std::pair<std::string,std::filesystem::path>>;
std::filesystem::path apply_path_aliases(std::string_view name,const PathAliases& aliases);

struct DisplayedFrame {
    int index=0;                 // Relative list index selected by the plugin.
    std::filesystem::path path;
    PictureData pixels;          // Base level: the created picture is the owner texture.
    std::optional<std::string> vgr; // Georeference sidecar text, when present.
    // Anim-Dissolve: the MultiTextureBlend shader's output, gl_Color * mix(B, A, fBlend / 100) with A the
    // slot 0 frame and B slot 1, composited on the CPU. `pixels` is then the composite and `index` the
    // key last displayed; otherwise percentage is 100 (slot 0 only).
    bool blended=false;
    float percentage=100;
    int other_index=-1;
};
struct SessionHooks {
    std::function<std::string(std::string_view)> convert_path; // everest_config_convert_path; identity when empty.
    std::function<void(const std::string&)> log;
    // Default: write into the owner container's created picture.
    std::function<void(const DisplayedFrame&)> display;
    // Defaults: TIFF import and a regular-file/.tif(f) check (everest_is_importable_picture).
    ImageImporter importer;
    std::function<bool(const std::filesystem::path&)> is_importable;
    // 10004C70 for the numbered scan; default lists the directory on disk.
    DirectoryLister list_directory;
};
// The live per-container imageClip.evp plugin instance. Method names cite the
// native functions: docs/IMAGE_CLIP_SESSION.md has the recovered state model.
class Session {
public:
    Session(Instance& instance,std::size_t plugin,SessionHooks hooks);
    std::size_t plugin() const {return plugin_;}
    // PLUGIN_LOAD (1000BD50): an active m_iExternalRemote (or thread mode with a
    // saved clip) runs the full load with the saved parameters.
    void load();
    // Pushbutton callback 1000B820: 1 init ("Reinitialize"), 2 play, 3 stop.
    void command(int button);
    // PLUGIN_CHANGED_CALLBACK 1000B4A0 for an already-stored parameter value.
    void changed(const std::string& parameter);
    // PLUGIN_DISPATCHER_CALLBACK 'WPRP' (1000BB10): another plugin hands over an inline VLN command and
    // a base path (m_chBaseClipPath := base_path, sVlnCommand := command, bStringInit and bParseVln := 1)
    // and the clip reloads. No scene or i2 controller path sends it; unit tests only.
    void message_inline(std::string_view text,std::string_view base_path);
    // PLUGIN_EXEC_PER_FIELD 1000AFB0 -> 1000AC80; `retrace` is the field counter.
    void field(std::uint32_t retrace);

    struct Status {
        bool loaded=false;
        int count=0,available_first=0,available_last=-1;
        int current=0,pending=-1,shown=-1,counter=0,hold=0,displayed=-1;
        bool running=false;
        std::size_t displays=0;
        // Anim-Dissolve state: +3610 (blend flag), the MultiTextureBlend `fBlend` parameter, the frame keys
        // of the two texture slots (-1 = empty) and how many times the composite was refreshed.
        bool blend=false;
        float fblend=100;
        int slot_keys[2]{-1,-1};
        std::size_t presents=0;
    };
    const Status& status() const {return status_;}
private:
    struct Frame {std::filesystem::path path;PictureData pixels;std::optional<std::string> vgr;};
    bool init();
    void reset();
    void clamp_parameters();
    // Table slot -> converted path (10005660), key -> converted path (10005710).
    std::optional<std::string> slot_path(std::size_t slot) const;
    std::optional<std::string> key_path(int key) const;
    std::shared_ptr<Frame> import_path(const std::filesystem::path& path);
    std::shared_ptr<Frame> load_frame(int id);
    void display(int id);
    void present();
    void reset_blend();
    void field_mode2(int result,bool stalled);
    void warn_once(const std::string& message);
    int selection();
    bool importable_path(const std::string& path) const;
    void write_back(const FileOptions& before,const FileOptions& after);
    bool build_table(const std::string& path);

    Instance& instance_;
    std::size_t plugin_;
    SessionHooks hooks_;
    FileList files_;
    std::vector<std::size_t> valid_;       // Native +188 frames as list slots (existing, importable).
    int memory_type_=2;
    // Native fields by offset: 876/884/872/880 (selection), 888 ready, 900 hold,
    // 3568/3572/3580 (mode-2 request/swap counters), 912 previous retrace.
    IndexedSelectionState selection_;
    bool ready_=false;
    int hold_=0,counter_=0,pending_=-1,shown_=-1;
    std::uint32_t previous_retrace_=0,last_retrace_=0;
    bool trace_=false;
    // Mode 2 keeps only the frame the worker thread loaded last (slot buffer
    // +2504); modes 0/1 keep every loaded frame. Ids are keys in mode 2 and compact slots in 0/1.
    std::map<int,std::shared_ptr<Frame>> frames_;
    int thread_index_=-1;
    // State the load caches for the worker thread (size, scale flag +840, format +208,
    // raw size +904/+908): later parameter changes do not touch a loaded clip until init.
    OrdinaryLoadOptions load_options_;
    std::optional<std::pair<unsigned,unsigned>> raw_size_;
    std::optional<std::pair<unsigned,unsigned>> size_;
    unsigned format_=0;
    // Anim-Dissolve (+3610 cached m_iBlendImages, +3609 shader resolved, +1448..1464 slot pair,
    // +3612 cached percentage, +3576 slot the next display writes). fBlend is the container's
    // MultiTextureBlend parameter (saved 100 in every corpus scene, 100048B0 resets it to 100).
    bool blend_flag_=false,shader_active_=false;
    BlendState blend_;
    float fblend_=100;
    int slot_target_=0;
    std::shared_ptr<Frame> slot_[2];
    int slot_key_[2]{-1,-1};
    std::shared_ptr<Frame> last_displayed_;
    bool table_=false;                      // +868: the entry table exists (list, inline text or numbered scan)
    Status status_;
    std::vector<std::string> warned_;
};
// imageClip function-plugin indices attached to a container.
std::vector<std::size_t> plugins(const Instance& instance);
}

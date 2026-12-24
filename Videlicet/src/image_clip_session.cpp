#include "videlicet/image_clip_session.hpp"
#include "videlicet/image_clip_frame_selection.hpp"
#include "videlicet/image_clip_update.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/unprojected.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
namespace videlicet::runtime::image_clip {
namespace {
std::string lower(std::string text) {
    std::transform(text.begin(),text.end(),text.begin(),[](unsigned char c){return char(std::tolower(c));});
    return text;
}
std::string read_text(const std::filesystem::path& path,bool& ok) {
    std::ifstream in(path,std::ios::binary);
    ok=bool(in);
    std::ostringstream text;
    if(in) text<<in.rdbuf();
    return text.str();
}
bool flag(const Instance& instance,std::size_t plugin,const char* name,bool fallback=false) {
    if(const auto value=instance.function_bool(plugin,name)) return *value;
    if(const auto value=instance.function_integer(plugin,name)) return *value!=0;
    return fallback;
}
}
std::filesystem::path apply_path_aliases(std::string_view name,const PathAliases& aliases) {
    std::string normalized(name);
    for(auto& c:normalized) if(c=='/') c='\\';
    for(const auto& [from,to]:aliases) {
        std::string prefix=from;
        for(auto& c:prefix) if(c=='/') c='\\';
        while(!prefix.empty() && prefix.back()=='\\') prefix.pop_back();
        if(prefix.empty() || normalized.size()<prefix.size()) continue;
        if(lower(normalized.substr(0,prefix.size()))!=lower(prefix)) continue;
        if(normalized.size()>prefix.size() && normalized[prefix.size()]!='\\') continue;
        auto rest=normalized.substr(prefix.size());
        while(!rest.empty() && rest.front()=='\\') rest.erase(0,1);
        return rest.empty()?to:to/rest;
    }
    return std::filesystem::path(std::string(name));
}
std::vector<std::size_t> plugins(const Instance& instance) {
    std::vector<std::size_t> result;
    // Diagnostic A/B switch (like VIDELICET_DISABLE_FRAME_CACHES): scenes keep their saved empty picture.
    if(std::getenv("VIDELICET_DISABLE_IMAGECLIP")) return result;
    const auto& source=instance.source();
    for(std::size_t p=0;p<source.function_plugins.size();++p)
        if(source.function_plugins[p].name=="imageClip" && source.function_plugins[p].container) result.push_back(p);
    return result;
}

Session::Session(Instance& instance,std::size_t plugin,SessionHooks hooks)
    :instance_(instance),plugin_(plugin),hooks_(std::move(hooks)) {
    if(instance.source().function_plugins.at(plugin).name!="imageClip")
        throw std::invalid_argument("imageClip session requires an imageClip plugin");
    trace_=std::getenv("VIDELICET_IMAGECLIP_TRACE")!=nullptr; // diagnostic: one line per displayed frame
    if(!hooks_.convert_path) hooks_.convert_path=[](std::string_view path){return std::string(path);};
    if(!hooks_.importer) hooks_.importer=[](const std::filesystem::path& path){return import_tiff_frame(path);};
    if(!hooks_.is_importable) hooks_.is_importable=[](const std::filesystem::path& path) {
        // 1000A2A0: stat succeeds and (".vbn" or everest_is_importable_picture). VBN mip
        // chains have a separate reader that is not reconstructed.
        std::error_code error;
        const auto extension=lower(path.extension().string());
        return std::filesystem::is_regular_file(path,error) && (extension==".tif" || extension==".tiff");
    };
    if(!hooks_.list_directory) hooks_.list_directory=list_directory;
    blend_.previous_percentage=-1;
}
void Session::warn_once(const std::string& message) {
    if(std::find(warned_.begin(),warned_.end(),message)!=warned_.end()) return;
    warned_.push_back(message);
    if(hooks_.log) hooks_.log(message);
}
// 10008850: clip state back to "nothing loaded". Native leaves +880 (running) and
// +912 (previous retrace) alone.
void Session::reset() {
    const bool running=selection_.running;
    files_=FileList{};valid_.clear();frames_.clear();thread_index_=-1;
    selection_=IndexedSelectionState{};
    selection_.current=0;                          // +884
    selection_.running=running;
    selection_.backwards=instance_.function_integer(plugin_,"playBack").value_or(0)!=0||
                         instance_.function_bool(plugin_,"playBack").value_or(false); // +872
    ready_=true;hold_=0;                           // +888 = 2, +900 untouched by reset
    counter_=0;pending_=-1;shown_=-1;              // +3568, +3572, +3580
    size_.reset();raw_size_.reset();format_=0;
    table_=false;                                  // +868
    // +1448/+1456 frames -1, ready flags 0, +1464 = 0, +3612 = -1, +3609 = 0, +3610 = m_iBlendImages != 0.
    blend_=BlendState{};blend_.previous_percentage=-1;
    blend_flag_=flag(instance_,plugin_,"m_iBlendImages");
    shader_active_=false;
    slot_target_=0;slot_[0].reset();slot_[1].reset();slot_key_[0]=slot_key_[1]=-1;last_displayed_.reset();
    const auto keep=status_.displays,keep_presents=status_.presents;
    status_=Status{};status_.displays=keep;status_.presents=keep_presents;
    status_.running=running;status_.blend=blend_flag_;status_.fblend=fblend_;
}
void Session::write_back(const FileOptions& before,const FileOptions& after) {
    if(after.base_path!=before.base_path && instance_.function_string(plugin_,"m_chBaseClipPath"))
        instance_.set_function_string(plugin_,"m_chBaseClipPath",after.base_path);
    if(after.start_time!=before.start_time && instance_.function_string(plugin_,"sStartTime"))
        instance_.set_function_string(plugin_,"sStartTime",after.start_time);
    if(after.end_time!=before.end_time && instance_.function_string(plugin_,"sEndTime"))
        instance_.set_function_string(plugin_,"sEndTime",after.end_time);
}
std::optional<std::string> Session::slot_path(std::size_t slot) const {
    const auto entries=files_.entries();
    if(slot>=entries.size()) return std::nullopt;
    // 10005660: base path + stored "/name", then everest_config_convert_path.
    return hooks_.convert_path(files_.options().base_path+entries[slot].name);
}
std::optional<std::string> Session::key_path(int key) const {
    // 10005710: exact-key lookup, base path + stored name, converted.
    return files_.path(key,hooks_.convert_path);
}
bool Session::importable_path(const std::string& path) const {
    return hooks_.is_importable(std::filesystem::path(path));
}
std::shared_ptr<Session::Frame> Session::import_path(const std::filesystem::path& path) {
    // Worker thread body 10009BA0: import the file, require the RAW size to equal the
    // first image's (+904/+908), then convert (+208), crop (+76), scale (+840) and build
    // mips with the state cached at load. The shared loader prepares one contiguous
    // single-frame clip with those cached options (the streaming storage is not needed).
    std::optional<std::pair<unsigned,unsigned>> raw;
    const ImageImporter importer=[&](const std::filesystem::path& file) {
        auto imported=hooks_.importer(file);
        raw=std::make_pair(imported.pixels.width(),imported.pixels.height());
        return imported;
    };
    const std::vector<std::filesystem::path> paths{path};
    const auto prepared=load_ordinary_clip(paths,load_options_,importer);
    if(raw_size_ && raw && *raw!=*raw_size_)
        throw std::runtime_error("Failed To Initialized Images, Images are not in the same size: "+path.string());
    if(!raw_size_ && raw) raw_size_=raw;
    const auto& layout=prepared.layout();
    const auto bytes=prepared.frame(0);
    if(!layout.width || !layout.height || bytes.size()<std::size_t(layout.base_level_bytes))
        throw std::runtime_error("imageClip prepared frame is empty");
    auto frame=std::make_shared<Frame>();
    frame->path=path;
    frame->pixels.set_size(unsigned(layout.width),unsigned(layout.height));
    frame->pixels.set_format(layout.format);
    frame->pixels.write(bytes.first(std::size_t(layout.base_level_bytes)));
    if(size_ && (size_->first!=frame->pixels.width() || size_->second!=frame->pixels.height()))
        throw std::runtime_error("Failed To Initialized Images, Images are not in the same size: "+path.string());
    auto sidecar=path;sidecar.replace_extension(".vgr");
    bool ok=false;
    auto text=read_text(sidecar,ok);
    if(ok) frame->vgr=std::move(text);
    return frame;
}
std::shared_ptr<Session::Frame> Session::load_frame(int id) {
    if(const auto found=frames_.find(id);found!=frames_.end()) return found->second;
    std::filesystem::path path;
    if(memory_type_==2) {
        // The worker thread requests by key (10005710 over the key table).
        const auto named=key_path(id);
        if(!named) throw std::out_of_range("imageClip frame key has no list entry");
        path=*named;
    } else {
        // Memory modes keep the importable frames in a compact array that 100054E0 indexes by table slot.
        if(id<0 || std::size_t(id)>=valid_.size()) throw std::out_of_range("imageClip frame outside the loaded clip");
        path=*slot_path(valid_[std::size_t(id)]);
    }
    auto frame=import_path(path);
    if(memory_type_==2) {frames_.clear();thread_index_=id;} // one slot buffer (+2504)
    frames_[id]=frame;
    return frame;
}
// The numbered scan (100073D0) followed by 1000A2A0's candidate loop with +868 == 0: names built from
// the scanned prefix/number/suffix, kept when the file exists and imports, keys compact 0..n-1.
bool Session::build_table(const std::string& path) {
    const auto scan=scan_numbered(path,hooks_.list_directory);
    if(!scan || scan->count==0) {warn_once("imageClip: no numbered images found beside \""+path+"\"");return false;}
    const auto first_image=instance_.function_integer(plugin_,"m_iFirstImage").value_or(0);
    const auto to_load=instance_.function_integer(plugin_,"m_iNofImagesToLoad").value_or(0);
    auto range=numbered_range(*scan,first_image,to_load);
    if(range.first>range.last+1) range.first=0;     // 1000A2A0: v3 > v4 restarts at 0
    std::vector<std::string> names;
    for(std::int64_t number=range.first;number<std::int64_t(range.last)+1;++number) {
        const auto name=numbered_name(*scan,std::int32_t(number));
        if(importable_path(scan->directory+"/"+name)) names.push_back(name);
    }
    auto options=file_options(instance_,plugin_);
    options.base_path=scan->directory;               // thread mode copies +216 over +108 (iMemoryType 2)
    const auto before=file_options(instance_,plugin_);
    files_.assign_compact(options,std::move(names));
    table_=true;
    write_back(before,files_.options());            // 100073D0 (iMemoryType 2): the directory over +108
    return true;
}
// 10009E70 + 1000B3A0 + 1000A2A0. Returns false where the native routine returns 0 (the caller then
// runs the 10008850 reset).
bool Session::init() {
    reset();
    memory_type_=instance_.function_integer(plugin_,"iMemoryType").value_or(2);
    try {
        load_options_=ordinary_load_options(instance_,plugin_,true);
        load_options_.memory_type=0;
    } catch(const std::exception& error) {
        warn_once(std::string("imageClip: load options: ")+error.what());
        return false;
    }
    auto path=hooks_.convert_path(instance_.function_string(plugin_,"imageLoadFileName").value_or(""));
    const auto inline_text=instance_.function_string(plugin_,"sVlnCommand").value_or("");
    if(flag(instance_,plugin_,"bStringInit") && !inline_text.empty()) {
        // 100078B0: the inline command text is parsed in place of a list file.
        auto options=file_options(instance_,plugin_);
        bool time_data=false;
        try {
            files_.read_inline(inline_text,options,time_data,
                [&](const std::string& candidate){return importable_path(candidate);},parse_time,hooks_.convert_path);
        } catch(const std::exception& error) {warn_once(std::string("imageClip: inline VLN: ")+error.what());return false;}
        table_=true;                                 // 10009E70: +868 = 1
        const auto added=int(files_.entries().size());
        status_.available_first=0;status_.available_last=added-1;   // +232 (reset), +236 = +24 = v42 - 1
        if(instance_.function_integer(plugin_,"endPlay")) instance_.set_function_integer(plugin_,"endPlay",added-1);
        if(instance_.function_integer(plugin_,"startPlay")) instance_.set_function_integer(plugin_,"startPlay",files_.earliest_key());
        write_back(options,files_.options());        // 100078B0: START_TIME / END_TIME lines rewrite sStartTime / sEndTime
        status_.count=files_.valid_keys();           // +188
        if(status_.count==0) return true;            // native returns 1 with nothing to show
        int key=selection();                         // 10006F50 on the new table
        if(key<0) key=status_.count-1;
        if(const auto selected=key_path(key)) {      // 10005710 writes the path over imageLoadFileName
            instance_.set_function_string(plugin_,"imageLoadFileName",*selected);
            path=*selected;
        }
        instance_.set_function_string(plugin_,"sVlnCommand",std::string{}); // *(char *)+160 = 0
    }
    if(path.size()<5) return false;                // strlen(v5) >= 5
    std::string list_text;
    if(path.find(".vln")==std::string::npos) {     // strstr(path, ".vln"): case sensitive
        if(!importable_path(path)) {
            warn_once("imageClip: Fail to load file "+path);
            return false;
        }
        if(!table_ && !build_table(path)) return false;
    } else {
        bool readable=false;
        list_text=read_text(path,readable);
        if(!readable) {warn_once("imageClip: cannot read list "+path);return false;}
        const auto before=file_options(instance_,plugin_);
        try {files_.read(list_text,before,parse_time,hooks_.convert_path);}
        catch(const std::exception& error) {warn_once("imageClip: list "+path+": "+error.what());return false;}
        table_=true;                                 // 10007DD0 ends with +868 = 1
        // 10007DD0 copies BASE_PATH, START_TIME and END_TIME into the parameter strings (+108, +48, +52).
        write_back(before,files_.options());
    }
    const auto entries=files_.entries();
    if(entries.empty()) return false;               // +188 == 0: 10009E70 returns 0
    for(std::size_t i=0;i<entries.size();++i)
        if(importable_path(*slot_path(i))) valid_.push_back(i);
    if(valid_.empty()) {warn_once("imageClip: no readable images listed in "+path);return false;}
    if(valid_.size()!=entries.size())
        warn_once("imageClip: "+std::to_string(entries.size()-valid_.size())+" of "+std::to_string(entries.size())+
                  " listed images are missing or not importable; the rest keep their list positions");
    // 1000A2A0 imports the first valid image for the clip size and format.
    try {
        const auto first=import_path(*slot_path(valid_.front()));
        size_=std::make_pair(first->pixels.width(),first->pixels.height());
        format_=first->pixels.format();
        if(memory_type_!=2) frames_[0]=first;
    } catch(const std::exception& error) {
        warn_once(std::string("imageClip: first image: ")+error.what());
        valid_.clear();frames_.clear();return false;
    }
    if(memory_type_==2) frames_.clear(),thread_index_=-1; // the worker loads on request
    status_.count=int(valid_.size());
    status_.available_first=0;status_.available_last=status_.count-1;
    // 1000A2A0 tail: +20/+24 (startPlay/endPlay) = 0 / count-1.
    if(instance_.function_integer(plugin_,"startPlay")) instance_.set_function_integer(plugin_,"startPlay",0);
    if(instance_.function_integer(plugin_,"endPlay")) instance_.set_function_integer(plugin_,"endPlay",status_.count-1);
    hold_=2;                                        // 10008AD0: +900 = 2
    // 10008AD0: with the blend flag and no texture-map control the container's own MultiTextureBlend
    // shader is resolved (+3609, 10003F70); every corpus scene saves one with fBlend 100.
    shader_active_=blend_flag_ && !flag(instance_,plugin_,"TextureMap");
    status_.loaded=true;status_.hold=hold_;status_.blend=blend_flag_;
    if(trace_ && hooks_.log) // Informational only: keep the warning stream for real problems.
        hooks_.log("imageClip: loaded "+std::to_string(status_.count)+" frames "+std::to_string(size_->first)+"x"+
                   std::to_string(size_->second)+" from "+path+(memory_type_==2?" (thread mode: frames load on demand)":""));
    return true;
}
// Tail shared by 1000B820 / 1000B4A0: clamp the play range and positions to the
// loaded clip (+232 / +236) and rewrite the parameters.
void Session::clamp_parameters() {
    const int first=status_.available_first,last=status_.available_last;
    // +24 endPlay: min(last) then max(first); +20 startPlay and +8 animPos: max(first) then min(last).
    if(auto end=instance_.function_integer(plugin_,"endPlay")) {
        int v=*end;if(v>last) v=last;if(v<first) v=first;
        if(v!=*end) instance_.set_function_integer(plugin_,"endPlay",v);
    }
    for(const char* name:{"startPlay","animPos"}) {
        auto value=instance_.function_integer(plugin_,name);
        if(!value) continue;
        int v=*value;if(v<first) v=first;if(v>last) v=last;
        if(v!=*value) instance_.set_function_integer(plugin_,name,v);
    }
    if(!instance_.function_bool(plugin_,"bTimeMode").value_or(false)) {
        if(auto position=instance_.function_float(plugin_,"m_fAnimPos")) {
            float v=*position;
            if(float(first)>v) v=float(first);
            if(float(last)<v && last>=0) v=float(last);
            if(v!=*position) instance_.set_function_float(plugin_,"m_fAnimPos",v);
        }
    }
}
// 100048B0: the blend position goes back to 100 % (the shader shows slot 0).
void Session::reset_blend() {
    blend_.displayed_percentage=0;                  // +308
    if(!shader_active_) return;                     // +3609 or the ColorMapMgr route (+3668)
    fblend_=100;blend_.previous_percentage=-1;blend_.selected=0;
    status_.fblend=fblend_;
    present();
}
void Session::load() {
    // 1000BD50: a saved thread-mode clip takes the full-load branch; the other
    // branch starts the plugin running (+880 = 1) and loads for m_iExternalRemote.
    const auto clip_type=instance_.function_integer(plugin_,"m_iClipType").value_or(0);
    const int mode=instance_.function_integer(plugin_,"iMemoryType").value_or(2);
    if(!(clip_type!=0 && mode==2)) selection_.running=true;
    if(!init()) reset();
    clamp_parameters();
    status_.running=selection_.running;
}
void Session::command(int button) {
    switch(button) {
        case 1: {                                   // 1000B820 case 1: Reinitialize
            if(!init()) reset();
            if(blend_flag_ && !instance_.function_bool(plugin_,"bTimeMode").value_or(false) &&
               instance_.function_integer(plugin_,"playMode").value_or(0)!=4) reset_blend();
            clamp_parameters();
            break;
        }
        case 2: {                                   // play
            selection_.running=true;
            const bool reverse=instance_.function_integer(plugin_,"playBack").value_or(0)!=0||
                               instance_.function_bool(plugin_,"playBack").value_or(false);
            if(reverse) {
                const int end=instance_.function_integer(plugin_,"endPlay").value_or(0);
                selection_.current=std::min(end,status_.available_last)+1;
                selection_.backwards=true;
            } else {
                const int start=instance_.function_integer(plugin_,"startPlay").value_or(0);
                selection_.current=std::max(start,status_.available_first)-1;
                selection_.backwards=false;
            }
            break;
        }
        case 3: selection_.running=false;break;     // stop
        default: warn_once("imageClip: pushbutton "+std::to_string(button)+" is not reconstructed");break;
    }
    status_.running=selection_.running;
}
void Session::message_inline(std::string_view text,std::string_view base_path) {
    // 1000BB10: base path := a2[1], sVlnCommand := a2[0], bStringInit := 1, bParseVln := 1, then the 1000B820
    // case 1 reload sequence.
    instance_.set_function_string(plugin_,"m_chBaseClipPath",std::string(base_path));
    instance_.set_function_string(plugin_,"sVlnCommand",std::string(text));
    instance_.set_function_bool(plugin_,"bStringInit",true);
    instance_.set_function_integer(plugin_,"bParseVln",1); // registered as an int (0xA8)
    command(1);
}
void Session::changed(const std::string& parameter) {
    static const char* const reload[]{"imageLoadFileName","bTimeMode","standAlone","m_iGeoRef","m_iCropImage",
        "m_iScaleFactorImage","m_iKeepUnder","m_iInternalFormat","m_iBlendImages","TextureMap","m_iLargeClip",
        "iMemoryType","mipMapImages","scaleImages","TextureCompression"};
    const auto external_remote=instance_.function_bool(plugin_,"m_iExternalRemote").value_or(
        instance_.function_integer(plugin_,"m_iExternalRemote").value_or(0)!=0);
    if(parameter=="playMode") {
        const auto mode=instance_.function_integer(plugin_,"playMode").value_or(0);
        if(mode!=0) selection_.running=true;
        if(blend_flag_ && mode!=4) reset_blend();   // case 1: +3610 and playMode != 4 -> 100048B0
    } else if(parameter=="playBack") {
        selection_.backwards=instance_.function_integer(plugin_,"playBack").value_or(0)!=0||
                             instance_.function_bool(plugin_,"playBack").value_or(false);
    } else if(parameter=="bStringInit") {           // case 43: switching it on resets the clip (10008850)
        if(flag(instance_,plugin_,"bStringInit")) reset();
    } else if(parameter=="sStartTime") {            // case 12: +3596 = 100031B0(sStartTime)
        files_.set_start(instance_.function_string(plugin_,"sStartTime").value_or(""));
    } else if(parameter=="sEndTime") {              // case 13: +3600 = 100031B0(sEndTime)
        files_.set_end(instance_.function_string(plugin_,"sEndTime").value_or(""));
    } else if(std::find(std::begin(reload),std::end(reload),parameter)!=std::end(reload)) {
        // 1000B4A0: the reload only runs without m_iExternalRemote; with it the
        // controller reinitializes explicitly through the "init" pushbutton.
        if(!external_remote) {
            if(!init()) reset();
            if(blend_flag_ && !instance_.function_bool(plugin_,"bTimeMode").value_or(false) &&
               instance_.function_integer(plugin_,"playMode").value_or(0)!=4) reset_blend();
        }
    }
    clamp_parameters();
    status_.running=selection_.running;
}
int Session::selection() {
    auto options=frame_selection_options(instance_,plugin_);
    options.blending=blend_flag_;                   // 10006F50 tests the cached +3610, not the live parameter
    options.indexed.first=instance_.function_integer(plugin_,"startPlay").value_or(0);   // +20
    options.indexed.last=instance_.function_integer(plugin_,"endPlay").value_or(0);      // +24
    options.indexed.available_first=status_.available_first;                             // +232
    options.indexed.available_last=status_.available_last;                              // +236
    const BlendPublisher publish=[this](BlendValue value) {fblend_=value.percentage;};
    try {
        const auto before=fblend_;
        const auto result=select_frame(options,selection_,files_,blend_flag_?&blend_:nullptr,
                                       shader_active_?BlendTarget::parameter:BlendTarget::none,publish);
        if(fblend_!=before) status_.fblend=fblend_;
        return result;
    } catch(const std::exception& error) {
        warn_once(std::string("imageClip: selection: ")+error.what());
        return -1;
    }
}
// MultiTextureBlend.frag: gl_FragColor = gl_Color * mix(textureB, textureA, fBlendShader) with the
// plugin's per-field fBlendShader = fBlend * 0.01 (PLUGIN_EXEC_PER_FIELD 10001130). Slot 0 is texture A,
// slot 1 texture B; the material colour is applied by the renderer as for any texture.
void Session::present() {
    if(!status_.loaded && !last_displayed_) return;
    const auto key_of=[&](int slot){return slot_key_[slot];};
    DisplayedFrame shown;
    std::shared_ptr<Frame> frame;
    if(!blend_flag_) {
        frame=last_displayed_;
        if(!frame) return;
        shown.index=status_.displayed;
    } else {
        const auto& a=slot_[0];const auto& b=slot_[1];
        const float f=float(double(fblend_)*0.0099999998);
        if(shader_active_ && a && b && fblend_<100 && a->pixels.width()==b->pixels.width() &&
           a->pixels.height()==b->pixels.height() && a->pixels.format()==b->pixels.format()) {
            const auto sa=a->pixels.pixels(),sb=b->pixels.pixels();
            std::vector<std::uint8_t> bytes(sa.size());
            for(std::size_t i=0;i<bytes.size();++i) {
                const float mixed=float(sb[i])*(1.0f-f)+float(sa[i])*f;
                bytes[i]=std::uint8_t(std::clamp(std::floor(mixed+0.5f),0.0f,255.0f));
            }
            frame=std::make_shared<Frame>(*a);
            frame->pixels.write(bytes);
            shown.blended=true;shown.percentage=fblend_;shown.other_index=key_of(1);
        } else if(shader_active_ && fblend_<100 && (!a || !b)) {
            return;                                 // one slot still empty: its texture content is unknown, leave the picture alone
        } else frame=a;
        if(!frame) return;                          // slot 0 empty at fBlend 100: the texture is untouched
        shown.index=key_of(0);
    }
    shown.path=frame->path;shown.pixels=frame->pixels;shown.vgr=frame->vgr;
    if(hooks_.display) hooks_.display(shown);
    else {
        const auto container=instance_.source().function_plugins[plugin_].container;
        const auto& picture=container?instance_.texture_created_picture(*container):std::shared_ptr<StillPicture>{};
        if(!picture) {warn_once("imageClip: owner container has no created picture to display into");return;}
        FrameUpdateCallbacks callbacks;
        callbacks.object_changed=[]{};
        callbacks.configure_texture=[]{};
        update_frame(*picture,shown.pixels,true,callbacks);
        if(shown.vgr) {
            const auto update=georef::read_clip_vgr(*shown.vgr);
            if(update.value) picture->georeference()=georef::unprojected_record(*update.value);
        }
    }
    ++status_.presents;
    status_.slot_keys[0]=slot_key_[0];status_.slot_keys[1]=slot_key_[1];
}
// 10004550: the frame goes into the texture slot +3576 (both slots become "ready" once the plugin has
// displayed anything with the blend flag set).
void Session::display(int id) {
    try {
        const auto frame=load_frame(id);
        int key=id;
        if(memory_type_!=2) key=files_.entries()[valid_[std::size_t(id)]].time;
        last_displayed_=frame;
        if(blend_flag_) {
            slot_[slot_target_]=frame;slot_key_[slot_target_]=key;
            blend_.ready={true,true};
        }
        ++status_.displays;status_.displayed=id;
        status_.fblend=fblend_;
        present();
        if(trace_ && hooks_.log)
            hooks_.log("imageClip trace: field "+std::to_string(last_retrace_)+" displays frame "+std::to_string(id)+
                       " (animPos "+std::to_string(instance_.function_integer(plugin_,"animPos").value_or(-1))+")");
    } catch(const std::exception& error) {
        warn_once(std::string("imageClip: frame ")+std::to_string(id)+": "+error.what());
    }
}
// 1000AC80 mode-2 branch: a frame is requested from the worker, and the frame
// requested iThreadFrames fields earlier is what reaches the texture.
void Session::field_mode2(int relative,bool stalled) {
    const int thread_frames=instance_.function_integer(plugin_,"iThreadFrames").value_or(0);
    ++counter_;                                     // (*(this+3568))++
    if(counter_>=thread_frames || pending_==-1) {
        if(pending_>-1) {
            if(key_path(pending_)) display(pending_);   // 10005710, then 10004AE0 / blocking 10004B40 and 10004550
            shown_=pending_;pending_=-1;
        }
        if(relative<0) pending_=-1;
        else {
            if(key_path(relative)) {
                try {load_frame(relative);}         // non-blocking 10004B40; the worker finishes before the swap
                catch(const std::exception& error) {warn_once(std::string("imageClip: frame ")+std::to_string(relative)+": "+error.what());}
                if(stalled) display(relative);      // v12: retrace gap > 50 fields loads and shows immediately (+3576 not yet updated)
            }
            pending_=relative;
            slot_target_=int(blend_.selected);      // +3576 = +1464
        }
        counter_=0;
        if(shown_==pending_) {pending_=-1;counter_=0;}
    }
}
void Session::field(std::uint32_t retrace) {
    if(!status_.loaded) return;
    const bool stalled=std::uint32_t(retrace-previous_retrace_)>0x32;
    previous_retrace_=retrace;last_retrace_=retrace;
    const bool time_mode=instance_.function_bool(plugin_,"bTimeMode").value_or(false);
    const int mode=instance_.function_integer(plugin_,"playMode").value_or(0);
    if(!((time_mode || mode!=0 || selection_.running) && ready_ && status_.count>0)) return;
    if(hold_>0) {                                   // +900: fields skipped after a load
        --hold_;status_.hold=hold_;
        // Non-blend: slot +1452 is only set when blending displays; with the blend flag both ready slots
        // are re-displayed (they are never ready this soon after a load).
        return;
    }
    const auto percent_before=fblend_;
    const int result=selection();
    if(fblend_!=percent_before) present();          // the shader parameter moved (per-field fBlendShader)
    if(trace_ && hooks_.log && retrace%30==0)
        hooks_.log("imageClip trace: field "+std::to_string(retrace)+" select "+std::to_string(result)+" current "+
                   std::to_string(selection_.current)+" pending "+std::to_string(pending_)+" counter "+std::to_string(counter_)+
                   " count "+std::to_string(status_.count)+" range "+std::to_string(status_.available_first)+".."+
                   std::to_string(status_.available_last)+" animPos "+
                   std::to_string(instance_.function_integer(plugin_,"animPos").value_or(-1)));
    if(!((result!=-1 || pending_!=-1) &&
         (selection_.current!=result || (memory_type_>=2 && (pending_!=-1 || counter_!=0))))) return;
    selection_.current=result;                      // +884
    const int relative=result-status_.available_first;
    if(memory_type_==2) field_mode2(relative,stalled);
    else {
        // 100054E0: the table slot holding that key, which must lie inside the +188 loaded frames.
        const auto slot=files_.find(relative,false);
        if(slot && *slot<std::size_t(status_.count)) {
            slot_target_=int(blend_.selected);      // +3576 = +1464
            display(int(*slot));
        }
    }
    status_.current=selection_.current;status_.pending=pending_;status_.shown=shown_;
    status_.counter=counter_;status_.running=selection_.running;
}
}

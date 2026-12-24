#include "videlicet/cwm_basemap.hpp"
#include "videlicet/cmr.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/unprojected.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>

namespace videlicet::render {
namespace {
std::string lower(std::string text) {
    std::transform(text.begin(),text.end(),text.begin(),[](unsigned char c){return char(std::tolower(c));});
    return text;
}
std::string file_name(const std::string& path) {
    const auto slash=path.find_last_of("\\/");
    return slash==std::string::npos?path:path.substr(slash+1);
}
std::filesystem::path resolve(const std::string& saved,const std::vector<std::filesystem::path>& directories) {
    std::error_code ec;
    if(saved.empty()) return {};
    if(std::filesystem::is_regular_file(saved,ec)) return saved;
    const auto wanted=lower(file_name(saved));
    for(const auto& directory:directories)
        for(const auto& entry:std::filesystem::directory_iterator(directory,ec))
            if(entry.is_regular_file(ec) && lower(entry.path().filename().string())==wanted) return entry.path();
    return {};
}
// "i2_US_30m_Topo_EC.cmr" -> "i2_US_Enhanced_EC.cmr" in the --maps directories.
std::filesystem::path licensed_fallback(const std::filesystem::path& path,const std::vector<std::filesystem::path>& directories) {
    const auto name=path.filename().string();
    if(name.size()<6 || lower(name.substr(0,3))!="i2_") return {};
    const auto region_end=name.find('_',3);
    if(region_end==std::string::npos) return {};
    const auto candidate=name.substr(0,region_end)+"_Enhanced_EC.cmr";
    if(lower(candidate)==lower(name)) return {};
    return resolve(candidate,directories);
}
// CVizCmrManager keeps one CMRRFileWrapper per path for the process, including
// ones whose open failed (IsCMRValid then keeps returning false).
struct Opened {std::shared_ptr<cmr::File> file;std::string error;};
Opened& open_cached(const std::filesystem::path& path) {
    static std::mutex lock;
    static std::map<std::string,Opened> files;
    std::scoped_lock guard(lock);
    const auto key=std::filesystem::absolute(path).lexically_normal().string();
    auto it=files.find(key);
    if(it==files.end()) {
        Opened opened;
        try {opened.file=std::make_shared<cmr::File>(path);}
        catch(const std::exception& e) {opened.error=e.what();}
        it=files.emplace(key,std::move(opened)).first;
    }
    return it->second;
}
// Open the resolved CMR. A licensed map is read with the owner's licence when one is configured
// (cmr_licence.hpp, --viz-licences); only when it cannot be read (no licence directory, or no valid
// licence for its feature) does it fall back to the region's unencrypted Enhanced map (deployment
// choice, not engine behaviour: viz.exe leaves the texture unchanged).
Opened& open_with_fallback(const std::filesystem::path& path,const std::vector<std::filesystem::path>& directories,
                           std::string* substituted=nullptr) {
    auto* opened=&open_cached(path);
    if(!opened->file && opened->error.starts_with("licensed CMR")) {
        const auto fallback=licensed_fallback(path,directories);
        if(!fallback.empty()) {
            auto& substitute=open_cached(fallback);
            if(substitute.file) {
                if(substituted) *substituted=fallback.filename().string();
                opened=&substitute;
            }
        }
    }
    return *opened;
}
struct Plugin {
    runtime::Instance& instance;
    std::size_t index;
    bool flag(const char* name) const {
        if(const auto b=instance.function_bool(index,name)) return *b;
        if(const auto i=instance.function_integer(index,name)) return *i!=0;
        return false;
    }
    std::int32_t integer(const char* name,std::int32_t fallback) const {
        if(const auto i=instance.function_integer(index,name)) return *i;
        if(const auto b=instance.function_bool(index,name)) return std::int32_t(*b);
        return fallback;
    }
    float real(const char* name) const {return instance.function_float(index,name).value_or(0);}
};
// CVizCmrManager::IsCMRValid + GetCMRBBox on the plugin's current CMR path.
std::optional<cmr::Bbox> valid_box(const Plugin& p,const std::vector<std::filesystem::path>& directories) {
    const auto path=resolve(p.instance.function_string(p.index,"CMR").value_or(""),directories);
    if(path.empty()) return std::nullopt;
    auto& opened=open_with_fallback(path,directories);
    if(!opened.file) return std::nullopt;
    return cmr::update_box(opened.file->header());
}
// getLocalCmr 10004840 for one CWMClient, with the plugin's current values.
std::optional<std::string> get_local_cmr(runtime::Instance& instance,std::size_t plugin,
                                         const std::vector<std::filesystem::path>& map_directories,
                                         std::vector<std::string>* notes=nullptr) {
    const auto& source=instance.source();
    const auto container=*source.function_plugins[plugin].container;
    const Plugin p{instance,plugin};
    const auto name=source.containers[container].name;
    const auto saved=instance.function_string(plugin,"CMR").value_or("");
    const auto path=resolve(saved,map_directories);
    if(path.empty())
        return name+": CWMClient basemap CMR \""+saved+"\" not found (use --maps <directory>); texture unchanged";
    std::string substituted;
    auto& opened=open_with_fallback(path,map_directories,&substituted);
    if(!opened.file)
        return name+": CWMClient basemap CMR \""+path.string()+"\" not valid: "+opened.error+"; texture unchanged";
    if(!substituted.empty() && notes)
        notes->push_back(name+": CWMClient basemap CMR \""+path.filename().string()+"\" cannot be read ("+open_cached(path).error+"); substituting \""+substituted+"\"");
    const auto box=cmr::update_box(opened.file->header());
    const float latitude=p.real("CmrLat");
    const float longitude=p.real("CmrLon");
    // getCmr 10004A60: width converted by GlobalUnitsToDegrees 100016A0.
    const float width=cmr::global_units_to_degrees(p.integer("CmrSizeUnits",0),latitude,p.real("CmrWidth"));
    const auto request=cmr::make_request(box,longitude,latitude,width,
                                         p.integer("textureWidth",0),p.integer("textureHeight",0));
    if(!request) // GetCMRRequest failed: only SCENE::redraw.
        return name+": CWMClient CMR request refused (center outside \""+path.filename().string()+"\" or invalid size); texture unchanged";
    const auto& picture=instance.texture_created_picture(container);
    if(!picture) return name+": CWMClient owner has no created picture; CONTAINER::create_texture path not reconstructed";
    std::vector<std::uint8_t> pixels;
    try {pixels=cmr::image_from_cmr(*opened.file,*request);}
    catch(const std::exception& e) {
        // GetImageFromCMR failed: CONTAINER::delete_texture + IMAGE::delete_image.
        // An owner that never had pixels already draws as the texture-less
        // empty picture; removing an existing texture is not modelled.
        if(picture->original().has_data())
            return name+": CWMClient CMR image read failed ("+e.what()+"); texture deletion not reconstructed";
        return name+": CWMClient CMR image read failed: "+e.what()+"; drawing without a texture";
    }
    // getLocalCmr: IMAGE::createImage(w,h,GL_RGBA) filled by GetImageFromCMR,
    // then TEXTURE::set_image. The owner's created picture takes the same
    // size, format, pixels and georef instead of being swapped for a new IMAGE.
    picture->set_format(0x1908,[]{});
    picture->set_size(unsigned(request->width),unsigned(request->height),[]{});
    picture->original().write(pixels);
    picture->georeference()=georef::unprojected_record({request->west,request->east,request->south,request->north});
    auto mapping=instance.texture_mapping(container).value_or(
        source.containers[container].texture_state.value_or(scene::Container::TextureState{}));
    mapping.wrap=0x2900;   // set_wrap_type GL_CLAMP
    mapping.type=2;        // set_map_type 2
    mapping.optimize=1;    // TEXTURE_OPTIMIZE_QUALITY
    mapping.compression=p.integer("texCompress",0);
    instance.set_texture_mapping(container,mapping);
    instance.set_texture_quality(container,std::uint32_t((p.integer("texQuality",0)!=0)+2));
    return std::nullopt;
}
// GlobalConvertUnitsToUnits 100056B0 (1 km, 2 statute miles, 3 nautical miles).
std::optional<float> convert_units(std::int32_t from,std::int32_t to,float latitude,float value) {
    if(from==to) return value;
    if(to==0) return cmr::global_units_to_degrees(from,latitude,value);
    if(from==0) return std::nullopt; // GlobalDegreesToUnits: not reconstructed
    if(from==1) {if(to==2) return float(value*0.6213700175285339);if(to==3) return float(value*0.5399559736251831);return value;}
    if(from==2) {if(to==1) return float(value*1.609344005584717);if(to==3) return float(value*0.8689759969711304);return value;}
    if(from==3) {if(to==1) return float(value*1.851999998092651);if(to==2) return float(value*1.150769948959351);}
    return value;
}
}

std::vector<std::string> apply_cwm_basemaps(runtime::Instance& instance,
                                            const std::vector<std::filesystem::path>& map_directories) {
    std::vector<std::string> diagnostics;
    const auto& source=instance.source();
    for(std::size_t plugin=0;plugin<source.function_plugins.size();++plugin) {
        const auto& record=source.function_plugins[plugin];
        if(record.name!="CWMClient" || !record.container) continue;
        const Plugin p{instance,plugin};
        // GetMapOnLoad: not frozen, not linked, and on air only without ExternalControl.
        if(!p.flag("UseCmr") || p.flag("freeze") || p.flag("IsLinked") || p.flag("ExternalControl")) continue;
        const auto& picture=instance.texture_created_picture(*record.container);
        if(picture && picture->original().has_data()) continue; // already loaded
        // With an invalid CMR, GetMapOnLoad only redraws: the saved empty picture stays.
        if(auto diagnostic=get_local_cmr(instance,plugin,map_directories,&diagnostics))
            diagnostics.push_back(*diagnostic+(diagnostic->ends_with("texture unchanged")?"; drawing the saved empty picture":""));
    }
    return diagnostics;
}

std::optional<std::string> cwm_get_cmr(runtime::Instance& instance,std::size_t plugin,
                                       const std::vector<std::filesystem::path>& map_directories) {
    return get_local_cmr(instance,plugin,map_directories);
}

std::optional<CwmView> cwm_view(runtime::Instance& instance,std::size_t plugin,
                                const std::vector<std::filesystem::path>& map_directories,std::string* diagnostic) {
    const Plugin p{instance,plugin};
    const auto fail=[&](std::string text)->std::optional<CwmView> {if(diagnostic) *diagnostic=std::move(text);return std::nullopt;};
    const auto saved=instance.function_string(plugin,"CMR").value_or("");
    const auto path=resolve(saved,map_directories);
    if(path.empty()) return fail("CWMClient basemap CMR \""+saved+"\" not found (use --maps <directory>)");
    auto& opened=open_with_fallback(path,map_directories);
    if(!opened.file) return fail("CWMClient basemap CMR \""+path.string()+"\" not valid: "+opened.error);
    const auto box=cmr::update_box(opened.file->header());
    const float latitude=p.real("CmrLat");
    const float longitude=p.real("CmrLon");
    const float width=cmr::global_units_to_degrees(p.integer("CmrSizeUnits",0),latitude,p.real("CmrWidth"));
    const auto request=cmr::make_request(box,longitude,latitude,width,p.integer("textureWidth",0),p.integer("textureHeight",0));
    if(!request) return fail("CWMClient CMR request refused");
    return CwmView{request->west,request->east,request->south,request->north,request->width,request->height};
}

std::vector<std::string> cwm_changed(runtime::Instance& instance,std::size_t plugin,const std::string& parameter,
                                     std::optional<std::int32_t> previous,
                                     const std::vector<std::filesystem::path>& map_directories) {
    std::vector<std::string> diagnostics;
    const Plugin p{instance,plugin};
    // OnChanged returns at once while frozen (varid 50 aside).
    if(p.flag("freeze")) return diagnostics;
    if(parameter=="textureWidth" || parameter=="textureHeight" || parameter=="lockAspect") {
        // Case 5 re-derives aspectRatio; cases 6/7 re-lock the other side and
        // re-request the map, only while lockAspect is set.
        if(parameter=="lockAspect" || p.flag("lockAspect"))
            diagnostics.push_back("CWMClient "+parameter+" with lockAspect: aspect re-lock/getMap not reconstructed");
        return diagnostics;
    }
    const auto check_bbox=[&]{
        // checkCMRbb 10004AC0: re-center a coordinate that left the CMR box.
        if(!p.flag("UseCmr")) return;
        const auto box=valid_box(p,map_directories);
        if(!box) return;
        const float latitude=p.real("CmrLat"),longitude=p.real("CmrLon");
        if(box->south>latitude || box->north<latitude) instance.set_function_float(plugin,"CmrLat",(box->north+box->south)*0.5f);
        if(box->west>longitude || box->east<longitude) instance.set_function_float(plugin,"CmrLon",0.5f*(box->east+box->west));
    };
    // m_bCmrValid is recomputed on UseCmr/CMR (57/58) and read by checkCMRbb;
    // valid_box() re-evaluates it from the current path each time.
    if(parameter=="UseCmr" || parameter=="CMR" || parameter=="CmrLon" || parameter=="CmrLat" || parameter=="CmrWidth")
        check_bbox();
    else if(parameter=="CmrSizeUnits") {
        // Case 61: CmrWidth converted from the previous units to the new ones.
        const auto from=previous.value_or(p.integer("CmrSizeUnits",0)),to=p.integer("CmrSizeUnits",0);
        if(const auto width=convert_units(from,to,p.real("CmrLat"),p.real("CmrWidth")))
            instance.set_function_float(plugin,"CmrWidth",*width);
        else diagnostics.push_back("CWMClient CmrSizeUnits from degrees: GlobalDegreesToUnits not reconstructed");
    }
    return diagnostics;
}

std::vector<std::string> i2map_get_cmr(runtime::Instance& instance,std::size_t plugin,
                                       const std::vector<std::filesystem::path>& map_directories,
                                       double aspect,int output_width,int output_height) {
    std::vector<std::string> diagnostics;
    const auto& source=instance.source();
    const auto& record=source.function_plugins.at(plugin);
    // SCENE::get_function "3DMapSetting" and its window percentages.
    std::optional<std::size_t> settings;
    for(std::size_t i=0;i<source.function_plugins.size();++i)
        if(source.function_plugins[i].name=="3DMapSetting" && !instance.removed(source.function_plugins[i].container.value_or(0))) {settings=i;break;}
    std::optional<std::size_t> client;
    for(std::size_t i=0;i<source.function_plugins.size();++i)
        if(source.function_plugins[i].name=="CWMClient" && source.function_plugins[i].container==record.container) {client=i;break;}
    if(!settings || !client || output_width<=0 || output_height<=0) {
        // Any failed lookup skips the whole button (no SET, no getCmr).
        diagnostics.push_back("I2Map getCmr: missing 3DMapSetting, local CWMClient or output size; nothing done");
        return diagnostics;
    }
    const auto width_percents=double(instance.function_float(*settings,"windowWidthPercents").value_or(0));
    const auto height_percents=double(instance.function_float(*settings,"windowHeightPercents").value_or(0));
    const double lat=instance.function_float(plugin,"CmrLat").value_or(0);
    const double lon=instance.function_float(plugin,"CmrLon").value_or(0);
    const double nmiles=instance.function_float(plugin,"CmrWidth").value_or(0);
    constexpr double rad=0.0174533; // the plugin's degree constant
    const auto nautical_to_degrees=[&](double at,double n){return n/(60.075*std::cos(at*rad));};
    const auto degrees_to_nautical=[&](double at,double d){return d*60.075*std::cos(at*rad);};
    const auto map_to_image=[&](double y,double scale){return std::log(std::tan(y*rad/2.0+0.7853981633974483))/rad*scale;};
    const auto image_to_map=[&](double y,double scale){
        const double v=std::atan(std::exp(y/scale*rad));
        return (v-0.7853981633974483+v-0.7853981633974483)/rad;
    };
    const auto round_up=[](int size){return size%4!=0?size+4-size%4:size;}; // RoundUpTexture 10002090
    const double deg=nautical_to_degrees(lat,nmiles*0.5);
    const double left=lon-deg,right=lon+deg;
    double scale_xy=width_percents*float(aspect)/height_percents;
    const double map_width=right-left;
    const double image_aspect=1.0/scale_xy;
    double map_scale,v_offset;
    // The binary tests 1 > image_aspect (fld1; fcomp; test ah,41h) with the
    // branches in this order; only a NaN aspect tells it from >= 1 (it takes
    // the 360/dLon branch). VizTwcPlugins VIZMAPS_PLUGINS.md item 4.
    if(1.0>image_aspect) {map_scale=360.0/image_aspect/map_width;v_offset=180.0;}
    else {map_scale=360.0/map_width;v_offset=180.0*image_aspect;}
    const double center_y=map_to_image(lat,map_scale);
    const double bottom=image_to_map(center_y-v_offset,map_scale);
    const double top=image_to_map(center_y+v_offset,map_scale);
    const double center_lon=(right-left)/2.0+left;
    const double center_lat=(top-bottom)/2.0+bottom;
    const float horizontal=float(degrees_to_nautical(center_lat,right-left));
    scale_xy=(right-left)/(top-bottom);
    const int texture_width=round_up(int(width_percents*double(output_width)/100.0));
    const int texture_height=round_up(int(width_percents*double(output_width)/scale_xy/100.0));
    // Each FUNCTION::set runs CWMClient's changed callback, then getCmr is pressed.
    const auto changed=[&](const char* name,std::optional<std::int32_t> previous) {
        for(auto& d:cwm_changed(instance,*client,name,previous,map_directories)) diagnostics.push_back(std::move(d));
    };
    instance.set_function_integer(*client,"textureWidth",texture_width);changed("textureWidth",std::nullopt);
    instance.set_function_integer(*client,"textureHeight",texture_height);changed("textureHeight",std::nullopt);
    instance.set_function_float(*client,"CmrLon",float(center_lon));changed("CmrLon",std::nullopt);
    instance.set_function_float(*client,"CmrLat",float(center_lat));changed("CmrLat",std::nullopt);
    const Plugin c{instance,*client};
    const auto old_units=c.integer("CmrSizeUnits",0);
    instance.set_function_integer(*client,"CmrSizeUnits",3);changed("CmrSizeUnits",old_units);
    instance.set_function_float(*client,"CmrWidth",horizontal);changed("CmrWidth",std::nullopt);
    if(auto diagnostic=cwm_get_cmr(instance,*client,map_directories)) diagnostics.push_back(*diagnostic);
    return diagnostics;
}
}

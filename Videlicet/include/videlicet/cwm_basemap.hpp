#pragma once
#include "videlicet/runtime.hpp"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace videlicet::render {
// CWMClient OnLoad 1000EB60 / GetMapOnLoad 1000E950 with UseCmr: fill each
// owner's texture from its local Curious CMR (getLocalCmr 10004840). Scenes
// store the i2's own path (C:\CMRs\..., D:\TWC\Data\Maps\...); it is used as
// given when it exists, otherwise its file name is looked up in map_directories.
// Returns one diagnostic per basemap that stays unfilled, with the reason.
std::vector<std::string> apply_cwm_basemaps(runtime::Instance& instance,
                                            const std::vector<std::filesystem::path>& map_directories);

// CWMClient OnCommand(2) 1000E250 -> getCmr 10004A60 -> getLocalCmr 10004840, with
// the plugin's current values. Returns a diagnostic when the texture is not filled.
std::optional<std::string> cwm_get_cmr(runtime::Instance& instance,std::size_t plugin,
                                       const std::vector<std::filesystem::path>& map_directories);
// The geographic window and texture size getLocalCmr 10004840 would request for this CWMClient:
// the georeference lon/lat box (api__georef_getLonLatBBox) and image size the road-label cutter
// reads. Needs only the CMR header, not its tiles.
struct CwmView {double west=0,east=0,south=0,north=0;int width=0,height=0;};
std::optional<CwmView> cwm_view(runtime::Instance& instance,std::size_t plugin,
                                const std::vector<std::filesystem::path>& map_directories,std::string* diagnostic=nullptr);
// CWMClient OnChanged 1000E3F0 for the parameters the i2 controller and I2Map set:
// lockAspect/textureWidth/textureHeight (5..7) and the CMR lane UseCmr..CmrWidth
// (57..62). `previous` is the parameter's value before the SET (CmrSizeUnits needs it).
std::vector<std::string> cwm_changed(runtime::Instance& instance,std::size_t plugin,const std::string& parameter,
                                     std::optional<std::int32_t> previous,
                                     const std::vector<std::filesystem::path>& map_directories);
// I2Map OnCommand(2) 10002550 (the getCmr push button). `aspect` and the output
// size are EVEREST::get_aspect / get_out_renderer_size.
std::vector<std::string> i2map_get_cmr(runtime::Instance& instance,std::size_t plugin,
                                       const std::vector<std::filesystem::path>& map_directories,
                                       double aspect,int output_width,int output_height);
}

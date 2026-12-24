#include "videlicet/render.hpp"
#include "videlicet/surface.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace videlicet::render {
std::vector<std::string> TemoImageSession::update(const std::filesystem::path& pool,FrameResources::DecodedAssets* assets) {
    std::vector<std::string> warnings;
    const auto& source=instance_.source();
    for(std::size_t index=0;index<source.function_plugins.size();++index) {
        const auto& plugin=source.function_plugins[index];
        // FUNC_PLUGIN::Load 5C3CB0 stores 1502 at +41; execute 5C2E20 gates it.
        if(plugin.name!="Temo" || !plugin.stored_flag) continue;
        try {
            if(!plugin.container) throw std::runtime_error("scene-owned Temo dispatch pending");
            const auto owner=*plugin.container;
            const auto& container=source.containers.at(owner);
            if(!container.geometry_kind) throw std::runtime_error("Temo without owner geometry pending");
            const auto& reference=instance_.texture_image(owner);
            if(!reference.starts_with("IMAGE*")) throw std::runtime_error("Temo requires a local static image binding");
            const auto path=std::filesystem::absolute(pool/"IMAGE"/(reference.substr(6)+".peak")).lexically_normal();
            auto dimensions=dimensions_.find(path.string());
            if(dimensions==dimensions_.end()) {
                std::array<unsigned,2> size;
                if(assets) {
                    const auto& image=load_pool_image(*assets,pool,reference);
                    size={image.width,image.height};
                } else {
                    const auto image=decode_image(peak::load(path));
                    size={image.width,image.height};
                }
                dimensions=dimensions_.emplace(path.string(),size).first;
            }
            const auto integer=[&](const char* name) {
                const auto value=instance_.function_integer(index,name);
                if(!value) throw std::runtime_error(std::string("missing Temo integer parameter: ")+name);
                return *value;
            };
            const int horizontal=integer("no_horizontal"),vertical=integer("no_vertical"),show=integer("show_tile");
            const auto [width,height]=dimensions->second;
            const auto tile=surface::tile_sheet(width,height,horizontal,vertical,show);
            if(!std::isfinite(tile.height) || double(tile.height)>std::numeric_limits<unsigned>::max())
                throw std::runtime_error("invalid Temo image-geometry height");
            auto& state=states_[index];
            // Original tables persist. In particular, Y is rebuilt only when
            // vertical count changes, not on every image/aspect change.
            if(state.horizontal!=horizontal) {
                state.x.clear();
                for(int column=0;column<horizontal;++column)
                    state.x.push_back(surface::tile_sheet(width,height,horizontal,vertical,column+1).map_x);
                state.horizontal=horizontal;
            }
            if(state.vertical!=vertical) {
                state.y.clear();
                for(int row=0;row<vertical;++row)
                    state.y.push_back(surface::tile_sheet(width,height,horizontal,vertical,row*horizontal+1).map_y);
                state.vertical=vertical;
            }
            // Image geometry uses Temo's set_texture_image_size fallback; it
            // rebuilds the quad, not the source pixels. Preserve other mapping state.
            auto mapping=instance_.texture_mapping(owner).value_or(container.texture_state.value_or(scene::Container::TextureState{}));
            mapping.scale_x=mapping.scale_y=float(horizontal);
            mapping.x=state.x[tile.tile%unsigned(horizontal)];
            mapping.y=state.y[tile.tile/unsigned(horizontal)];
            mapping.quality=instance_.texture_quality(owner); // mapping writes must not reset shared image quality
            // 5E9A20 get_objectid_local("GEOM") is invalid only for image
            // geometry. PLUGIN_INIT_FUNCTION's geom.local() runs inside the same
            // 5C2E20 call as the first field, so other geometry is already valid
            // and Temo.cc's Rectangle width/height write is never reached.
            if(container.geometry_kind==3) instance_.set_image_size(owner,100,static_cast<unsigned>(tile.height));
            instance_.set_texture_mapping(owner,mapping);
        } catch(const std::exception& error) {
            warnings.push_back("Temo plugin "+std::to_string(index)+": "+error.what());
        }
    }
    return warnings;
}
}

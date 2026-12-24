#pragma once
#include "picture_data.hpp"
#include "picture_geometry.hpp"
#include "picture_texture_handles.hpp"
#include "object_change.hpp"
#include "object_registry.hpp"
#include "object_references.hpp"
#include "picture_pool_membership.hpp"
#include "picture_load_policy.hpp"
#include "scene.hpp"
#include <functional>
#include <limits>
#include <memory>
#include <optional>

namespace videlicet::runtime {
// Ordinary PICTURE owner, not a decoded-image DTO. No provider,
// automatic GL destruction is represented; pool membership is a weak link.
class StillPicture {
public:
    explicit StillPicture(bool capability0,std::shared_ptr<ObjectRegistry> registry={}):handles_(capability0),registry_(std::move(registry)) {
        if(registry_) system_number_=registry_->insert(this);
    }
    ~StillPicture() {if(registry_)registry_->erase(system_number_,this);}
    // -1 denotes an explicitly unregistered diagnostic owner, not a Viz ID.
    std::int32_t system_number() const {return system_number_;}
    std::int16_t reference_count() const {return references_.value();}
    std::uint64_t negative_reference_releases() const {return references_.negative_releases();}
    bool closed() const {return closed_;}
    const std::string& location() const {return location_;}
    void set_location(std::string value) {location_=std::move(value);}
    const std::string& name() const {return name_;}
    void set_name(std::string value) {name_=std::move(value);}
    bool has_icon() const {return has_icon_;}
    void set_has_icon(bool value) {has_icon_=value;}
    void create_reference() {if(closed_)throw std::logic_error("reference to closed pool image");references_.create();}
    std::int16_t release_reference() noexcept {
        const auto count=references_.release();
        // Poolpool::delete_reference 616FF0 does this before its type dispatch,
        // including when IMAGE auto-free is disabled.
        if(count==0) {
            change_.set_parent(nullptr);
            if(!closed_)if(auto pool=pool_.lock())pool->last_reference(*this);
        }
        return count;
    }
    void adopt_saved_system_number(std::int32_t value) {
        if(!registry_ || closed_) throw std::logic_error("saved image ID requires a live engine registry owner");
        system_number_=registry_->adopt_saved_id(system_number_,value,this);
    }
    // 5EE370 allocation/state kernel. Optional engine registry supplies identity;
    // pool membership/location remain separate from this owned-resource factory.
    static std::shared_ptr<StillPicture> create_api_image(unsigned width,unsigned height,unsigned format,bool capability0=false,std::shared_ptr<ObjectRegistry> registry={}) {
        auto picture=std::make_shared<StillPicture>(capability0,std::move(registry));
        picture->set_free_policy(false,false);picture->set_is_db(false);
        picture->set_format(format,[]{});picture->set_size(width,height,[]{});
        return picture;
    }
    StillPicture(const StillPicture&)=delete;
    StillPicture& operator=(const StillPicture&)=delete;
    PictureData& original() {return original_;}
    const PictureData& original() const {return original_;}
    // PICTURE setters 5B92C0 / 5B92F0 are not bare PICTURE_DATA writes:
    // changed(), then Set_Redefine (which publishes a second change).
    void set_size(unsigned width,unsigned height,const std::function<void()>& object_changed) {
        if(!object_changed) throw std::invalid_argument("missing picture change propagation");
        original_.set_size(width,height);change_.changed();set_redefine(quality_,object_changed);
    }
    void set_format(unsigned format,const std::function<void()>& object_changed) {
        if(!object_changed) throw std::invalid_argument("missing picture change propagation");
        original_.set_format(format);change_.changed();set_redefine(quality_,object_changed);
    }
    // Owned image metadata. API callback/change-ID publication remains separate.
    std::optional<scene::Georeference>& georeference() {return georeference_;}
    const std::optional<scene::Georeference>& georeference() const {return georeference_;}
    PictureData& prepared() {return prepared_;}
    const PictureData& prepared() const {return prepared_;}
    PictureTextureHandles& texture_handles() {return handles_;}
    const PictureTextureHandles& texture_handles() const {return handles_;}
    ObjectChange& change_state() {return change_;}
    const ObjectChange& change_state() const {return change_;}
    PictureGeometry geometry() const {
        const auto dimension=[](unsigned value) {
            if(value>unsigned(std::numeric_limits<std::int32_t>::max()))
                throw std::invalid_argument("picture dimension exceeds signed getter range");
            return static_cast<std::int32_t>(value);
        };
        auto result=policy_;
        result.original={dimension(original_.width()),dimension(original_.height())};
        result.texture={dimension(prepared_.width()),dimension(prepared_.height())};
        return result;
    }
    void select_optimization(bool capability11) {policy_.select_optimization(capability11,false);}
    int quality() const {return quality_;}
    void set_quality(int value) {quality_=value;} // 5B4E20, ordinary branch; no Set_Redefine.
    int requested_optimization() const {return policy_.requested_optimization;}
    int compression() const {return compression_;}
    void set_compression(int value) {if(allow_compression_) compression_=value==2?3:value;}
    // Saved-image compression is distinct from texture upload compression.
    int compression_level() const {return compression_level_;}
    bool set_compression_level(int value); // 5B5040, ordinary image branch.
    void create_compression(); // 5B50E0; retains same-mode nonempty cache.
    PictureAttribution& attribution() {return attribution_;}
    const PictureAttribution& attribution() const {return attribution_;}
    std::vector<std::uint8_t> save_tags(); // Ordinary/non-video 5B8E70.
    std::vector<std::uint8_t> save_file_bytes(unsigned container_compression);
    // 5BB440 load completion: an explicit non-4 mode locks later overrides.
    void apply_loaded_compression(int mode) {
        compression_level_=mode;
        if(mode!=4) {compression_=mode;allow_compression_=false;}
    }
    void apply_load_policy(const PictureLoadPolicy& policy) {
        apply_loaded_compression(policy.compression_mode);
        free_forced_=policy.force_free;
        saved_compressed_=policy.saved_compressed;
        attribution_=policy.attribution;
    }
    const PictureCompressedData& saved_compressed() const {return saved_compressed_;}
    void set_is_db(bool value) {is_db_=value;} // OBJECTBASE 401070; Pool 6116B0/6116F0.
    bool is_db() const {return is_db_;}
    void set_color_quality(int value) {color_quality_=value;}
    int color_quality() const {
        if(!color_quality_) throw std::runtime_error("picture color quality not initialized by attachment/load");
        return *color_quality_;
    }
    void rebuild_texture() {policy_.rebuild();} // 5B7940; no implicit record invalidation.
    // _api__rebuild_texture 5FEDB0: rebuild, redefine_texture (5FA770), then
    // OBJECTBASE::set_changed. Unlike Set_Redefine this does not change target.
    void rebuild_from_api(const std::function<void()>& object_changed) {
        if(!object_changed) throw std::invalid_argument("missing picture change propagation");
        rebuild_texture();handles_.mark_all_for_redefinition();change_.changed();object_changed();
    }
    void set_stored_scale(float x,float y) {policy_.stored_scale={x,y};}
    const PictureData& definition_data(int quality) const {
        return policy_.definition_source(quality)==PictureGeometry::Source::original?original_:prepared_;
    }
    const PictureData& texture_data() const {
        return policy_.data_source()==PictureGeometry::Source::original?original_:prepared_;
    }
    bool force_free_pixel_data() const {return free_forced_;}
    // 5B83A0: dirty records, target, then OBJECTBASE change propagation.
    // Callback observes the completed state transition; no implied pixel rebuild.
    void set_redefine(int quality,const std::function<void()>& object_changed) {
        if(!object_changed) throw std::invalid_argument("missing picture change propagation");
        handles_.mark_all_for_redefinition();
        target_=quality==6?0x8513u:0x0de1u;
        change_.changed();
        object_changed();
    }
    unsigned target() const {return target_;}
    // 6686B0 ordinary storage. Default +DC=true, +DD=false.
    void set_free_policy(bool normal,bool forced) {free_normal_=normal;free_forced_=forced;}
    void free_pixel_data() {
        if(!free_normal_ && !free_forced_) return;
        if(original_.has_data()) original_.release_data();
        if(prepared_.has_data()) prepared_.release_data();
        saved_compressed_.release();
    }
private:
    friend class ImagePoolState;
    void release_destroyed_pixels() {
        original_.release_data();prepared_.release_data();saved_compressed_.release();
    }
    void retire_from_pool() {
        closed_=true;pool_.reset();change_.set_parent(nullptr);
        if(registry_)registry_->erase(system_number_,this);
        release_destroyed_pixels();
    }
    PictureData original_,prepared_;
    std::optional<scene::Georeference> georeference_;
    PictureCompressedData saved_compressed_;
    PictureAttribution attribution_;
    PictureGeometry policy_=PictureGeometry::constructed_picture();
    PictureTextureHandles handles_;
    ObjectChange change_;
    unsigned target_=0x0de1;
    bool free_normal_=true,free_forced_=false;
    int quality_=3,compression_=3,compression_level_=4;
    bool allow_compression_=true;
    bool is_db_=false;
    // No constructor write to +B0 has been established; do not invent one.
    std::optional<int> color_quality_;
    std::shared_ptr<ObjectRegistry> registry_;
    std::int32_t system_number_=-1;
    ObjectReferences references_;
    std::weak_ptr<PicturePoolMembership> pool_;
    std::string location_,name_;
    bool has_icon_=false,closed_=false;
};
}

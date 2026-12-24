#pragma once
#include "videlicet/runtime.hpp"
#include <array>
#include <optional>
#include <string>
#include <vector>
// ImageLink.evp (Vizrt function plugin): every field, the image of the plugin
// container's texture is given to the textures of up to ten linked
// containers. Evidence and semantics: docs/IMAGE_LINK.md.
namespace videlicet::runtime::image_link {
// Stored (active) container ImageLink instances, in plugin order.
std::vector<std::size_t> plugins(const Instance& instance);
// The container a container_N value names. The saved form "T0/1/1/2/1" is the
// one FUNC_PLUGIN::execute_load 5C3A80 converts through
// SCENETREE::get_node_from_string 65B7B0 (T<n> = geometry levels up; only T0,
// the plugin's own tree, exists here). Other values are the plugin's own
// lookup 100013E6: "#<id>" (Videlicet container index here, no object-id
// space) or a name, api__get_objectid(name,"",2) 5E9680 =
// SCENETREE::search_for_container_name 65B470 below the plugin container
// ("$"-separated levels). Empty or unresolved: no link.
std::optional<std::size_t> resolve_link(const Instance& instance,std::size_t owner,const std::string& value);

class Session {
public:
    Session(Instance& instance,std::size_t plugin);
    std::size_t plugin() const {return plugin_;}
    // sub_10001119(1): pushbutton 1 "Initialize" and PLUGIN_CHANGED_CALLBACK.
    void initialize();
    // PLUGIN_EXEC_PER_FIELD 100011DC (also pushbutton 2 "DoItNow"). Returns
    // whether any linked texture changed (the plugin then calls
    // api__scene_redraw). Diagnostics are appended to `log`.
    bool field(std::vector<std::string>* log=nullptr);
    const std::array<std::optional<std::size_t>,10>& links() const {return links_;}
private:
    Instance& instance_;
    std::size_t plugin_,container_;
    std::array<std::optional<std::size_t>,10> links_{};
    bool initialized_=false;
};
}

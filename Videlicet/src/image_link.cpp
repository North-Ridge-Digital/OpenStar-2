#include "videlicet/image_link.hpp"
#include "videlicet/container_reference.hpp"
#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <variant>

namespace videlicet::runtime::image_link {
namespace {
// get_objectid_from_id(container,"TEXTURE",33) is valid only for a container
// that owns a texture object.
bool has_texture(const Instance& instance,std::size_t container) {
    if(container>=instance.source().containers.size() || instance.removed(container)) return false;
    const auto& node=instance.source().containers[container];
    return node.texture_state || !node.texture_refs.empty() || node.embedded_image;
}
// SCENETREE::search_for_container_name_loop 657680: the node, its subtree,
// then its following siblings (each with their subtrees). Geometry sub-trees
// (merged objects) are not modeled and are not searched.
std::optional<std::size_t> name_loop(const Instance& instance,std::optional<std::size_t> current,const std::string& name) {
    const auto& source=instance.source();
    while(current) {
        const auto& node=source.containers[*current];
        if(!instance.removed(*current) && node.name==name) return current;
        if(!node.children.empty())
            if(const auto found=name_loop(instance,node.children.front(),name)) return found;
        const auto& siblings=node.parent?source.containers[*node.parent].children:source.roots;
        auto at=std::find(siblings.begin(),siblings.end(),*current);
        current=(at==siblings.end() || at+1==siblings.end())?std::nullopt:std::optional<std::size_t>(*(at+1));
    }
    return std::nullopt;
}
}

std::vector<std::size_t> plugins(const Instance& instance) {
    std::vector<std::size_t> result;
    const auto& list=instance.source().function_plugins;
    for(std::size_t i=0;i<list.size();++i)
        if(list[i].name=="ImageLink" && list[i].stored_flag && list[i].container) result.push_back(i);
    return result;
}

std::optional<std::size_t> resolve_link(const Instance& instance,std::size_t owner,const std::string& value) {
    const auto& source=instance.source();
    if(value.empty()) return std::nullopt;
    if(value.front()=='T') {
        // get_node_from_string 65B7B0: atoi after 'T' counts geometry levels
        // up from the plugin container; the remainder after the first '/' is
        // a 1-based level path from that tree's root.
        if(!value.starts_with("T0/")) return std::nullopt;
        try {return scene::numeric_container_reference(source,value);}
        catch(const std::exception&) {return std::nullopt;}
    }
    if(value.front()=='#') {
        // 100013E6: atoi(text+1) -> api__get_objectid_from_objectid.
        std::size_t id=0;
        const auto* begin=value.data()+1;const auto* end=value.data()+value.size();
        const auto [at,error]=std::from_chars(begin,end,id);
        if(error!=std::errc{} || at==begin || id>=source.containers.size() || instance.removed(id)) return std::nullopt;
        return id;
    }
    // search_for_container_name 65B470 (arg_tree_search off): '$'-separated
    // levels; the first starts at the start node's first child, each later
    // level searches from the node the previous one found.
    std::string text=value;
    while(text.starts_with('$')) text.erase(0,1);
    std::vector<std::string> levels;
    for(std::size_t begin=0;;) {
        const auto end=text.find('$',begin);
        levels.push_back(text.substr(begin,end==text.npos?text.npos:end-begin));
        if(end==text.npos) break;
        begin=end+1;
    }
    const auto& children=source.containers.at(owner).children;
    std::optional<std::size_t> down=children.empty()?std::nullopt:std::optional<std::size_t>(children.front());
    std::optional<std::size_t> found;
    for(const auto& level:levels) {
        if(!down) return std::nullopt;
        found=name_loop(instance,down,level);
        if(!found) return std::nullopt;
        down=found;
    }
    return found;
}

Session::Session(Instance& instance,std::size_t plugin):instance_(instance),plugin_(plugin) {
    const auto& p=instance.source().function_plugins.at(plugin);
    if(p.name!="ImageLink" || !p.container) throw std::invalid_argument("expected container ImageLink");
    container_=*p.container;
}

void Session::initialize() {
    for(std::size_t i=0;i<links_.size();++i) {
        const auto name="container_"+std::to_string(i+1);
        // Container parameters are type 16 (evRegisterParameterContainer
        // 60A130): the saved level path or the text a SET stored.
        const auto value=instance_.function_container(plugin_,name).value_or(std::string{});
        const auto target=resolve_link(instance_,container_,value);
        // Empty name: -1; otherwise the target's TEXTURE object (invalid when
        // the container has none).
        links_[i]=target && has_texture(instance_,*target)?target:std::nullopt;
    }
    initialized_=true;
}

bool Session::field(std::vector<std::string>* log) {
    if(!initialized_) initialize();
    if(instance_.removed(container_) || !has_texture(instance_,container_)) return false;
    // api__get_texture_image 5F0A20 on the local texture.
    const auto& reference=instance_.texture_image(container_);
    const auto& picture=instance_.texture_created_picture(container_);
    if(reference.empty() && !picture) return false;
    bool changed=false;
    for(const auto& link:links_) {
        if(!link || !has_texture(instance_,*link)) continue;
        const auto& linked_reference=instance_.texture_image(*link);
        const auto& linked_picture=instance_.texture_created_picture(*link);
        if(linked_reference.empty() && !linked_picture) continue; // the linked image must be valid too
        if(picture) {
            if(linked_picture==picture) continue;
            if(log) log->push_back("ImageLink #"+std::to_string(plugin_)+": sharing a created (non-pool) picture is not reconstructed");
            continue;
        }
        if(linked_reference==reference && !linked_picture) continue;
        // api__set_texture_image_from_image 5F09E0 -> TEXTURE::set_image.
        instance_.set_texture_image(*link,reference);
        changed=true;
    }
    return changed;
}
}

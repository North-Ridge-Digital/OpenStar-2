#include "videlicet/dataimage.hpp"
#include <filesystem>
#include <stdexcept>

namespace videlicet::datapool {
DataImageBinding::DataImageBinding(runtime::Instance& instance,std::size_t index,Structure& scope,
                                   std::function<void(std::size_t,const std::string&)> external_command)
    :instance_(instance),external_command_(std::move(external_command)),handler_([this](auto,auto value){update(value);},{},false) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataImage" || !plugin.container) throw std::invalid_argument("expected container DataImage");
    const auto number=[&](std::string_view name)->unsigned {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<bool>(&p.value)) return *v;
            if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
            throw std::invalid_argument("invalid DataImage numeric parameter");
        }
        return 0;
    };
    const auto string=[&](std::string_view name)->std::string {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<std::string>(&p.value);v && v->find('\0')==v->npos) return *v;
            throw std::invalid_argument("invalid DataImage string parameter");
        }
        return {};
    };
    for(auto name:{"IsRemote","IsOther","UseConvTable"})
        if(number(name)) throw std::invalid_argument("unsupported DataImage option: "+std::string(name));
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataImage options not implemented");
    container_=*plugin.container;(void)instance_.texture_image(container_);
    prefix_=string("Prefix");suffix_=string("Suffix");
    const auto field=string("FieldName");
    if(field.empty() || field.find_first_of("[]")!=field.npos)
        throw std::invalid_argument("DataImage requires a scalar field binding");
    handler_.set_notify_on_change(number("ValChangeNotify")!=0);
    handler_.bind(scope,field);
}
void DataImageBinding::update(std::string_view data) {
    if(data.find('\0')!=data.npos) throw std::invalid_argument("NUL in DataImage value");
    while(data.starts_with(' ')) data.remove_prefix(1);
    if(data.empty()) return; // 100013F0: empty input does not clear the texture.
    const bool direct=data.size()>6 && data.starts_with("IMAGE*");
    if(data.size()>9 && data.starts_with("BUILT_IN*"))
        throw std::invalid_argument("DataImage built-in images not implemented");
    std::string reference=direct?std::string(data):"IMAGE*"+prefix_+std::string(data)+suffix_;
    if(reference.size()>=1000) throw std::length_error("DataImage name buffer limit");
    while(reference.ends_with('\n')) reference.pop_back(); // CR and spaces remain.
    const auto path=std::string_view(reference).substr(6);
    if(!direct && (path.starts_with('/') || path.starts_with("\\\\") || (path.size()>1 && path[1]==':'))) {
        // 100013F0: an absolute path is not a pool name. Only when _stat64
        // finds it does the plugin send "0 #<id>*IMAGE SET \"<path>\"";
        // otherwise nothing changes (the texture keeps its image).
        std::error_code error;
        if(!std::filesystem::exists(std::filesystem::path(std::string(path)),error)) return;
        if(!external_command_) throw std::invalid_argument("DataImage external-file command requires an engine command context");
        external_command_(container_,"IMAGE SET \""+std::string(path)+"\"");
        return;
    }
    const auto& source=instance_.source().containers.at(container_);
    if(!source.texture_state && source.texture_refs.empty() && !source.embedded_image) return;
    instance_.set_texture_image(container_,reference);
    // Asset resolution/layout rebuild occur on the render/Temo pass. Immediate
    // original texture-load failure and GEOMETRY rebuild ordering remain open.
}
}

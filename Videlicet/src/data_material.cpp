#include "videlicet/data_material.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
#include <stdexcept>

namespace videlicet::datapool {
namespace {
using MaterialValue=runtime::Instance::MaterialValue;
using Rgba=std::array<float,4>;

// Color::get_long 440290: each channel truncated from x*255, packed 0xRRGGBBAA
// with wrapping arithmetic.
std::uint32_t get_long(const Rgba& c) {
    const auto t=[](float x){return static_cast<std::uint32_t>(static_cast<std::int64_t>(double(x)*255.0));};
    return (t(c[0])<<24)+(t(c[1])<<16)+(t(c[2])<<8)+t(c[3]);
}
// Color::set_long 440350.
Rgba set_long(std::uint32_t v) {
    return {float(double(v>>24)/255.0),float(double((v>>16)&0xff)/255.0),
            float(double((v>>8)&0xff)/255.0),float(double(v&0xff)/255.0)};
}
// Material::update_color 5B1820: color = max(diffuse, emission, ambient*0.2).
void update_color(MaterialValue& m) {
    for(int k=0;k<3;++k) {
        const float ambient=float(double(m.state.ambient[k])*double(0.2f));
        m.color[k]=std::max(std::max(m.state.diffuse[k],m.state.emission[k]),ambient);
    }
}
// Material::update_material 5B1640, after set_color.
void update_material(MaterialValue& m) {
    for(int k=0;k<3;++k) {
        m.state.ambient[k]=std::min(m.color[k]*0.2f,1.0f);
        m.state.diffuse[k]=std::min(m.color[k]*0.8f,1.0f);
        m.state.specular[k]=0;m.state.emission[k]=0;
    }
    m.state.ambient[3]=1;m.state.diffuse[3]=1;
}
// setColor 10001090 writes RGBAColor bytes +3/+2/+1; the plugin-side
// RGBAColor is byte-swapped on WIN32 (evPlugin_RGBAColor.h SetRed2 et al.),
// so successive integers are red, green, blue of the engine long.
std::uint32_t set_color_tokens(std::uint32_t value,std::vector<std::string_view>& tokens,std::size_t& at) {
    for(int shift:{24,16,8}) {
        if(at>=tokens.size()) break;
        const std::string token(tokens[at++]);
        const auto byte=static_cast<std::uint8_t>(std::atoi(token.c_str()));
        value=(value&~(0xffu<<shift))|(std::uint32_t(byte)<<shift);
    }
    return value;
}
struct Parameters {
    const scene::FunctionPlugin& plugin;
    double number(std::string_view name) const {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<bool>(&p.value)) return *v;
            if(auto v=std::get_if<std::uint32_t>(&p.value)) return *v;
            if(auto v=std::get_if<float>(&p.value)) return *v;
            throw std::invalid_argument("invalid "+plugin.name+" numeric parameter: "+std::string(name));
        }
        return 0;
    }
    std::string string(std::string_view name) const {
        for(const auto& p:plugin.parameters) if(p.name==name) {
            if(auto v=std::get_if<std::string>(&p.value);v && v->find('\0')==v->npos) return *v;
            throw std::invalid_argument("invalid "+plugin.name+" string parameter: "+std::string(name));
        }
        return {};
    }
};
const scene::FunctionPlugin& checked(runtime::Instance& instance,std::size_t index,std::string_view name) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!=name || !plugin.container) throw std::invalid_argument("expected container "+std::string(name));
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated "+std::string(name)+" parameters not implemented");
    const Parameters p{plugin};
    for(auto option:{"IsRemote","IsOther","UseConvTable"})
        if(p.number(option)) throw std::invalid_argument("unsupported "+std::string(name)+" option: "+option);
    return plugin;
}
std::string field_name(const Parameters& p) {
    auto field=p.string("FieldName");
    if(field.empty()) throw std::invalid_argument(p.plugin.name+" requires a FieldName");
    return field;
}
// DataPoolLib holds the table's address as "0x%x" field text; this registry
// maps that published token back to the shared table.
std::map<std::string,std::shared_ptr<MaterialTable>,std::less<>>& table_registry() {
    static std::map<std::string,std::shared_ptr<MaterialTable>,std::less<>> tables;
    return tables;
}
std::string table_field_name(bool local,int scene_id) {
    if(!local) return "MatTablePointer";
    char name[128];std::snprintf(name,sizeof(name),"%s_%d","MatTablePointer",scene_id);
    return name;
}
std::shared_ptr<MaterialTable> published_table(Structure& pool,const std::string& field) {
    auto* value=dynamic_cast<Value*>(pool.get_field(field));
    if(!value) return nullptr;
    const auto found=table_registry().find(value->get());
    return found==table_registry().end()?nullptr:found->second;
}
}

void read_material_table(std::string_view text,MaterialTable& table) {
    std::istringstream is{std::string(text)};
    int index=0;
    is>>std::dec>>index;
    while(is.good()) {
        if(index<0 || index>=int(table.size())) throw std::invalid_argument("material table index out of range");
        auto& m=table[std::size_t(index)];
        int enlighted=0;std::uint32_t ambient=0,diffuse=0,specular=0,emission=0;float alpha=0,shininess=0;
        if(!(is>>enlighted>>std::hex>>ambient>>diffuse>>specular>>emission>>alpha>>shininess))
            throw std::invalid_argument("malformed DataMaterialTable entry");
        m={enlighted!=0,ambient,diffuse,specular,emission,alpha,shininess};
        is>>std::dec>>index;
    }
}

MaterialValue apply_material_entry(MaterialValue m,const MaterialEntry& e) {
    m.lit=e.enlighted;
    m.state.ambient=set_long(e.ambient);
    m.state.diffuse=set_long(e.diffuse);
    m.state.emission=set_long(e.emission);
    m.state.specular=set_long(e.specular);
    update_color(m);
    m.color[3]=float(e.alpha/100.0);
    m.state.shininess=float(e.shininess*128.0);
    return m;
}

MaterialValue apply_material_command(MaterialValue m,std::string_view command) {
    // strcpy_s/strcat_s into a 200-byte buffer.
    if(command.size()>=200) throw std::invalid_argument("DataMaterial command exceeds its 200-byte buffer");
    std::string text(command);
    while(!text.empty() && text.back()=='\n') text.pop_back();
    std::vector<std::string_view> tokens;
    for(std::size_t at=0;at<text.size();) {
        const auto start=text.find_first_not_of(' ',at);
        if(start==text.npos) break;
        const auto end=text.find(' ',start);
        tokens.push_back(std::string_view(text).substr(start,end==text.npos?text.npos:end-start));
        at=end==text.npos?text.size():end;
    }
    for(std::size_t at=0;at<tokens.size();) {
        const auto token=tokens[at++];
        if(token.size()<4) return m; // a NUL in the 4-byte key matches no command
        std::string key(token.substr(0,4));
        for(auto& ch:key) ch=char(std::toupper(static_cast<unsigned char>(ch)));
        // Only the exact all-upper or all-lower 4-byte codes match.
        if(token.substr(0,4)!=key) {
            std::string lower(key);for(auto& ch:lower) ch=char(std::tolower(static_cast<unsigned char>(ch)));
            if(token.substr(0,4)!=lower) return m;
        }
        std::array<float,4>* coefficient=nullptr;
        if(key=="AMBI") coefficient=&m.state.ambient;
        else if(key=="DIFF") coefficient=&m.state.diffuse;
        else if(key=="EMIS") coefficient=&m.state.emission;
        else if(key=="SPEC") coefficient=&m.state.specular;
        if(coefficient) {
            *coefficient=set_long(set_color_tokens(get_long(*coefficient),tokens,at));
            update_color(m);
        } else if(key=="COLO") {
            const auto alpha=m.color[3]; // MATERIAL alpha is separate from Color's alpha byte
            m.color=set_long(set_color_tokens(get_long(m.color),tokens,at));
            m.color[3]=alpha;
            update_material(m);
        } else if(key=="ALPH") {
            if(at<tokens.size()) {const std::string token(tokens[at++]);m.color[3]=float(std::atof(token.c_str())/100.0);}
        } else if(key=="MATE") {
            throw std::invalid_argument("DataMaterial MATERIAL pool replacement not reconstructed");
        } else return m;
    }
    return m;
}

void initialize_material_table(runtime::Instance& instance,std::size_t index,Structure& pool,int scene_id) {
    const auto& plugin=instance.source().function_plugins.at(index);
    if(plugin.name!="DataMaterialTable") throw std::invalid_argument("expected DataMaterialTable");
    if(!plugin.parameter_channels.empty()) throw std::invalid_argument("animated DataMaterialTable parameters not implemented");
    const Parameters p{plugin};
    if(p.number("AutoLoad")) throw std::invalid_argument("DataMaterialTable AutoLoad file reading not reconstructed");
    const auto field=table_field_name(p.number("LocalTable")!=0,scene_id);
    auto table=published_table(pool,field);
    if(!table) {
        table=std::make_shared<MaterialTable>();
        char token[32];std::snprintf(token,sizeof(token),"0x%zx",table_registry().size()+1);
        table_registry().emplace(token,table);
        auto* value=dynamic_cast<Value*>(pool.get_field("string:"+field));
        if(!value) throw std::invalid_argument("DataMaterialTable pointer field is not a value");
        value->set(token);
    }
    read_material_table(p.string("data"),*table);
}

DataMaterialBinding::DataMaterialBinding(runtime::Instance& instance,std::size_t index,Structure& scope)
    :instance_(instance),handler_([this](auto,auto data){update(data);},{},false) {
    const Parameters p{checked(instance,index,"DataMaterial")};
    container_=*p.plugin.container;
    prefix_=p.string("Prefix");
    handler_.set_notify_on_change(p.number("ValChangeNotify")!=0);
    handler_.bind(scope,field_name(p));
    handler_.refresh(); // onFunctionInit 10001100
}
void DataMaterialBinding::update(std::string_view data) {
    const auto current=instance_.material(container_);
    if(!current) return; // get_material invalid: no-op
    instance_.set_material(container_,apply_material_command(*current,prefix_+std::string(data)));
}

DataMaterialIndexBinding::DataMaterialIndexBinding(runtime::Instance& instance,std::size_t index,Structure& scope,Structure& pool,int scene_id)
    :instance_(instance),pool_(pool),handler_([this](auto,auto data){update(data);},{},false) {
    const Parameters p{checked(instance,index,"DataMaterialIndex")};
    container_=*p.plugin.container;
    // findTable 10001300: the scene's DataMaterialTable LocalTable selects the
    // per-scene field name, otherwise the shared one.
    bool local=false;
    for(const auto& f:instance.source().function_plugins) if(f.name=="DataMaterialTable") {
        local=Parameters{f}.number("LocalTable")!=0;break;
    }
    field_name_=table_field_name(local,scene_id);
    handler_.set_notify_on_change(p.number("ValChangeNotify")!=0);
    handler_.bind(scope,field_name(p));
    find_table();
    handler_.refresh(); // onFunctionInit 100014C0
}
void DataMaterialIndexBinding::find_table() {
    if(!table_) table_=published_table(pool_,field_name_);
}
void DataMaterialIndexBinding::update(std::string_view data) {
    // onDataChange 10001440.
    find_table();
    if(!table_) return;
    const auto current=instance_.material(container_);
    if(!current) return;
    const auto index=std::atoi(std::string(data).c_str());
    if(index<0 || index>=int(table_->size())) throw std::invalid_argument("DataMaterialIndex outside the 256-entry table");
    instance_.set_material(container_,apply_material_entry(*current,(*table_)[std::size_t(index)]));
}
}

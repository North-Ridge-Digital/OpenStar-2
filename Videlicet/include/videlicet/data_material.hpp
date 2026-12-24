#pragma once
#include "videlicet/datapool.hpp"
#include "videlicet/datapool_handler.hpp"
#include "videlicet/runtime.hpp"
#include <array>
#include <memory>
#include <string_view>

namespace videlicet::datapool {
// DataMaterialTable.evp's Material record. Colors are the engine's RGBAColor
// long (0xRRGGBBAA, Color::set_long 440350); alpha is a percentage and
// shininess the 0..1 plugin scale (api__set_material_* 5EFD10..5F0030).
struct MaterialEntry {
    bool enlighted=true;
    std::uint32_t ambient=0x000000ff,diffuse=0xffffffff,specular=0x7f7f7fff,emission=0x000000ff;
    float alpha=1,shininess=0.2f; // Material::Material 10001A00
};
using MaterialTable=std::array<MaterialEntry,256>;
// DataMaterialTable::read 10001790 over the saved "data" text: "<index> "
// then Material::read 10001410 until the stream stops being good.
void read_material_table(std::string_view text,MaterialTable& table);
// Material::setVIZMaterial 10001000 applied through the api setters.
runtime::Instance::MaterialValue apply_material_entry(runtime::Instance::MaterialValue value,const MaterialEntry& entry);
// DataMaterial::onDataChange 10001190: Prefix+data token commands.
runtime::Instance::MaterialValue apply_material_command(runtime::Instance::MaterialValue value,std::string_view command);

// Load-time DataMaterialTable (onLoad 10001C40 / initMatTable 10001A40):
// publishes its table through the MatTablePointer[_<scene id>] field.
void initialize_material_table(runtime::Instance& instance,std::size_t plugin,Structure& pool,int scene_id);

class DataMaterialBinding {
public:
    DataMaterialBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope);
private:
    runtime::Instance& instance_;
    std::size_t container_;
    std::string prefix_;
    HandlerBridge handler_;
    void update(std::string_view data);
};
class DataMaterialIndexBinding {
public:
    DataMaterialIndexBinding(runtime::Instance& instance,std::size_t plugin,Structure& scope,Structure& pool,int scene_id);
private:
    runtime::Instance& instance_;
    std::size_t container_;
    Structure& pool_;
    std::string field_name_;
    std::shared_ptr<MaterialTable> table_;
    HandlerBridge handler_;
    void find_table();
    void update(std::string_view data);
};
}

#pragma once
#include "videlicet/runtime.hpp"
#include <optional>
#include <string>
#include <vector>
// Magnify.evp (Vizrt function plugin): the plugin container shows its parent's
// texture, magnified and kept in register with the parent while the container
// moves, optionally blurred or pixelated through the texture's resolution
// ("effect") settings. Evidence: docs/MAGNIFY.md.
namespace videlicet::runtime::magnify {
std::vector<std::size_t> plugins(const Instance& instance);

class Session {
public:
    Session(Instance& instance,std::size_t plugin);
    std::size_t plugin() const {return plugin_;}
    // PLUGIN_EXEC_PER_FIELD 10001177. The first call after PLUGIN_INIT_FUNCTION
    // 10001164 (or the Rebuild button, CHANGED_CALLBACK 1000113D index 4)
    // copies the parent texture into the container.
    void field(std::vector<std::string>* log=nullptr);
    // CHANGED_CALLBACK index 4 ("rebuild"): re-initialise and run a field.
    void rebuild(std::vector<std::string>* log=nullptr) {initialize_=true;field(log);}
private:
    void initialize(std::vector<std::string>* log);
    float parameter(const char* name,float fallback) const;
    Instance& instance_;
    std::size_t plugin_,container_;
    std::optional<std::size_t> parent_; // container whose texture is magnified (+0x18 valid)
    bool initialize_=true;              // +0x2C
    bool alpha_object_=false;           // +0x20 valid
    float last_effect_=0,last_alpha_=0; // +0x24, +0x28
};
}

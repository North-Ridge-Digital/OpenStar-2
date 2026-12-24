#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>

namespace videlicet::runtime {
// Binding portion of Texturemanager::Reset 66F360 / Bind_Texture 670FF0.
// Other manager cache families are not represented by this class.
class TextureBindingState {
public:
    struct Record {std::int32_t handle=-1,mipmap_type=-1;};
    void reset() {for(auto& record:records_) record={};}
    // Define_Texture 6719F0 invalidates handles but retains mipmap arguments.
    void defined() {for(auto& record:records_) record.handle=-1;}
    const Record& record(unsigned unit) const {return records_.at(unit);}
    template<class Dispatch>
    bool bind(unsigned unit,std::int32_t handle,std::int32_t mipmap_type,Dispatch&& dispatch) {
        if(handle<=0) return false;
        auto& cached=records_.at(unit); // Diagnostic bound; original trusts active unit.
        if(cached.handle==handle && cached.mipmap_type==mipmap_type) return false;
        cached={handle,mipmap_type}; // Original updates before dispatch, even on GL failure.
        dispatch();
        return true;
    }
private:
    std::array<Record,8> records_{};
};
}

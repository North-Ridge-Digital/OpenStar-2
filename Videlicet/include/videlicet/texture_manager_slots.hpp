#pragma once
#include "videlicet/picture_texture_handles.hpp"
#include <functional>
#include <optional>

namespace videlicet::runtime {
// Ordinary Define_Texture/Remove_Texture/deleteAllTextures lifecycle.
// The caller owns the current GL context and supplies texture definition and
// deletion. No automatic context switch or destructor-time GPU deletion.
// Operations must not recursively mutate this manager from their callbacks.
class TextureManagerSlots {
public:
    using Handle=std::uint32_t;
    using Define=std::function<std::uint32_t(Handle)>; // upload, then calculate byte size
    using Delete=std::function<void(Handle)>;
    enum class State { free=0,live=1,retired=3 };
    struct Entry {
        State state=State::free;
        std::uint32_t context=0;
        std::optional<std::uint32_t> bytes;
        bool allocation_accounted=false;
    };
    TextureManagerSlots()=default;
    TextureManagerSlots(const TextureManagerSlots&)=delete;
    TextureManagerSlots& operator=(const TextureManagerSlots&)=delete;
    Handle define(PictureTextureHandles& picture,std::uint32_t context,const Define& define_texture,
                  const Delete& delete_texture);
    void remove(Handle handle);
    void retire_picture(PictureTextureHandles& picture,bool system_available=true);
    void delete_pending(const Delete& delete_texture);
    const Entry& entry(Handle handle) const;
    std::size_t slot_count() const {return slots_.size();}
    bool deletion_pending() const {return pending_;}
    std::uint32_t used_bytes() const {return used_;}
    std::uint32_t allocated_bytes() const {return allocated_;}
private:
    std::vector<Entry> slots_;
    bool pending_=false;
    std::uint32_t used_=0,allocated_=0;
};
}

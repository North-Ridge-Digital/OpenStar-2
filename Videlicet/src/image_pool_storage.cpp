#include "videlicet/image_pool_storage.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <limits>
namespace videlicet::runtime {
ImagePool::SaveOperations image_pool_storage_with_icons(const std::filesystem::path& root,
    bool on_air,unsigned compression,std::function<Icon(StillPicture&)> generate_icon) {
    if(!generate_icon)throw std::invalid_argument("missing icon generator");
    auto operations=image_pool_storage(root,on_air,compression);
    operations.save_icon=[directory=operations.directory,write=operations.write_image,generate=std::move(generate_icon)]
        (StillPicture& picture,std::string_view location){
            const auto icon=generate(picture);const auto bytes=icon.save_bytes();
            write(Icon::filename(directory,location),bytes);
        };
    return operations;
}
namespace {
std::filesystem::path checked(const std::filesystem::path& root,std::string_view name) {
    if(name.find('\0')!=name.npos)throw std::invalid_argument("NUL in image storage path");
    const std::filesystem::path path{std::string(name)};
    if(!path.is_absolute())throw std::invalid_argument("image storage requires an absolute path");
    for(const auto& part:path.relative_path()) {
        const auto text=part.string();
        if(text==".." || text.find(':')!=text.npos || (!text.empty() && (text.back()==' ' || text.back()=='.')))
            throw std::invalid_argument("ambiguous or escaping image storage path");
        auto base=text.substr(0,text.find('.'));
        std::transform(base.begin(),base.end(),base.begin(),[](unsigned char c){return char(std::toupper(c));});
        if(base=="CON" || base=="PRN" || base=="AUX" || base=="NUL" ||
           (base.size()==4 && (base.starts_with("COM") || base.starts_with("LPT")) && base[3]>='1' && base[3]<='9'))
            throw std::invalid_argument("device name in image storage path");
    }
    const auto resolved=std::filesystem::weakly_canonical(path);
    auto parent=root.begin(),target=resolved.begin();
    for(;parent!=root.end();++parent,++target)
        if(target==resolved.end() || *target!=*parent)throw std::invalid_argument("image storage path escapes configured root");
    return resolved;
}
}
ImagePool::SaveOperations image_pool_storage(const std::filesystem::path& requested_root,
    bool on_air,unsigned compression,std::function<void(StillPicture&,std::string_view)> icon) {
    const auto root=std::filesystem::canonical(requested_root);
    if(!std::filesystem::is_directory(root) || root==root.root_path())
        throw std::invalid_argument("image storage requires a non-root directory");
    if(compression>9)throw std::invalid_argument("invalid image storage compression");
    ImagePool::SaveOperations operations;
    operations.directory=root.generic_string();operations.on_air=on_air;
    operations.container_compression=compression;operations.save_icon=std::move(icon);
    operations.create_directory=[root](std::string_view name){std::filesystem::create_directories(checked(root,name));};
    operations.write_image=[root](std::string_view name,std::span<const std::uint8_t> bytes){
        const auto path=checked(root,name);
        if(path==root)throw std::invalid_argument("image storage target is the root directory");
        if(bytes.size()>std::size_t(std::numeric_limits<std::streamsize>::max()))throw std::length_error("image file too large");
        // Native evFile write mode creates/truncates. Do not silently replace it
        // with rename-based transactional semantics or claim atomic saves.
        std::ofstream file(path,std::ios::binary|std::ios::trunc);
        if(!file)throw std::runtime_error("cannot open image output: "+path.string());
        file.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
        file.close();
        if(!file)throw std::runtime_error("cannot complete image output: "+path.string());
    };
    return operations;
}
}

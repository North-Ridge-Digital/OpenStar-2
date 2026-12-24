#include "videlicet/image_pool_storage.hpp"
#include "videlicet/render.hpp"
#include "videlicet/picture_icon.hpp"
#include "videlicet/image_clip_update.hpp"
#include <chrono>
#include <fstream>
#include <iterator>
#include <iostream>
#include <source_location>
using namespace videlicet;
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value)throw std::runtime_error("image storage assertion at "+std::to_string(at.line()));
}
template<class F> void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}check(failed);}
int main(){try {
    // Preserve diagnostic outputs. Never use corpus/installation directories.
    const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    auto root=std::filesystem::absolute("image-storage-test-"+std::to_string(stamp));
    check(std::filesystem::create_directory(root));
    runtime::ImagePool pool(std::make_shared<runtime::ObjectRegistry>());
    auto image=pool.create_api_image(4,4,0x1908);
    std::vector<std::uint8_t> pixels(64);for(std::size_t i=0;i<pixels.size();++i)pixels[i]=std::uint8_t(i*7);
    image->original().write(pixels);
    for(unsigned compression:{0u,6u,9u}) {
        auto storage=runtime::image_pool_storage(root,true,compression);
        const auto location="radar/c"+std::to_string(compression);
        check(pool.save_api_image(image->system_number(),location,storage));
        const auto path=root/(location+".peak");
        const auto file=peak::load(path);const auto decoded=render::decode_image(file);
        check(decoded.width==4 && decoded.height==4 && decoded.rgba==pixels);
        check(((file.header.flags>>8)&255)==compression);
        // Save again to the same location, preserving native overwrite behavior.
        std::vector<std::uint8_t> changed(64,31);image->original().write(changed);
        check(pool.save_api_image(image->system_number(),std::nullopt,storage));
        check(render::decode_image(peak::load(path)).rgba==changed);
        image->original().write(pixels);
        rejects([&]{pool.save_api_image(image->system_number(),"../escape",storage);});
        rejects([&]{pool.save_api_image(image->system_number(),"nested/../../escape",storage);});
        rejects([&]{pool.save_api_image(image->system_number(),"stream:alias",storage);});
        rejects([&]{pool.save_api_image(image->system_number(),"NUL",storage);});
        rejects([&]{storage.write_image((root.parent_path()/"escape.peak").generic_string(),pixels);});
        rejects([&]{storage.write_image("relative.peak",pixels);});
    }
    rejects([&]{runtime::image_pool_storage(root.root_path(),true,0);});
    rejects([&]{runtime::image_pool_storage(root,true,10);});
    auto off_air=runtime::image_pool_storage(root,false,0);
    rejects([&]{pool.save_api_image(image->system_number(),"needs-icon",off_air);});
    check(!std::filesystem::exists(root/"needs-icon.peak"));
    bool icon_called=false;
    off_air=runtime::image_pool_storage(root,false,0,[&](auto&,auto name){
        icon_called=true;check(name=="with-icon");check(!std::filesystem::exists(root/"with-icon.peak"));
    });
    check(pool.save_api_image(image->system_number(),"with-icon",off_air) && icon_called);
    check(render::decode_image(peak::load(root/"with-icon.peak")).rgba==pixels);
    std::vector<std::uint8_t> icon_rgb(12,209);
    auto encoded_icon=runtime::Icon::from_rgb(2,2,icon_rgb);
    auto icon_storage=runtime::image_pool_storage_with_icons(root,false,0,[&](auto& owner){
        check(&owner==image.get());return encoded_icon;
    });
    check(pool.save_api_image(image->system_number(),"actual-icon",icon_storage));
    std::ifstream icon_file(root/"actual-icon.icon",std::ios::binary);
    std::vector<std::uint8_t> icon_bytes{std::istreambuf_iterator<char>(icon_file),{}};
    check(icon_bytes==encoded_icon.save_bytes());
    check(render::decode_image(peak::load(root/"actual-icon.peak")).rgba==pixels);
    auto ordinary_icons=runtime::image_pool_storage_with_icons(root,false,0,[](auto& owner){
        return render::picture_icon(owner,4,4);
    });
    check(pool.save_api_image(image->system_number(),"generated-icon",ordinary_icons));
    check(std::filesystem::file_size(root/"generated-icon.icon")==std::string("P6 4 4 255 ").size()+48);
    // Exercise the non-standalone frame-update persistence boundary with the
    // actual image pool/icon/filesystem stack, not merely an ordering spy.
    runtime::PictureData clip_frame;clip_frame.set_format(0x1908);clip_frame.set_size(4,4);
    clip_frame.write(std::vector<std::uint8_t>(64,91));
    bool configured=false;
    runtime::image_clip::update_frame(*image,clip_frame,false,{[]{},[&]{
        check(pool.save_api_image(image->system_number(),"clip-published",ordinary_icons));
    },[&]{
        check(std::filesystem::is_regular_file(root/"clip-published.icon"));
        check(render::decode_image(peak::load(root/"clip-published.peak")).rgba==std::vector<std::uint8_t>(64,91));
        configured=true;
    }});
    check(configured);
    // Native Pool saves the icon BEFORE PICTURE::CreateCompression converts
    // RGB originals to RGBA. A first-save icon therefore need not match an
    // icon regenerated from its own PEAK companion. Exercise both DXT modes.
    const auto read_bytes=[](const std::filesystem::path& path) {
        std::ifstream file(path,std::ios::binary);check(bool(file));
        return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),{}};
    };
    for(int mode:{1,3}) {
        auto compressed=pool.create_api_image(4,4,0x1907);
        compressed->original().write(std::vector<std::uint8_t>(48,80));
        check(compressed->set_compression_level(mode));
        const auto before=render::picture_icon(*compressed,4,4).save_bytes();
        const auto name="rgb-compressed-"+std::to_string(mode);
        check(pool.save_api_image(compressed->system_number(),name,ordinary_icons));
        check(read_bytes(root/(name+".icon"))==before);
        const auto loaded=render::decode_image(peak::load(root/(name+".peak")));
        check(loaded.texture_format()==0x1908 && compressed->original().format()==0x1908);
        check(loaded.picture_load_policy->compression_mode==mode);
        check(loaded.picture_load_policy->has_saved_compressed_data);
        for(std::size_t i=0;i<loaded.rgba.size();i+=4)
            check(loaded.rgba[i]==80 && loaded.rgba[i+1]==80 && loaded.rgba[i+2]==80 && loaded.rgba[i+3]==255);
        const auto after=render::picture_icon(*compressed,4,4).save_bytes();check(after!=before);
        // A second save now legitimately uses RGBA layout with an alpha panel.
        check(pool.save_api_image(compressed->system_number(),std::nullopt,ordinary_icons));
        check(read_bytes(root/(name+".icon"))==after);
    }
    // Directory at the file target forces an ordinary open failure.
    check(std::filesystem::create_directory(root/"occupied.peak"));
    auto storage=runtime::image_pool_storage(root,true,0);
    rejects([&]{pool.save_api_image(image->system_number(),"occupied",storage);});
    check(image->location()=="occupied" && image->is_db());
    std::cout<<"Image storage roundtrips passed; artifacts="<<root.string()<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

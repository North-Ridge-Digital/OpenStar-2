#include "../src/asset_prefetch.hpp"
#include "videlicet/render.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/peak_writer.hpp"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
void check(bool value,const char* message) {if(!value) throw std::runtime_error(message);}

namespace {
std::filesystem::path make_pool() {
    const auto root=std::filesystem::temp_directory_path()/("videlicet-prefetch-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root/"IMAGE"/"sub");
    return root;
}
void write_image(const std::filesystem::path& file,std::uint8_t shade) {
    runtime::StillPicture picture(false);
    picture.original().set_format(0x1908);picture.original().set_size(2,2);
    picture.original().write(std::vector<std::uint8_t>(16,shade));
    const auto bytes=picture.save_file_bytes(0);
    std::ofstream out(file,std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
}
}

int main() {try {
    const auto pool=make_pool();
    write_image(pool/"IMAGE"/"a.peak",10);
    write_image(pool/"IMAGE"/"sub"/"b.peak",20);
    const render::AssetRefs refs{{"IMAGE*a","IMAGE*sub/b","IMAGE*missing","IMAGE*../escape","NOTIMAGE*x"},{"FONT*missing"}};

    // Decodes exactly what the render pass decodes on demand, under its key;
    // absent, rejected and foreign references are skipped, never thrown.
    const auto decoded=render::prefetch_assets(refs,pool);
    check(decoded.images.size()==2 && decoded.fonts.empty(),"prefetch decoded the wrong set");
    const auto key_a=render::asset_key(pool,"IMAGE*a");
    check(decoded.images.contains(key_a) && decoded.images.contains(render::asset_key(pool,"IMAGE*sub/b")),"prefetch keys differ from asset_key");
    check(decoded.images.at(key_a).rgba==render::decode_image(peak::load(pool/"IMAGE"/"a.peak")).rgba,"prefetch decoded different pixels");

    // Cancellation is honored between assets.
    std::atomic<bool> cancel{true};
    check(render::prefetch_assets(refs,pool,&cancel).images.empty(),"cancelled prefetch still decoded");

    // adopt() never replaces an asset a frame already decoded on demand.
    render::FrameResources::DecodedAssets assets;
    const auto& first=render::load_pool_image(assets,pool,"IMAGE*a");
    const auto* first_address=&first;
    auto again=render::prefetch_assets(refs,pool);
    again.images.at(key_a).rgba.assign(16,99); // Would be visible if adopt overwrote.
    assets.adopt(std::move(again));
    check(&assets.images.at(key_a)==first_address && assets.images.size()==2,"adopt replaced or dropped assets");
    check(assets.images.at(key_a).rgba!=std::vector<std::uint8_t>(16,99),"adopt overwrote an on-demand decode");
    check(&render::load_pool_image(assets,pool,"IMAGE*sub/b")==&assets.images.at(render::asset_key(pool,"IMAGE*sub/b")),"load_pool_image missed the adopted asset");
    bool threw=false;try {render::load_pool_image(assets,pool,"IMAGE*missing");} catch(const std::exception&) {threw=true;}
    check(threw,"load_pool_image hid a missing asset");

    // The worker hands over the same result, once, and survives its handle.
    {
        viz::AssetPrefetch worker(refs,pool);
        auto taken=worker.take();
        check(taken.images.size()==2 && worker.ready() && worker.decode_ms()>=0,"worker result differs");
        check(worker.take().images.empty(),"worker result was taken twice");
    }
    {
        // Destroying the handle while the worker may still be running must not
        // wait for it or touch freed state.
        for(int i=0;i<50;++i) {viz::AssetPrefetch dropped(refs,pool);}
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    std::error_code ignored;
    std::filesystem::remove(pool/"IMAGE"/"a.peak",ignored);
    std::filesystem::remove(pool/"IMAGE"/"sub"/"b.peak",ignored);
    std::filesystem::remove(pool/"IMAGE"/"sub",ignored);
    std::filesystem::remove(pool/"IMAGE",ignored);
    std::filesystem::remove(pool,ignored);
    std::cout<<"asset prefetch tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"asset prefetch test failure: "<<error.what()<<"\n";return 1;
}}

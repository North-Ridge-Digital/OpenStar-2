#include "videlicet/tiff_image.hpp"
#include "videlicet/image_clip_import.hpp"
#include "videlicet/image_clip_update.hpp"
#include "videlicet/image_clip_loader.hpp"
#include "videlicet/image_pool.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/render.hpp"
#include <tiffio.h>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace fs=std::filesystem;
using namespace videlicet;
void require(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
struct Spec {std::string name;unsigned channels=3,bits=8,photo=PHOTOMETRIC_RGB,alpha=0,
    orientation=ORIENTATION_TOPLEFT,compression=COMPRESSION_NONE,planar=PLANARCONFIG_CONTIG;};
void write_fixture(const fs::path& path,const Spec& spec) {
    std::unique_ptr<TIFF,decltype(&TIFFClose)> out(TIFFOpen(path.string().c_str(),"w"),TIFFClose);
    require(bool(out),"fixture open failed");
    TIFFSetField(out.get(),TIFFTAG_IMAGEWIDTH,4u);TIFFSetField(out.get(),TIFFTAG_IMAGELENGTH,2u);
    TIFFSetField(out.get(),TIFFTAG_SAMPLESPERPIXEL,spec.channels);
    TIFFSetField(out.get(),TIFFTAG_BITSPERSAMPLE,spec.bits);
    TIFFSetField(out.get(),TIFFTAG_PHOTOMETRIC,spec.photo);
    TIFFSetField(out.get(),TIFFTAG_PLANARCONFIG,spec.planar);
    TIFFSetField(out.get(),TIFFTAG_ORIENTATION,spec.orientation);
    TIFFSetField(out.get(),TIFFTAG_COMPRESSION,spec.compression);
    TIFFSetField(out.get(),TIFFTAG_ROWSPERSTRIP,1u);
    std::uint16_t alpha=static_cast<std::uint16_t>(spec.alpha);
    if(alpha) TIFFSetField(out.get(),TIFFTAG_EXTRASAMPLES,1,&alpha);
    std::vector<std::uint16_t> red(256),green(256),blue(256);
    if(spec.photo==PHOTOMETRIC_PALETTE) {
        for(unsigned i=0;i<256;++i) {red[i]=std::uint16_t(i*257);green[i]=std::uint16_t((255-i)*257);blue[i]=std::uint16_t((i/2)*257);}
        TIFFSetField(out.get(),TIFFTAG_COLORMAP,red.data(),green.data(),blue.data());
    }
    for(unsigned plane=0;plane<(spec.planar==PLANARCONFIG_SEPARATE?spec.channels:1);++plane) {
        for(unsigned y=0;y<2;++y) {
            const auto row_channels=spec.planar==PLANARCONFIG_SEPARATE?1:spec.channels;
            std::vector<std::uint8_t> row(4*row_channels*spec.bits/8);
            for(unsigned x=0;x<4;++x) for(unsigned c=0;c<row_channels;++c) {
                const unsigned channel=spec.planar==PLANARCONFIG_SEPARATE?plane:c;
                // Low RGB values are valid for associated-alpha fixtures, too.
                unsigned value=channel==spec.channels-1 && alpha ? 64+x*48 : 5+y*17+x*7+channel*3;
                const auto index=(x*row_channels+c)*spec.bits/8;
                if(spec.bits==16) {
                    const std::uint16_t word=std::uint16_t(value*257);
                    std::memcpy(row.data()+index,&word,2);
                } else row[index]=std::uint8_t(value);
            }
            require(TIFFWriteScanline(out.get(),row.data(),y,std::uint16_t(plane))>=0,"fixture write failed");
        }
    }
}
void test_render(const runtime::PictureData& imported) {
    scene::Scene scene;scene.containers.resize(1);scene.roots={0};
    auto& c=scene.containers[0];c.geometry_kind=4;c.geometry_active=true;c.plugin_names={"GeoImage"};
    c.geometry_parameters={{"Tesselation",2},{"UseBaseMap",0},{"MapSize",100}};
    c.texture_refs={""};c.texture_active=true;c.texture_state.emplace();c.texture_state->quality=2;
    auto pool=std::make_shared<runtime::ImagePool>(std::make_shared<runtime::ObjectRegistry>());
    runtime::Instance instance(scene,pool->objects(),pool);
    const auto previous=instance.texture_created_picture(0);
    auto frame=pool->create_api_image(imported.width(),imported.height(),imported.format());
    instance.set_texture_picture(0,frame,false);
    runtime::image_clip::update_frame(*frame,imported,true,{[]{},{},[]{}});
    require(previous->closed(),"replaced empty image did not release its native lease");
    require(instance.texture_created_picture(0)==frame,"imported image identity lost on attachment");
    auto actual=render::frame(instance,{},128,96);
    require(actual.drawn==1 && actual.skipped==0 && actual.image_textures.definitions==1,"imported TIFF did not upload/draw on GeoImage");
    // Construct the expected bottom-up raster independently of libtiff.
    std::vector<std::uint8_t> expected;
    for(int y=1;y>=0;--y) for(unsigned x=0;x<4;++x) {
        for(unsigned channel=0;channel<3;++channel) expected.push_back(std::uint8_t(5+y*17+x*7+channel*3));
        expected.push_back(255);
    }
    require(std::ranges::equal(imported.pixels(),expected),"TIFF import changed channel order or row orientation");
    runtime::image_clip::update_frame(*frame,imported,true,{[]{},{},[]{}});
    const auto reference_frame=render::frame(instance,{},128,96);
    require(reference_frame.image.rgba==actual.image.rgba,"import-to-render path changed pixels");
    auto changed=imported;changed.write(std::vector<std::uint8_t>(expected.size(),255));
    runtime::image_clip::update_frame(*frame,changed,true,{[]{},{},[]{}});
    require(render::frame(instance,{},128,96).image.rgba!=actual.image.rgba,"TIFF runtime owner pixels stayed stale");
    auto replacement=pool->create_api_image(imported.width(),imported.height(),imported.format());
    replacement->original().write(expected);
    instance.set_texture_picture(0,replacement,false);
    require(frame->closed(),"replaced imported frame remained registered");
    require(render::frame(instance,{},128,96).image.rgba==actual.image.rgba,"replacement frame did not reach renderer");
    auto shared_scene=scene;shared_scene.containers.push_back(shared_scene.containers[0]);shared_scene.roots={0,1};
    runtime::Instance shared(shared_scene,pool->objects(),pool);
    shared.set_texture_picture(0,replacement,false);
    shared.set_affect_image_quality(1,false);
    shared.set_texture_picture(1,replacement,false);
    const auto shared_frame=render::frame(shared,{},128,96);
    require(shared_frame.drawn==2 && shared_frame.skipped==0 && shared_frame.image_textures.definitions==1,
        "shared runtime image was uploaded once per container instead of per owner");
}
int main(int argc,char** argv) {
    try {
        const bool keep=argc>1;
        const auto dir=keep?fs::absolute(argv[1]):fs::temp_directory_path()/
            ("videlicet-tiff-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        require(fs::create_directory(dir),"fixture directory must be new");
        std::vector<fs::path> generated;
        std::ofstream manifest(dir/"fixtures.tsv");generated.push_back(dir/"fixtures.tsv");
        unsigned cases=0;
        const auto record=[&](const fs::path& path,const runtime::TiffImage& image) {
            const auto expected=dir/(std::to_string(cases++)+".rgba");generated.push_back(expected);
            std::ofstream out(expected,std::ios::binary);const auto bytes=image.pixels.pixels();
            out.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
            require(bool(out),"expected raster write failed");
            manifest<<fs::absolute(path).generic_string()<<'\t'<<image.pixels.width()<<'\t'<<image.pixels.height()<<'\t'<<expected.generic_string()<<'\n';
        };
        std::vector<Spec> specs;
        for(unsigned orientation=1;orientation<=8;++orientation) {
            specs.push_back({"rgb-orientation-"+std::to_string(orientation),3,8,PHOTOMETRIC_RGB,0,orientation});
            specs.push_back({"rgba-unassociated-"+std::to_string(orientation),4,8,PHOTOMETRIC_RGB,EXTRASAMPLE_UNASSALPHA,orientation});
        }
        specs.push_back({"rgba-associated",4,8,PHOTOMETRIC_RGB,EXTRASAMPLE_ASSOCALPHA});
        specs.push_back({"rgba16-associated",4,16,PHOTOMETRIC_RGB,EXTRASAMPLE_ASSOCALPHA});
        specs.push_back({"rgba16-unassociated",4,16,PHOTOMETRIC_RGB,EXTRASAMPLE_UNASSALPHA});
        specs.push_back({"gray",1,8,PHOTOMETRIC_MINISBLACK});
        specs.push_back({"gray-alpha",2,8,PHOTOMETRIC_MINISBLACK,EXTRASAMPLE_UNASSALPHA});
        specs.push_back({"gray-alpha-associated",2,8,PHOTOMETRIC_MINISBLACK,EXTRASAMPLE_ASSOCALPHA});
        specs.push_back({"gray16-alpha",2,16,PHOTOMETRIC_MINISBLACK,EXTRASAMPLE_UNASSALPHA});
        specs.push_back({"gray16-alpha-associated",2,16,PHOTOMETRIC_MINISBLACK,EXTRASAMPLE_ASSOCALPHA});
        specs.push_back({"gray-white-alpha",2,8,PHOTOMETRIC_MINISWHITE,EXTRASAMPLE_UNASSALPHA});
        specs.push_back({"gray-alpha-planar",2,8,PHOTOMETRIC_MINISBLACK,EXTRASAMPLE_UNASSALPHA,1,COMPRESSION_NONE,PLANARCONFIG_SEPARATE});
        specs.push_back({"gray-white",1,8,PHOTOMETRIC_MINISWHITE});
        specs.push_back({"gray16",1,16,PHOTOMETRIC_MINISBLACK});
        specs.push_back({"rgb16",3,16,PHOTOMETRIC_RGB});
        specs.push_back({"palette",1,8,PHOTOMETRIC_PALETTE});
        specs.push_back({"rgb-planar",3,8,PHOTOMETRIC_RGB,0,1,COMPRESSION_NONE,PLANARCONFIG_SEPARATE});
        for(unsigned compression:{COMPRESSION_LZW,COMPRESSION_PACKBITS,COMPRESSION_ADOBE_DEFLATE})
            specs.push_back({"rgb-compression-"+std::to_string(compression),3,8,PHOTOMETRIC_RGB,0,1,compression});
        for(const auto& spec:specs) {
            auto path=dir/(spec.name+".tif");generated.push_back(path);write_fixture(path,spec);
            if(spec.name=="gray-alpha-planar") {
                bool rejected=false;
                try {runtime::import_tiff_rgba(path);} catch(const std::runtime_error& e) {
                    rejected=std::string(e.what()).find("planar grayscale")!=std::string::npos;
                }
                require(rejected,"unreconstructed planar grayscale silently accepted");
                continue;
            }
            const auto image=runtime::import_tiff_rgba(path);
            require(image.pixels.width()==4 && image.pixels.height()==2 && image.pixels.format()==0x1908,"TIFF dimensions/format wrong");
            const auto clip=runtime::image_clip::import_tiff_frame(path);
            require(clip.pixels.format()==image.pixels.format() && clip.pixels.width()==image.pixels.width()
                && clip.pixels.height()==image.pixels.height()
                && std::ranges::equal(clip.pixels.pixels(),image.pixels.pixels()),"imageClip TIFF import changed pixels");
            for(int memory_type:{0,1}) {
                const std::array<fs::path,2> paths{path,path};
                const auto loaded=runtime::image_clip::load_ordinary_clip(paths,{memory_type,true,true},[](const auto& source) {
                    auto imported=runtime::import_tiff_rgba(source);
                    return runtime::image_clip::ImportedFrame{std::move(imported.pixels),std::move(imported.diagnostics)};
                });
                require(loaded.count()==2 && loaded.layout().last_level==0 &&
                    std::ranges::equal(loaded.frame(1),image.pixels.pixels()),"TIFF clip loader changed packed frame");
                if(spec.name=="rgb-orientation-1") {
                    runtime::PictureData displayed;displayed.set_format(loaded.layout().format);
                    displayed.set_size(loaded.layout().width,loaded.layout().height);displayed.write(loaded.frame(1));
                    test_render(displayed);
                }
            }
            if(spec.name=="rgba-unassociated-1") {
                const auto pixels=image.pixels.pixels();
                require(pixels[0]==6 && pixels[1]==6 && pixels[2]==7 && pixels[3]==64,"unassociated alpha not converted to associated RGBA");
            }
            if(spec.name=="gray-alpha" || spec.name=="gray-alpha-associated" || spec.name=="gray-white-alpha") {
                const auto pixels=image.pixels.pixels();
                for(std::size_t i=3;i<pixels.size();i+=4) require(pixels[i]==255,"native 8-bit grayscale alpha quirk lost");
                require(pixels[0]==(spec.photo==PHOTOMETRIC_MINISWHITE?233:22),"native grayscale intensity altered");
            }
            record(path,image);
        }
        for(int i=2;i<argc;++i) record(argv[i],runtime::import_tiff_rgba(argv[i]));
        for(const auto& path:{dir/"absent.tif",dir/"fixtures.tsv"}) {
            bool rejected=false;try {runtime::import_tiff_rgba(path);} catch(const std::exception&) {rejected=true;}
            require(rejected,"invalid/missing TIFF silently accepted");
        }
        manifest.close();require(bool(manifest),"manifest write failed");
        if(!keep) {for(const auto& path:generated) fs::remove(path);fs::remove(dir);}
        std::cout<<"TIFF import cases="<<cases<<" render=passed failure-paths=passed explicit-unsupported=1\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}

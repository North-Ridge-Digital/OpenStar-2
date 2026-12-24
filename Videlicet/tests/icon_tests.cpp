#include "videlicet/icon.hpp"
#include "videlicet/texture.hpp"
#include "videlicet/picture_icon.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/render.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <source_location>
using videlicet::runtime::Icon;
void check(bool value,const std::source_location at=std::source_location::current()){if(!value)throw std::runtime_error("icon assertion at "+std::to_string(at.line()));}
template<class F> void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}check(failed);}
int main(int argc,char** argv){try {
    const std::vector<std::uint8_t> rgb{0,10,254,255,13,32};
    const auto icon=Icon::from_rgb(1,2,rgb);check(icon.width()==1 && icon.height()==2);
    check(icon.packed()[0]==0 && icon.packed()[1]==1 && icon.packed()[2]==0 && icon.packed()[3]==2);
    auto expected=std::string("P6 1 2 255 ");std::vector<std::uint8_t> bytes(expected.begin(),expected.end());
    bytes.insert(bytes.end(),rgb.begin(),rgb.end());check(icon.save_bytes()==bytes);
    const auto wide=Icon::from_rgb(256,1,std::vector<std::uint8_t>(768,209));
    check(wide.packed()[0]==1 && wide.packed()[1]==0 && wide.width()==256);
    rejects([&]{Icon::from_rgb(65536,0,{});});rejects([&]{Icon::from_rgb(2,2,rgb);});
    // ICON::Load 005CC380: the file Save wrote loads back; a comment line after the magic is skipped; a short file, another magic and zero sizes load as nothing
    {
        const auto loaded=Icon::load_bytes(bytes);check(loaded && loaded->width()==1 && loaded->height()==2 && std::vector<std::uint8_t>(loaded->rgb().begin(),loaded->rgb().end())==rgb);
        std::string commented="P6\n# made by a test\n1 2\n255\n";std::vector<std::uint8_t> with_comment(commented.begin(),commented.end());
        with_comment.insert(with_comment.end(),rgb.begin(),rgb.end());
        const auto from_comment=Icon::load_bytes(with_comment);check(from_comment && from_comment->width()==1 && from_comment->height()==2 && from_comment->rgb()[5]==32);
        auto shortened=bytes;shortened.pop_back();check(!Icon::load_bytes(shortened));
        std::string other="P3 1 1 255 abc";check(!Icon::load_bytes(std::vector<std::uint8_t>(other.begin(),other.end())));
        std::string zero="P6 0 2 255 ";check(!Icon::load_bytes(std::vector<std::uint8_t>(zero.begin(),zero.end())));
        std::string no_maxval="P6 1 1 ";check(!Icon::load_bytes(std::vector<std::uint8_t>(no_maxval.begin(),no_maxval.end())));
    }
    check(Icon::filename("db","/a")=="db/a.icon");
    check(Icon::filename("db/","a.icon")=="db//a.icon.icon");
    for(unsigned format:{0x1906u,0x1909u,0x190au,0x1907u,0x1908u}) {
        const unsigned channels=format==0x190a?2:format==0x1907?3:format==0x1908?4:1;
        std::vector<std::uint8_t> input;
        for(unsigned v:{0u,100u,200u,240u})for(unsigned c=0;c<channels;++c)input.push_back(std::uint8_t(v));
        check(videlicet::render::texture_scale_native(2,2,format,input,2,2)==input);
        check(videlicet::render::texture_scale_native(2,2,format,input,1,1)==std::vector<std::uint8_t>(channels,135));
        const auto enlarged=videlicet::render::texture_scale_native(2,2,format,input,4,4);
        check(enlarged[0]==178 && enlarged.back()==240); // Native -78 byte-store wrap.
    }
    rejects([&]{videlicet::render::texture_scale_native(0,2,0x1908,{},4,4);});
    // Original MMX LA kernel interleaves four output pixels as 0,2,1,3.
    // Both channels travel together; the small scalar branch stays sequential.
    for(unsigned size:{8u,16u,32u}) {
        std::vector<std::uint8_t> source(size*size*2);
        for(unsigned y=0;y<size;++y)for(unsigned x=0;x<size;++x) {
            source[(y*size+x)*2]=std::uint8_t(x*4);
            source[(y*size+x)*2+1]=std::uint8_t(200-x*4);
        }
        const auto reduced=videlicet::render::texture_half(size,size,0x190a,source);
        for(unsigned y=0;y<size/2;++y)for(unsigned x=0;x<size/2;++x) {
            const auto sx=size>=16?((x&~3u)|((x&1u)<<1)|((x&2u)>>1)):x;
            check(reduced[(y*(size/2)+x)*2]==sx*8+2);
            check(reduced[(y*(size/2)+x)*2+1]==198-sx*8);
        }
    }
    videlicet::runtime::StillPicture picture(false);
    picture.original().set_format(0x1908);picture.original().set_size(2,1);
    picture.original().write(std::vector<std::uint8_t>{10,20,30,40,50,60,70,80});
    auto thumbnail=videlicet::render::picture_icon(picture,2,2);
    check(std::vector<std::uint8_t>(thumbnail.rgb().begin(),thumbnail.rgb().end())==
        std::vector<std::uint8_t>{10,20,30,50,60,70,40,40,40,80,80,80});
    // Native create_icon selects its layout by pixel format, not alpha content.
    // Some mounted historical icons match RGB despite an RGBA companion asset;
    // that is not permission to discard an opaque source's alpha panel.
    picture.original().write(std::vector<std::uint8_t>{10,20,30,255,50,60,70,255});
    thumbnail=videlicet::render::picture_icon(picture,2,2);
    check(std::vector<std::uint8_t>(thumbnail.rgb().begin(),thumbnail.rgb().end())==
        std::vector<std::uint8_t>{10,20,30,50,60,70,255,255,255,255,255,255});
    picture.original().set_size(1,2);
    picture.original().write(std::vector<std::uint8_t>{10,20,30,40,50,60,70,80});
    thumbnail=videlicet::render::picture_icon(picture,2,2);
    check(std::vector<std::uint8_t>(thumbnail.rgb().begin(),thumbnail.rgb().end())==
        std::vector<std::uint8_t>{50,60,70,80,80,80,10,20,30,40,40,40});
    picture.original().set_size(4,4);picture.original().write(std::vector<std::uint8_t>(64,80));
    // Default 64 square selects GLU; 4 square selects native half-scaling.
    for(unsigned size:{4u,64u}) {
        const auto generated=videlicet::render::picture_icon(picture,size,size);
        const auto data=generated.rgb();
        check(data[(size/4)*3]==80 && data[0]==209);
    }
    picture.original().release_data();
    thumbnail=videlicet::render::picture_icon(picture,0,7);
    check(thumbnail.width()==64 && thumbnail.height()==64 && thumbnail.rgb()[0]==209);
    const auto blank=Icon::from_rgb(64,64,std::vector<std::uint8_t>(64*64*3,80));
    const auto globe=videlicet::render::add_globe_icon(blank,62,62);
    const auto color=[&](const Icon& value,unsigned x,unsigned y){
        const auto p=value.rgb().subspan((y*value.width()+x)*3,3);return std::vector<std::uint8_t>(p.begin(),p.end());
    };
    check(color(globe,55,55)==std::vector<std::uint8_t>{16,96,144});
    check(color(globe,51,59)==std::vector<std::uint8_t>{64,112,16});
    check(color(globe,0,0)==std::vector<std::uint8_t>{80,80,80});
    check(color(globe,55,46)==std::vector<std::uint8_t>{209,209,209});
    check(color(globe,55,45)[0]>80 && color(globe,55,45)[0]<209); // Feathered halo.
    check(color(globe,59,55)[0]<64); // Right-side land shading.
    rejects([&]{videlicet::render::add_globe_icon(blank,0,0);}); // Native negative-address access.
    picture.original().set_format(0x1907);picture.original().set_size(64,64);
    picture.original().write(std::vector<std::uint8_t>(64*64*3,80));
    picture.georeference()=videlicet::scene::Georeference{};
    const auto no_geo=videlicet::render::picture_icon(picture);
    check(color(no_geo,0,0)==std::vector<std::uint8_t>{80,80,80});
    picture.georeference()->type=7;
    const auto geographic=videlicet::render::picture_icon(picture);
    check(color(geographic,0,0)==std::vector<std::uint8_t>{209,209,209});
    check(color(geographic,55,55)==std::vector<std::uint8_t>{16,96,144});
    if(argc>2) {
        check(!std::filesystem::exists(argv[2]));
        videlicet::render::Image preview;preview.width=preview.height=64;
        for(std::size_t i=0;i<geographic.rgb().size();i+=3) {
            preview.rgba.insert(preview.rgba.end(),geographic.rgb().begin()+i,geographic.rgb().begin()+i+3);
            preview.rgba.push_back(255);
        }
        videlicet::render::save_png(argv[2],preview);
    }
    // Optional read-only comparison with a mounted native saved 64x64 icon.
    if(argc>1) {
        std::ifstream stream(argv[1],std::ios::binary);check(bool(stream));
        std::vector<std::uint8_t> original{std::istreambuf_iterator<char>(stream),{}};
        const std::string header="P6 64 64 255 ";check(original.size()==header.size()+64*64*3);
        check(std::equal(header.begin(),header.end(),original.begin()));
        check(Icon::from_rgb(64,64,std::span(original).subspan(header.size())).save_bytes()==original);
        std::cout<<"Native saved icon byte comparison passed\n";
    }
    std::cout<<"Icon serialization tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

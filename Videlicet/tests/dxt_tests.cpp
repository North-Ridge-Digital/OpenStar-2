#include "videlicet/dxt.hpp"
#include "videlicet/still_picture.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace videlicet::runtime;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
std::string hex(const std::vector<std::uint8_t>& data) {std::string s;for(auto b:data){s+="0123456789ABCDEF"[b>>4];s+="0123456789ABCDEF"[b&15];}return s;}
int main(int argc,char** argv) {try {
    std::ofstream fixture;if(argc>1) {fixture.open(argv[1]);check(bool(fixture),"fixture open failed");}
    std::vector<std::uint8_t> red(64);for(unsigned i=0;i<16;++i){red[4*i]=255;red[4*i+3]=255;}
    check(compress_picture_dxt(red,4,4,1)==std::vector<std::uint8_t>{0,248,0,248,0,0,0,0},"solid red DXT1 differs");
    check(compress_picture_dxt(red,4,4,3)==std::vector<std::uint8_t>{255,255,73,146,36,73,146,36,0,248,0,248,0,0,0,0},"solid alpha DXT5 index ties differ");
    StillPicture picture(false);
    check(picture.compression_level()==4 && picture.compression()==3,"save and draw defaults conflated");
    check(!picture.set_compression_level(0),"missing pixels accepted");
    picture.original().set_format(0x1907);picture.original().set_size(4,4);
    picture.original().set_original_size(20,30);
    std::vector<std::uint8_t> rgb(48);for(unsigned i=0;i<16;++i)rgb[i*3]=255;
    picture.original().write(rgb);
    check(picture.set_compression_level(1),"RGB save mode rejected");picture.create_compression();
    check(picture.compression()==3 && picture.compression_level()==1,"save changed draw mode");
    check(picture.original().format()==0x1908 && picture.original().original_width()==20 && picture.original().original_height()==30,"conversion metadata lost");
    check(std::vector<std::uint8_t>(picture.original().pixels().begin(),picture.original().pixels().end())==red,"RGB conversion differs");
    const auto saved=[&](unsigned mode) {const auto& c=picture.saved_compressed();return std::vector<std::uint8_t>(c.data(mode),c.data(mode)+c.size(mode));};
    const auto first=saved(1);check(first==compress_picture_dxt(red,4,4,1),"owner DXT1 differs");
    auto black=red;for(unsigned i=0;i<16;++i)black[i*4]=0;
    picture.original().write(black);picture.create_compression();check(saved(1)==first,"same-mode cache not retained");
    check(picture.set_compression_level(2) && picture.compression_level()==3,"mode 2 normalization differs");
    picture.create_compression();check(saved(3)==compress_picture_dxt(black,4,4,3),"mode switch did not rebuild");
    check(picture.set_compression_level(0),"disabled save mode rejected");picture.create_compression();
    check(picture.saved_compressed().id()==3 && picture.saved_compressed().size(3)==16,"disabled compression cleared cache");
    picture.original().set_size(3,4);check(!picture.set_compression_level(1) && picture.compression_level()==0,"invalid dimensions changed mode");
    picture.apply_loaded_compression(1);bool invalid=false;
    try{picture.create_compression();}catch(const std::runtime_error&){invalid=true;}
    check(invalid && picture.saved_compressed().size(3)==16,"invalid recreation lost prior cache");
    picture.original().set_size(4,4);picture.original().write(black);
    picture.create_compression();check(saved(1)==compress_picture_dxt(black,4,4,1),"cache mode replacement differs");
    picture.free_pixel_data();check(picture.saved_compressed().id()==1 && picture.saved_compressed().size(1)==0,"free did not retain empty cache ID");
    check(!picture.set_compression_level(3) && picture.compression_level()==1,"absent original changed save level");
    picture.original().set_size(4,4);picture.original().write(red);picture.create_compression();
    check(saved(1)==first,"released cache was not recreated");
    picture.original().set_format(0x1906);
    check(!picture.set_compression_level(3) && picture.compression_level()==1,"alpha-only save mode accepted");
    check(picture.set_compression_level(17) && picture.compression_level()==17,"unrecognized save mode not retained");
    PictureLoadPolicy loaded;loaded.compression_mode=3;picture.apply_load_policy(loaded);
    check(picture.compression_level()==3 && picture.compression()==3,"loaded saved level missing");
    std::uint32_t random=751;unsigned cases=0;
    for(unsigned width:{4u,8u,12u}) for(unsigned height:{4u,8u,12u}) for(unsigned pattern=0;pattern<30;++pattern) {
        std::vector<std::uint8_t> bytes(width*height*4);
        for(std::size_t i=0;i<bytes.size();++i) {
            random^=random<<13;random^=random>>17;random^=random<<5;
            bytes[i]=pattern<5?std::uint8_t(pattern*63):pattern<10?std::uint8_t(i*(pattern-4)):std::uint8_t(random);
        }
        for(unsigned mode:{1u,3u}) {
            const auto encoded=compress_picture_dxt(bytes,width,height,mode);
            check(encoded.size()==width*height/(mode==1?2:1),"DXT output size differs");
            if(fixture.is_open()) fixture<<width<<'\t'<<height<<'\t'<<mode<<'\t'<<hex(bytes)<<'\t'<<hex(encoded)<<'\n';
            ++cases;
        }
    }
    for(unsigned mode:{0u,2u,4u}) {bool rejected=false;try{compress_picture_dxt(red,4,4,mode);}catch(const std::invalid_argument&){rejected=true;}check(rejected,"unsupported DXT mode accepted");}
    bool rejected=false;try{compress_picture_dxt(red,3,4,1);}catch(const std::invalid_argument&){rejected=true;}check(rejected,"non-block DXT dimensions accepted");
    if(fixture.is_open()){fixture.close();check(bool(fixture),"fixture write failed");}
    std::cout<<"DXT cases="<<cases<<" passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

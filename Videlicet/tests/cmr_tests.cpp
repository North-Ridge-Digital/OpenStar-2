#include "videlicet/cmr.hpp"
#include "videlicet/render.hpp"
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace videlicet;

namespace {
void require(bool ok,const char* what) {if(!ok) throw std::runtime_error(what);}

void le32(std::vector<std::uint8_t>& out,std::int32_t v) {
    for(unsigned k=0;k<4;++k) out.push_back(std::uint8_t(std::uint32_t(v)>>(8*k)));
}
// Runs (<0x80) and literal packets (0x80|n), the two plain packet kinds.
std::vector<std::uint8_t> encode(const std::vector<std::uint8_t>& values) {
    std::vector<std::uint8_t> out;
    std::size_t i=0;
    while(i<values.size()) {
        std::size_t run=1;
        while(i+run<values.size() && run<127 && values[i+run]==values[i]) ++run;
        if(run>=3) {out.push_back(std::uint8_t(run));out.push_back(values[i]);i+=run;continue;}
        std::size_t n=0;
        while(i+n<values.size() && n<63) ++n;
        out.push_back(std::uint8_t(0x80|n));
        for(std::size_t k=0;k<n;++k) out.push_back(values[i+k]);
        i+=n;
    }
    return out;
}
// Synthetic level-0 pixel at column x, row y (row 0 = south).
std::array<std::uint8_t,4> pixel(int x,int y) {return {std::uint8_t(x&0xFF),std::uint8_t(y&0xFF),std::uint8_t((x/4)&0xFF),0xFF};}

std::filesystem::path write_fixture(const std::filesystem::path& path,int width,int height,bool licensed=false) {
    std::vector<std::uint8_t> file(0xCC,0);
    const std::string magic=licensed?"Licensed Curious MultiRes Image":"Curious MultiRes Image";
    std::copy(magic.begin(),magic.end(),file.begin());
    std::vector<std::uint8_t> ints;
    const std::int32_t header[26]={0xCC,width,height,32,512,512,1,19,3,1,
                                   40,40,30,30, 0,0,50000000,50000000,
                                   -100,-90,-100,-90, 0,0,0,0};
    for(auto v:header) le32(ints,v);
    std::copy(ints.begin(),ints.end(),file.begin()+0x20);
    // Levels until the tile span exceeds an image dimension.
    std::vector<std::pair<int,int>> levels;
    for(int level=0;;++level) {
        const int span=512<<level;
        if(level && (span>height || span>width)) break;
        levels.push_back({int(std::ceil(double(width)/span)),int(std::ceil(double(height)/span))});
    }
    std::size_t tiles=0;for(auto [c,r]:levels) tiles+=std::size_t(c)*r;
    const std::size_t table=file.size();
    file.resize(file.size()+8*tiles);
    std::size_t index=0;
    for(std::size_t level=0;level<levels.size();++level) {
        const auto [cols,rows]=levels[level];
        const int lw=int(std::ceil(width/double(1<<level))),lh=int(std::ceil(height/double(1<<level)));
        for(int row=0;row<rows;++row) for(int col=0;col<cols;++col,++index) {
            const std::uint64_t offset=file.size();
            for(unsigned b=0;b<8;++b) file[table+8*index+b]=std::uint8_t(offset>>(8*(7-b)));
            const int w=std::min(512,lw-col*512),h=std::min(512,lh-row*512);
            for(int y=0;y<h;++y) for(int c=0;c<4;++c) {
                std::vector<std::uint8_t> values;
                for(int x=0;x<w;++x) values.push_back(pixel((col*512+x)<<level,(row*512+y)<<level)[c]);
                const auto packed=encode(values);
                le32(file,std::int32_t(packed.size()));
                file.insert(file.end(),packed.begin(),packed.end());
            }
        }
    }
    std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(file.data()),std::streamsize(file.size()));
    return path;
}
}

int main() {
    try {
        // Scanline packets (sub_100023D0): run, literal, and delta with both nibble escapes.
        {
            std::uint8_t out[8]={};
            const std::vector<std::uint8_t> run={0x03,0x42, 0x82,0x10,0x20};
            require(cmr::decode_scanline(run,out,1,5),"run+literal decode");
            require(out[0]==0x42 && out[2]==0x42 && out[3]==0x10 && out[4]==0x20,"run+literal values");
            // 0xC5: five values from 100. 0x8F: high 8 -> +1, low F -> full byte 0x73.
            // 0xF3 high F escapes: (0x5A & 0xF0) | (0xF3 & 0x0F) = 0x53; then low A -> +3.
            const std::vector<std::uint8_t> delta={0xC5,100, 0x8F,0x73, 0xF3,0x5A};
            std::uint8_t d[5]={};
            require(cmr::decode_scanline(delta,d,1,5),"delta packet consumes exactly");
            require(d[0]==100 && d[1]==101,"delta first value and nibble step");
            require(d[2]==0x73,"delta low-nibble escape reads a full byte");
            require(d[3]==0x53,"delta high-nibble escape joins low nibble with next high nibble");
            require(d[4]==0x56,"delta low nibble of the joined byte");
            std::uint8_t small[2]={};
            require(!cmr::decode_scanline(std::vector<std::uint8_t>{0x05,1},small,1,2),"overflow rejected");
            std::uint8_t exact[2]={};
            require(!cmr::decode_scanline(std::vector<std::uint8_t>{0x02,1,0x00},exact,1,2),"unconsumed input rejected");
        }
        const auto dir=std::filesystem::temp_directory_path()/"videlicet_cmr_tests";
        std::filesystem::create_directories(dir);
        const auto path=write_fixture(dir/"fixture.cmr",600,520);
        cmr::File file(path);
        const auto& h=file.header();
        require(!h.licensed && h.width==600 && h.height==520 && h.codec==1,"header fields");
        require(std::abs(h.latitude[0]-40)<1e-12 && std::abs(h.latitude[2]-30.5)<1e-12,"integer + 1e-8 fraction bounds");
        require(h.longitude[0]==-100 && h.longitude[1]==-90,"longitude bounds");
        require(file.max_level()==0,"level count stops when the tile span exceeds the image");
        {
            std::vector<std::uint8_t> tile(512*512*4,0xEE);
            int error=0;
            require(file.read_tile(tile,1,1,0,error) && error==0,"edge tile read");
            // Tile (1,1) covers columns 512..599 (88 wide) and rows 512..519 (8 high).
            const auto want=pixel(512+5,512+3);
            require(std::equal(want.begin(),want.end(),&tile[(3*512+5)*4]),"edge tile pixel");
            require(tile[(3*512+88)*4]==0 && tile[(8*512)*4]==0,"edge tile clears beyond the cropped area");
            require(!file.read_tile(tile,2,0,0,error) && error==5,"tile range error 5");
            require(!file.read_tile(tile,0,0,1,error) && error==6,"level error 6");
        }
        {
            const auto box=cmr::update_box(h);
            require(box.west==-100 && box.east==-90 && box.south==30.5f && box.north==40,"UpdateBox from a zero wrapper");
            require(std::abs(cmr::global_units_to_degrees(3,60,60.075f)-2.0f)<1e-4f,"nautical miles at 60N");
            require(!cmr::make_request(box,-80,35,1,100,100),"center outside the bbox is refused");
            const auto r=cmr::make_request(box,-99,35,4,200,100);
            require(r && r->west==-100 && r->east==-97,"longitude span clamped to the bbox");
            require(std::abs(r->north-r->south-1.5f)<1e-6f && std::abs((r->north+r->south)/2-35)<1e-6f,
                    "latitude span = lon span / aspect, centered, not clamped");
        }
        {
            std::uint8_t src[2*2*4],dst[2*2*4];
            for(int k=0;k<16;++k) src[k]=std::uint8_t(k*10);
            cmr::resample_rgba(2,2,src,2,2,dst);
            require(std::equal(src,src+16,dst),"unit-scale resample is an exact copy");
        }
        {
            // Whole-file request at native size: row 0 is the south edge.
            const cmr::Request r{-100,30.5f,-90,40,600,520};
            const auto image=cmr::image_from_cmr(file,r);
            require(image.size()==600u*520*4,"image size");
            const auto want=pixel(300,200);
            int close=0;
            for(int c=0;c<3;++c) close+=std::abs(int(image[(200*600+300)*4+c])-int(want[c]))<=2;
            require(close==3,"image_from_cmr reproduces the source orientation");
        }
        {
            const auto licensed=write_fixture(dir/"licensed.cmr",600,520,true);
            bool threw=false;
            try {cmr::File{licensed};} catch(const std::exception& e) {threw=std::string(e.what()).find("licensed")!=std::string::npos;}
            require(threw,"licensed CMR refused with an explicit reason");
        }
        // Opt-in: VIDELICET_CMR_DIR pointing at the i2 map folder (i2_US_Enhanced_EC.cmr).
        if(const char* maps=std::getenv("VIDELICET_CMR_DIR")) {
            cmr::File real(std::filesystem::path(maps)/"i2_US_Enhanced_EC.cmr");
            const auto box=cmr::update_box(real.header());
            // NowMetroMap (Enhanced LOT8): CmrLon -84.338, CmrLat 33.7963, 150.006 nmi, 580x224.
            const auto width=cmr::global_units_to_degrees(3,33.7963f,150.006f);
            const auto r=cmr::make_request(box,-84.338f,33.7963f,width,580,224);
            require(r.has_value(),"real request");
            const auto image=cmr::image_from_cmr(real,*r);
            std::size_t opaque=0;for(std::size_t k=3;k<image.size();k+=4) opaque+=image[k]!=0;
            require(opaque==image.size()/4,"real Atlanta basemap is fully covered");
            std::cout<<"real CMR request W"<<r->west<<" S"<<r->south<<" E"<<r->east<<" N"<<r->north<<"\n";
            // i2_US_Enhanced_EC_v13.cmr (codec 2: JPEG colour + packed alpha rows) is the
            // file every live CWMClient reference names. Same window, same map family:
            // fully opaque and close to the codec-1 file's colours.
            cmr::File v13(std::filesystem::path(maps)/"i2_US_Enhanced_EC_v13.cmr");
            require(v13.header().codec==2,"v13 is a codec-2 file");
            const auto r13=cmr::make_request(cmr::update_box(v13.header()),-84.338f,33.7963f,width,580,224);
            require(r13.has_value(),"v13 request");
            const auto image13=cmr::image_from_cmr(v13,*r13);
            std::size_t opaque13=0;double difference=0;
            for(std::size_t k=0;k<image13.size();++k) {
                if(k%4==3) opaque13+=image13[k]==255;
                else difference+=std::abs(int(image13[k])-int(image[k]));
            }
            difference/=double(image13.size()/4*3);
            std::cout<<"v13 mean channel difference to the codec-1 file: "<<difference<<"\n";
            require(opaque13==image13.size()/4,"v13 Atlanta basemap is fully opaque");
            require(difference<24.0,"v13 decodes to the same map (JPEG colours, same region)");
            if(const char* dump=std::getenv("VIDELICET_CMR_DUMP")) {
                videlicet::render::Image a{580,224,image},b{580,224,image13};
                videlicet::render::save_png(std::filesystem::path(dump)/"enhanced.png",a);
                videlicet::render::save_png(std::filesystem::path(dump)/"enhanced_v13.png",b);
                // The LOT8 Jan-2017 RegionalRadar window (Pecos NM, 400 nmi).
                const auto nm=cmr::make_request(cmr::update_box(v13.header()),-105.68f,35.57f,
                                                cmr::global_units_to_degrees(3,35.57f,400.0f),580,224);
                if(nm) {
                    videlicet::render::Image c{580,224,cmr::image_from_cmr(v13,*nm)};
                    videlicet::render::save_png(std::filesystem::path(dump)/"pecos_v13.png",c);
                }
            }
        }
        std::cout<<"CMR tests passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"CMR test failure: "<<e.what()<<"\n";
        return 1;
    }
}

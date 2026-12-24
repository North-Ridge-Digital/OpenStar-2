// Curious image files (viz.exe isCuriousImageFromMemory 004E1300, import_curious_data_from_memory 004E1930, convertToUtf8 005B72B0) and the TIFF reads from memory
// (GeoRefGeotiff::libtiffLoadImageFromMemory 004C9270, readGTiff 100023F0's tags)
#include "videlicet/curious_image.hpp"
#include "videlicet/tiff_image.hpp"
#include <tiffio.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace videlicet::runtime;
namespace fs=std::filesystem;
namespace {
void require(bool value,const std::string& message) {if(!value) throw std::runtime_error(message);}
using Bytes=std::vector<std::uint8_t>;
void put32(Bytes& b,std::size_t at,std::uint32_t v) {for(int i=0;i<4;++i) b[at+i]=std::uint8_t(v>>(8*i));}
void add_string(Bytes& b,const std::string& text) {
    const auto at=b.size();b.resize(at+4);put32(b,at,std::uint32_t(text.size()));
    b.insert(b.end(),text.begin(),text.end());
}
// a curious file: header, main name, entries, the image bytes
Bytes curious_file(std::int32_t main,const std::string* name,const std::vector<std::string>& entries,const Bytes& image) {
    Bytes b(64,0);
    std::memcpy(b.data(),"curiousImageFile",16);
    put32(b,16,1);
    if(name) add_string(b,*name); else {b.resize(b.size()+4);}
    for(const auto& e:entries) add_string(b,e);
    put32(b,20,std::uint32_t(b.size()));
    put32(b,24,std::uint32_t(image.size()));
    put32(b,28,std::uint32_t(main));
    put32(b,32,std::uint32_t(entries.size()));
    b.insert(b.end(),image.begin(),image.end());
    return b;
}
// a 3 x 2 RGB TIFF, top left: value 10 + 40 c + 5 x + 20 y; `geo` adds ModelPixelScale (33550, three doubles)
Bytes tiff_bytes(const fs::path& path,bool geo) {
    {
        std::unique_ptr<TIFF,decltype(&TIFFClose)> out(TIFFOpen(path.string().c_str(),"w"),TIFFClose);
        require(bool(out),"fixture open failed");
        if(geo) {
            static const TIFFFieldInfo info[]={{33550,-1,-1,TIFF_DOUBLE,FIELD_CUSTOM,1,1,const_cast<char*>("ModelPixelScale")}};
            TIFFMergeFieldInfo(out.get(),info,1);
        }
        TIFFSetField(out.get(),TIFFTAG_IMAGEWIDTH,3u);TIFFSetField(out.get(),TIFFTAG_IMAGELENGTH,2u);
        TIFFSetField(out.get(),TIFFTAG_SAMPLESPERPIXEL,3u);TIFFSetField(out.get(),TIFFTAG_BITSPERSAMPLE,8u);
        TIFFSetField(out.get(),TIFFTAG_PHOTOMETRIC,PHOTOMETRIC_RGB);TIFFSetField(out.get(),TIFFTAG_PLANARCONFIG,PLANARCONFIG_CONTIG);
        TIFFSetField(out.get(),TIFFTAG_ORIENTATION,ORIENTATION_TOPLEFT);TIFFSetField(out.get(),TIFFTAG_ROWSPERSTRIP,1u);
        if(geo) {const double scale[3]={0.5,0.25,0};TIFFSetField(out.get(),33550,3,scale);}
        for(unsigned y=0;y<2;++y) {
            std::uint8_t row[9];
            for(unsigned x=0;x<3;++x) for(unsigned c=0;c<3;++c) row[x*3+c]=std::uint8_t(10+40*c+5*x+20*y);
            require(TIFFWriteScanline(out.get(),row,y,0)>=0,"fixture write failed");
        }
    }
    std::ifstream in(path,std::ios::binary);
    return Bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
}
void check_pixels(const TiffImage& image,const char* what) {
    require(image.pixels.width()==3 && image.pixels.height()==2 && image.pixels.format()==0x1908,std::string(what)+": 3 x 2 RGBA");
    const auto px=image.pixels.pixels();
    for(unsigned row=0;row<2;++row) for(unsigned x=0;x<3;++x) {
        const unsigned y=1-row;  // TIFFReadRGBAImage: bottom row first
        for(unsigned c=0;c<3;++c) require(px[(row*3+x)*4+c]==10+40*c+5*x+20*y,std::string(what)+": colour");
        require(px[(row*3+x)*4+3]==255,std::string(what)+": alpha");
    }
}
}
int main() {
    try {
        const fs::path work=fs::temp_directory_path()/"videlicet_curious_tests";
        fs::create_directories(work);
        const auto plain=tiff_bytes(work/"plain.tif",false);
        const auto geo=tiff_bytes(work/"geo.tif",true);
        // memory reads equal the file read; the tag test
        check_pixels(import_tiff_rgba(std::span<const std::uint8_t>(plain)),"memory TIFF");
        check_pixels(import_tiff_rgba(work/"plain.tif"),"file TIFF");
        require(!tiff_has_georeference_tags(plain),"a plain TIFF has no georeference tags");
        require(tiff_has_georeference_tags(geo),"ModelPixelScale is a georeference tag");
        const Bytes junk{'n','o','t',' ','a',' ','t','i','f','f'};
        require(!tiff_has_georeference_tags(junk),"bytes libtiff cannot open have none");
        bool threw=false;
        try {(void)import_tiff_rgba(std::span<const std::uint8_t>(junk));} catch(const std::runtime_error&) {threw=true;}
        require(threw,"a memory read of junk fails");
        // names
        require(curious::curious_name("a/b.cti") && curious::curious_name("x.CTI") && !curious::curious_name("x.Cti") && !curious::curious_name("x.cti.tif") && !curious::curious_name("cti"),"curious names");
        // convertToUtf8
        const auto conv=[](std::initializer_list<int> v) {Bytes b;for(int x:v) b.push_back(std::uint8_t(x));return curious::convert_to_utf8(b);};
        require(conv({'B','e','t',0xC3,0xA9})=="Bet\xE9","a two byte sequence becomes one byte");
        require(conv({'a',0xC3})=="a","a lead byte at the end is dropped");
        require(conv({'a',0,'b'})=="a","the result ends at a 0 byte");
        require(conv({0xE2,0x82,0xAC})=="\xE2\x82\xAC","three byte sequences are copied as they are");
        require(conv({0xC4,0x80})==std::string(1,char(0)).substr(0,0),"0xC4 0x80 is 0x100, cut to 0: an empty string");
        // a file: main name, an entry with a 0 first byte (not added), a zero length entry (no string), two entries
        const std::string main_name="Main Co";
        const auto file=curious_file(7,&main_name,{"Alpha",std::string("\0zz",3),"","Bet\xC3\xA9"},plain);
        require(curious::curious_header(file),"the header is recognised");
        const auto read=curious::read(file);
        require(read.image.size()==plain.size() && std::equal(read.image.begin(),read.image.end(),plain.begin()),"the embedded image");
        require(read.attribution.main==7 && read.attribution.name=="Main Co","the main attribution");
        require((read.attribution.entries==std::vector<std::string>{"Alpha","Bet\xE9"}),"the attribution members");
        check_pixels(import_tiff_rgba(read.image),"embedded TIFF");
        // no main name (length 0)
        const auto unnamed=curious::read(curious_file(0,nullptr,{"One"},plain));
        require(unnamed.attribution.main==0 && unnamed.attribution.name.empty() && unnamed.attribution.entries==std::vector<std::string>{"One"},"no main name");
        // header tests: a size that does not add up, a wrong magic, a short file
        auto bad=file;bad.push_back(0);
        require(!curious::curious_header(bad),"the sizes must add up to the file size");
        auto magic=file;magic[0]='C';
        require(!curious::curious_header(magic),"the magic");
        require(!curious::curious_header(Bytes(file.begin(),file.begin()+40)),"fewer than 64 bytes");
        // an attribution past the image bytes into nothing / longer than 255 bytes
        const std::string long_name(256,'x');
        threw=false;
        try {(void)curious::read(curious_file(1,&long_name,{},plain));} catch(const curious::Error&) {threw=true;}
        require(threw,"an attribution longer than 255 bytes is not reconstructed");
        auto overrun=curious_file(1,&main_name,{"A"},plain);
        put32(overrun,32,1000);  // more entries than the file holds
        threw=false;
        try {(void)curious::read(overrun);} catch(const curious::Error&) {threw=true;}
        require(threw,"entries past the end of the file");
        fs::remove_all(work);
        std::cout<<"curious image tests passed\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}
}

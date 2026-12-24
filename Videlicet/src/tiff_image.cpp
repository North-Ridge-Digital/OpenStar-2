#include "videlicet/tiff_image.hpp"
#include <tiffio.h>
#include <algorithm>
#include <cstdarg>
#include <cstring>
#include <cstdio>
#include <limits>
#include <memory>
#include <stdexcept>

namespace videlicet::runtime {
namespace {
int diagnostic(TIFF*,void* context,const char* module,const char* format,va_list args) noexcept {
    // Never let C++ exceptions cross libtiff's C callback boundary.
    try {
        char message[2048];
        std::vsnprintf(message,sizeof(message),format,args);
        auto& messages=*static_cast<std::vector<std::string>*>(context);
        if(messages.size()<64) messages.push_back(std::string(module?module:"TIFF")+": "+message);
    } catch(...) {}
    return 1;
}
}
namespace {
// vizGeoTiffOpenFromMemory 10002D70 / openGTiffFileFromMemory 10002DC0: a client handle over the buffer (mem_tiffReadProc 10002C40 copies at most what is left,
// mem_tiffSeekProc 10002CE0, mem_tiffSizeProc 10002D40; nothing is written or mapped)
struct Memory {std::span<const std::uint8_t> bytes;std::uint64_t at=0;};
tmsize_t memory_read(thandle_t handle,void* buffer,tmsize_t size) {
    auto& memory=*static_cast<Memory*>(handle);
    if(size<=0 || memory.at>=memory.bytes.size()) return 0;
    const auto count=std::min<std::uint64_t>(std::uint64_t(size),memory.bytes.size()-memory.at);
    std::memcpy(buffer,memory.bytes.data()+memory.at,std::size_t(count));
    memory.at+=count;
    return tmsize_t(count);
}
tmsize_t memory_write(thandle_t,void*,tmsize_t) {return 0;}
toff_t memory_seek(thandle_t handle,toff_t offset,int whence) {
    auto& memory=*static_cast<Memory*>(handle);
    std::uint64_t base=0;
    if(whence==SEEK_CUR) base=memory.at; else if(whence==SEEK_END) base=memory.bytes.size();
    memory.at=base+offset;
    return memory.at;
}
int memory_close(thandle_t) {return 0;}
toff_t memory_size(thandle_t handle) {return static_cast<Memory*>(handle)->bytes.size();}
int memory_map(thandle_t,void**,toff_t*) {return 0;}
void memory_unmap(thandle_t,void*,toff_t) {}
using Options=std::unique_ptr<TIFFOpenOptions,decltype(&TIFFOpenOptionsFree)>;
Options open_options(std::vector<std::string>& diagnostics) {
    Options options(TIFFOpenOptionsAlloc(),TIFFOpenOptionsFree);
    if(!options) throw std::bad_alloc();
    TIFFOpenOptionsSetErrorHandlerExtR(options.get(),diagnostic,&diagnostics);
    TIFFOpenOptionsSetWarningHandlerExtR(options.get(),diagnostic,&diagnostics);
    TIFFOpenOptionsSetMaxSingleMemAlloc(options.get(),std::numeric_limits<std::int32_t>::max());
    return options;
}
using Handle=std::unique_ptr<TIFF,decltype(&TIFFClose)>;
Handle open_memory(Memory& memory,std::vector<std::string>& diagnostics) {
    const auto options=open_options(diagnostics);
    return Handle(TIFFClientOpenExt("memofile.tif","r",&memory,memory_read,memory_write,memory_seek,memory_close,memory_size,memory_map,memory_unmap,options.get()),TIFFClose);
}
void read_rgba(TIFF* tiff,TiffImage& result);
}
TiffImage import_tiff_rgba(const std::filesystem::path& path) {
    TiffImage result;
    const auto options=open_options(result.diagnostics);
#ifdef _WIN32
    auto* opened=TIFFOpenWExt(path.c_str(),"r",options.get());
#else
    auto* opened=TIFFOpenExt(path.c_str(),"r",options.get());
#endif
    Handle input(opened,TIFFClose);
    if(!input) throw std::runtime_error(std::string("TIFF open failed")+(result.diagnostics.empty()?"":": "+result.diagnostics.back()));
    read_rgba(input.get(),result);
    return result;
}
TiffImage import_tiff_rgba(std::span<const std::uint8_t> bytes) {
    TiffImage result;
    Memory memory{bytes};
    const auto input=open_memory(memory,result.diagnostics);
    if(!input) throw std::runtime_error(std::string("TIFF open failed")+(result.diagnostics.empty()?"":": "+result.diagnostics.back()));
    read_rgba(input.get(),result);
    return result;
}
bool tiff_has_georeference_tags(std::span<const std::uint8_t> bytes) {
    std::vector<std::string> diagnostics;
    Memory memory{bytes};
    const auto input=open_memory(memory,diagnostics);
    if(!input) return false;
    // readGTiff 100023F0 asks for ModelPixelScale 33550, ModelTransformation 34264 and ModelTiepoint 33922 (GeoTIFF's double arrays; plain libtiff reads them as anonymous
    // fields that pass their count); openGTiffFile goes on to GTIFGetDefn when one of the counts is above 0
    for(const ttag_t tag:{ttag_t(33550),ttag_t(34264),ttag_t(33922)}) {
        if(!TIFFFindField(input.get(),tag,TIFF_ANY)) continue;
        std::uint32_t count=0;
        void* values=nullptr;
        if(TIFFGetField(input.get(),tag,&count,&values) && count>0) return true;
    }
    return false;
}
namespace {
void read_rgba(TIFF* input,TiffImage& result) {
    const auto fail=[&](const char* reason)->std::runtime_error {
        return std::runtime_error(std::string(reason)+(result.diagnostics.empty()?"":": "+result.diagnostics.back()));
    };
    std::uint32_t width=0,height=0;
    if(!TIFFGetField(input,TIFFTAG_IMAGEWIDTH,&width) ||
       !TIFFGetField(input,TIFFTAG_IMAGELENGTH,&height) || !width || !height)
        throw fail("TIFF dimensions invalid");
    std::uint16_t photo=0,bits=1,samples=1,planar=PLANARCONFIG_CONTIG;
    TIFFGetField(input,TIFFTAG_PHOTOMETRIC,&photo);
    TIFFGetFieldDefaulted(input,TIFFTAG_BITSPERSAMPLE,&bits);
    TIFFGetFieldDefaulted(input,TIFFTAG_SAMPLESPERPIXEL,&samples);
    TIFFGetFieldDefaulted(input,TIFFTAG_PLANARCONFIG,&planar);
    const bool gray=photo==PHOTOMETRIC_MINISBLACK || photo==PHOTOMETRIC_MINISWHITE;
    if(gray && planar==PLANARCONFIG_SEPARATE && samples>1)
        throw std::runtime_error("native planar grayscale TIFF with extra samples is unreconstructed");
    const auto area=std::uint64_t(width)*height;
    if(area>std::uint64_t(std::numeric_limits<std::int32_t>::max())/4)
        throw std::runtime_error("TIFF RGBA size exceeds native signed allocation range");
    std::vector<std::uint32_t> raster(static_cast<std::size_t>(area));
    // vizGeoTIFFReadRGBAImage 10002BF0 passes stopOnError=0; no orientation
    // override, manual row flip, unpremultiplication or color conversion.
    if(!TIFFReadRGBAImage(input,width,height,raster.data(),0))
        throw fail("TIFF RGBA decode failed");
    std::vector<std::uint8_t> rgba(raster.size()*4);
    for(std::size_t i=0;i<raster.size();++i) {
        rgba[i*4]=TIFFGetR(raster[i]);rgba[i*4+1]=TIFFGetG(raster[i]);
        rgba[i*4+2]=TIFFGetB(raster[i]);
        // Original vizGeo's 8-bit contiguous grayscale path ignores alpha.
        // Its 16-bit path does NOT. Independent original-DLL fixtures cover
        // both alpha tags, both grayscale photometrics and these bit depths.
        rgba[i*4+3]=gray && bits==8 ? 255 : TIFFGetA(raster[i]);
    }
    result.pixels.set_format(0x1908);result.pixels.set_size(width,height);
    result.pixels.write(rgba);
}
}
}

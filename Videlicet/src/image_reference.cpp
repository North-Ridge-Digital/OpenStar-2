#include "videlicet/image_reference.hpp"
#include "videlicet/picture_data.hpp"
#include "videlicet/tiff_image.hpp"
#include <algorithm>
#include <cctype>
#include <mutex>
#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace videlicet::render {
namespace {
std::string lower(std::string value) {
    std::transform(value.begin(),value.end(),value.begin(),[](unsigned char c){return char(std::tolower(c));});
    return value;
}
std::vector<std::string> components(const std::string& text) {
    std::vector<std::string> parts;std::string current;
    for(const char c:text) {
        if(c=='\\' || c=='/') {if(!current.empty()) parts.push_back(current);current.clear();}
        else current+=c;
    }
    if(!current.empty()) parts.push_back(current);
    return parts;
}
// Search_for_image_file 5D1470 takes the location as `"file"` or `"file" "second"`
// (get_quoted_argument); with no quotes it splits at the first space instead.
struct DiskReference {std::string primary,secondary;bool valid=false;};
DiskReference parse_disk_reference(const std::string& ref) {
    std::vector<std::string> quoted;
    for(std::size_t at=0;;) {
        const auto open=ref.find('"',at);
        if(open==std::string::npos) break;
        const auto close=ref.find('"',open+1);
        if(close==std::string::npos) break;
        quoted.push_back(ref.substr(open+1,close-open-1));
        at=close+1;
    }
    DiskReference parsed;
    if(quoted.size()==1 || quoted.size()==2) {
        parsed.primary=quoted[0];
        if(quoted.size()==2) parsed.secondary=quoted[1];
    } else if(quoted.empty()) {
        const auto space=ref.find(' ');
        parsed.primary=ref.substr(0,space);
        if(space!=std::string::npos) {
            parsed.secondary=ref.substr(space+1);
            const auto first=parsed.secondary.find_first_not_of(' ');
            parsed.secondary=first==std::string::npos?"":parsed.secondary.substr(first);
        }
    } else return parsed;
    parsed.valid=!parsed.primary.empty();
    return parsed;
}
bool rooted_path(const std::string& path) {
    const char separator=static_cast<char>(92);
    return (path.size()>2 && std::isalpha(static_cast<unsigned char>(path[0])) && path[1]==':' && (path[2]==separator || path[2]=='/')) ||
           (path.size()>1 && path[0]==separator && path[1]==separator) || path.starts_with("/");
}
bool startup_gdiplus() {
    static std::once_flag once;
    static bool ok=false;
    std::call_once(once,[]{
        Gdiplus::GdiplusStartupInput input;
        ULONG_PTR token=0;
        ok=Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok;
    });
    return ok;
}
Image decode_jpeg_file(const std::filesystem::path& path) {
    if(!startup_gdiplus()) throw std::runtime_error("GDI+ unavailable for JPEG import");
    Gdiplus::Bitmap bitmap(path.c_str(),FALSE);
    if(bitmap.GetLastStatus()!=Gdiplus::Ok) throw std::runtime_error("JPEG import failed: "+path.string());
    const auto width=bitmap.GetWidth(),height=bitmap.GetHeight();
    if(!width || !height || width>8192 || height>8192) throw std::runtime_error("JPEG extent outside supported range");
    Gdiplus::BitmapData data{};
    const Gdiplus::Rect whole(0,0,int(width),int(height));
    if(bitmap.LockBits(&whole,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)!=Gdiplus::Ok)
        throw std::runtime_error("JPEG pixel access failed: "+path.string());
    // IFL hands the PICTURE a 3-channel RGB image, first row = bottom (GL order).
    std::vector<std::uint8_t> rgb(std::size_t(width)*height*3);
    for(unsigned y=0;y<height;++y) {
        const auto* row=static_cast<const std::uint8_t*>(data.Scan0)+std::ptrdiff_t(data.Stride)*std::ptrdiff_t(y);
        auto* out=rgb.data()+std::size_t(height-1-y)*width*3;
        for(unsigned x=0;x<width;++x) {out[x*3]=row[x*4+2];out[x*3+1]=row[x*4+1];out[x*3+2]=row[x*4];}
    }
    bitmap.UnlockBits(&data);
    runtime::PictureData picture;
    picture.set_size(width,height);picture.set_format(0x1907);picture.write(rgb);
    return image_from_picture_data(picture);
}
}
bool is_pool_image_reference(const std::string& ref) {return ref.starts_with("IMAGE*");}
bool is_disk_image_reference(const std::string& ref) {
    if(ref.empty() || is_pool_image_reference(ref) || ref.starts_with("FONT*")) return false;
    // Drive-letter or UNC / rooted path; bare names are pool-relative locations, not files.
    const auto parsed=parse_disk_reference(ref);
    return parsed.valid && rooted_path(parsed.primary);
}
std::filesystem::path image_reference_path(const std::filesystem::path& pool,const std::string& ref) {
    if(is_pool_image_reference(ref)) {
        const std::filesystem::path relative=ref.substr(6);
        if(relative.is_absolute() || relative.has_root_name()) throw std::runtime_error("absolute image reference rejected");
        for(const auto& component:relative) if(component=="..") throw std::runtime_error("image traversal rejected");
        auto path=pool/"IMAGE"/relative;path += ".peak";return path;
    }
    if(!is_disk_image_reference(ref)) throw std::runtime_error("unsupported texture reference: "+ref);
    std::error_code error;
    const auto parsed=parse_disk_reference(ref);
    // The second file is merged into the picture by PICTURE::import; not reconstructed.
    if(!parsed.secondary.empty()) throw std::runtime_error("disk image with a second file is not reconstructed: "+ref);
    const std::filesystem::path literal=parsed.primary;
    // 5D1470: the literal string is stat()ed first.
    if(std::filesystem::exists(literal,error)) return literal;
    const auto parts=components(parsed.primary);
    std::size_t at=0;
    if(!parts.empty() && parts[0].size()==2 && parts[0][1]==':') at=1;
    // <drive>:\program files[ (x86)]\vizrt\viz\data\<rest>
    if(parts.size()>at+4) {
        const auto program=lower(parts[at]);
        if((program=="program files" || program=="program files (x86)") && lower(parts[at+1])=="vizrt" &&
           lower(parts[at+2])=="viz" && lower(parts[at+3])=="data") {
            std::filesystem::path mapped=pool;
            for(std::size_t i=at+4;i<parts.size();++i) {
                if(parts[i]=="..") throw std::runtime_error("image traversal rejected");
                mapped/=parts[i];
            }
            return mapped;
        }
    }
    return literal; // Not found and not aliasable: the caller reports a missing image.
}
Image decode_image_file(const std::filesystem::path& path) {
    const auto extension=lower(path.extension().string());
    if(extension==".jpg" || extension==".jpeg") return decode_jpeg_file(path);
    if(extension==".tif" || extension==".tiff") return image_from_picture_data(runtime::import_tiff_rgba(path).pixels);
    throw std::runtime_error("unsupported disk image type: "+path.string());
}
Image decode_image_reference(const std::filesystem::path& pool,const std::string& ref) {
    const auto path=image_reference_path(pool,ref);
    if(is_pool_image_reference(ref)) return decode_image(peak::load(path));
    return decode_image_file(path);
}
}

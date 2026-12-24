#include "videlicet/cmr.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstring>
#include <mutex>

namespace videlicet::cmr::detail {
namespace {
bool startup() {
    static std::once_flag once;
    static bool ok=false;
    std::call_once(once,[]{
        Gdiplus::GdiplusStartupInput input;
        ULONG_PTR token=0;
        ok=Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok;
    });
    return ok;
}
}

// CMRDLLWrapper sub_1001AD10 copies the tile's JPEG into an HGLOBAL stream,
// decodes it with GDI+ and draws it at 0,0 into a 32-bit top-down DIB section
// of the tile's (cropped) size. LockBits in 32bppARGB gives the same BGRA bytes
// for an unscaled opaque draw.
bool decode_jpeg_bgra(std::span<const std::uint8_t> jpeg,int width,int height,std::vector<std::uint8_t>& bgra) {
    if(width<=0 || height<=0 || jpeg.empty() || !startup()) return false;
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,jpeg.size());
    if(!memory) return false;
    std::memcpy(GlobalLock(memory),jpeg.data(),jpeg.size());
    GlobalUnlock(memory);
    IStream* stream=nullptr;
    if(CreateStreamOnHGlobal(memory,TRUE,&stream)!=S_OK) {GlobalFree(memory);return false;}
    bool ok=false;
    {
        Gdiplus::Bitmap bitmap(stream);
        if(bitmap.GetLastStatus()==Gdiplus::Ok) {
            Gdiplus::Bitmap target(width,height,PixelFormat32bppARGB);
            {
                Gdiplus::Graphics graphics(&target);
                graphics.DrawImage(&bitmap,Gdiplus::Rect(0,0,width,height));
            }
            Gdiplus::BitmapData data{};
            Gdiplus::Rect rect(0,0,width,height);
            if(target.LockBits(&rect,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)==Gdiplus::Ok) {
                bgra.resize(std::size_t(width)*height*4);
                for(int y=0;y<height;++y)
                    std::memcpy(bgra.data()+std::size_t(y)*width*4,static_cast<const std::uint8_t*>(data.Scan0)+std::ptrdiff_t(y)*data.Stride,std::size_t(width)*4);
                target.UnlockBits(&data);
                ok=true;
            }
        }
    }
    stream->Release();
    return ok;
}
}

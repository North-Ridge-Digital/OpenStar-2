#include "videlicet/image_clip_size.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace videlicet::runtime::image_clip {
ClipSize select_size(unsigned width,unsigned height,SizeOptions o,bool needs_scale) {
    if(!width || !height || width>8192 || height>8192 || o.keep_under>5 ||
       !std::isfinite(o.percent) || o.percent<1 || o.percent>1000)
        throw std::invalid_argument("imageClip size outside supported domain");
    if(o.scale_by && o.percent!=100) {
        width=unsigned(double(width)*(double(o.percent)/100));
        height=unsigned(double(height)*(double(o.percent)/100));
        width-=width%4;needs_scale=true;
    }
    if(!o.optimize_memory && width%4) {width-=width%4;needs_scale=true;}
    constexpr unsigned limits[]{0,64,128,256,512,1024};
    const auto limit=limits[o.keep_under];
    if(limit && (width>limit || height>limit)) {
        const float factor=float(double(limit)/std::max(width,height));
        width=unsigned(double(width)*factor);height=unsigned(double(height)*factor);
        width-=width%4;needs_scale=true;
    }
    // Original can continue with zero-sized results; do not create initialized
    // drawable pixels for that allocation/scale path until it is reconstructed.
    if(!width || !height || width>8192 || height>8192)
        throw std::out_of_range("imageClip selected size outside drawable domain");
    const auto ceiling=[](unsigned value){unsigned p=4;while(p<value)p*=2;return p;};
    auto tw=ceiling(width),th=ceiling(height);
    if(o.optimize_memory) {
        if(tw!=width) {needs_scale=true;if(width<tw*3/4)tw/=2;}
        if(th!=height) {needs_scale=true;if(height<th*3/4)th/=2;}
        width=tw;height=th;
    }
    return {width,height,tw,th,needs_scale};
}
}

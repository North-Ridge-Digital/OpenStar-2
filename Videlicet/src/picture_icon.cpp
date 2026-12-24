#include "videlicet/picture_icon.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/texture.hpp"
#include "render_context.hpp"
#include <GL/glu.h>
namespace videlicet::render {
runtime::Icon picture_icon(const runtime::StillPicture& picture,unsigned width,unsigned height) {
    if(picture.closed())throw std::invalid_argument("icon of closed picture");
    if(!width || !height)width=height=64; // Imagepool wrapper defaults both.
    if(width>8192 || height>8192)throw std::invalid_argument("icon dimensions exceed diagnostic limit");
    const bool geographic=picture.georeference() && picture.georeference()->type!=0;
    std::vector<std::uint8_t> output(std::size_t(width)*height*3,209);
    const auto& source=picture.original();
    if(!source.has_data())return runtime::Icon::from_rgb(width,height,output);
    const auto input=source.pixels();const auto format=source.format();
    const unsigned channels=format==0x1906 || format==0x1909?1:format==0x190a?2:format==0x1907?3:format==0x1908?4:0;
    if(!channels || !source.width() || !source.height())throw std::invalid_argument("invalid icon source");
    const bool alpha=format==0x1908 || format==0x190a;
    const bool portrait=source.width()<source.height();
    int available_x=int(width),available_y=int(height);
    if(alpha){if(portrait)available_x/=2;else available_y/=2;}
    if(!available_x || !available_y)throw std::invalid_argument("icon too small for alpha panel");
    const float aspect=double(float(source.width()))/float(source.height());
    int w=available_x,h=available_y;
    if(aspect<=double(float(w)/float(h)))w=int(float(h)*double(aspect));
    else h=int(float(w)/double(aspect));
    if(geographic){w=9*w/10;h=9*h/10;}
    if(w<=0 || h<=0)throw std::runtime_error("native icon fit produced zero extent");
    const int ox=portrait && alpha?int(double(available_x-w)/1.5):(available_x-w)/2;
    const int oy=!portrait && alpha?int(double(available_y-h)/1.5):(available_y-h)/2;
    const int alpha_x=portrait?w+ox:0,alpha_y=portrait?0:h+oy;
    auto pixels=std::vector<std::uint8_t>(input.begin(),input.end());
    unsigned sw=source.width(),sh=source.height();
    const auto power=[](unsigned n){return n && !(n&(n-1));};
    if(sw!=unsigned(w) || sh!=unsigned(h)) {
        if(power(sw) && power(sh) && power(w) && power(h) && sw/unsigned(w)>=2 && sw/unsigned(w)==sh/unsigned(h)) {
            const auto ratio=sw/unsigned(w);
            for(unsigned factor=1;factor<ratio;factor*=2){pixels=texture_half(sw,sh,format,pixels);sw/=2;sh/=2;}
        } else if(sw/unsigned(w)>2 || sw/unsigned(w)==0 || sh/unsigned(h)>2 || sh/unsigned(h)==0) {
            detail::Context context(8,8);
            std::vector<std::uint8_t> resized(std::size_t(w)*h*channels);
            glPixelStorei(GL_PACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
            if(gluScaleImage(format,sw,sh,GL_UNSIGNED_BYTE,pixels.data(),w,h,GL_UNSIGNED_BYTE,resized.data()))
                throw std::runtime_error("icon GLU resize failed");
            pixels=std::move(resized);
        } else pixels=texture_scale_native(sw,sh,format,pixels,w,h);
    }
    const auto put=[&](int x,int y,std::uint8_t r,std::uint8_t g,std::uint8_t b){
        // ICON setters compare Y against WIDTH too. Preserve clipped tall output,
        // but reject accesses that the native wide-icon bug would send past storage.
        if(x>=int(width) || y>=int(width))return;
        if(x<0 || y<0 || y>=int(height))throw std::runtime_error("native icon pixel outside storage");
        const auto at=(std::size_t(y)*width+x)*3;output[at]=r;output[at+1]=g;output[at+2]=b;
    };
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        // Flip('X') swaps image rows, not left/right columns.
        const auto p=&pixels[(std::size_t(h-1-y)*w+x)*channels];
        if(format==0x1907 || format==0x1908)put(ox+x,oy+y,p[0],p[1],p[2]);
        else put(ox+x,oy+y,p[0],p[0],p[0]);
        if(alpha)put(ox+x+alpha_x,oy+y+alpha_y,p[channels-1],p[channels-1],p[channels-1]);
    }
    auto icon=runtime::Icon::from_rgb(width,height,output);
    if(geographic)icon=add_globe_icon(icon,ox+w+(alpha?alpha_x:0)+2,oy+h+(alpha?alpha_y:0)+2);
    return icon;
}
}

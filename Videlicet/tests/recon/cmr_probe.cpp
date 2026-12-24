// Standalone probe of src/cmr.cpp (codec-1 files; JPEG decode stubbed). Read-only.
// g++ -std=c++20 -O2 -Iinclude tests/recon/cmr_probe.cpp src/cmr.cpp -o cmr_probe.exe
// usage: cmr_probe <file.cmr> <lon> <lat> <width_nm> <tex_w> <tex_h> [out.ppm]
#include "videlicet/cmr.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace videlicet::cmr::detail {
bool decode_jpeg_bgra(std::span<const std::uint8_t>,int,int,std::vector<std::uint8_t>&) {return false;}
}

int main(int argc,char** argv) {
    using namespace videlicet::cmr;
    if(argc<7) {std::cerr<<"usage\n";return 1;}
    File f(argv[1]);
    const float lon=float(std::atof(argv[2])),lat=float(std::atof(argv[3])),nm=float(std::atof(argv[4]));
    const int tw=std::atoi(argv[5]),th=std::atoi(argv[6]);
    const auto& h=f.header();
    const auto box=update_box(h);
    const float deg=global_units_to_degrees(3,lat,nm);
    const auto r=make_request(box,lon,lat,deg,tw,th);
    std::printf("box W%.4f E%.4f S%.4f N%.4f; width %.4f deg\n",box.west,box.east,box.south,box.north,deg);
    if(!r) {std::printf("request REFUSED\n");return 2;}
    std::printf("request W%.5f S%.5f E%.5f N%.5f  %dx%d\n",r->west,r->south,r->east,r->north,r->width,r->height);
    // Replicates image_from_cmr's region maths to report the tiles it fetches.
    const double width=h.width,height=h.height,west=h.longitude[0],east=h.longitude[1];
    const double north=h.latitude[0],south=h.latitude[2];
    const float x0=float((double(r->west)-west)*width/(east-west));
    const float x1=float(width*(double(r->east)-west)/(east-west));
    float y0,y1;
    if(south<=north) {y0=float((double(r->south)-south)*height/(north-south));y1=float(height*(double(r->north)-south)/(north-south));}
    else {y0=float((double(r->south)-north)*height/(south-north));y1=float(height*(double(r->north)-north)/(south-north));}
    const int span=int(double(x1)+1.0-double(x0));
    int level=0;
    while(level<31 && ((span>>level)>2*r->width || (span>>level)>2*r->height)) ++level;
    if(level>f.max_level()) level=f.max_level();
    const float scale=float(1.0/double(1<<level));
    const int left=int(scale*x0),bottom=int(scale*y0);
    const int right=int(float(std::ceil(float(scale*x1)))+1.0),top=int(float(std::ceil(float(scale*y1)))+1.0);
    std::printf("x0 %.1f x1 %.1f y0 %.1f y1 %.1f span %d -> level %d (max %d); region left %d bottom %d right %d top %d\n",
                x0,x1,y0,y1,span,level,f.max_level(),left,bottom,right,top);
    std::vector<std::uint8_t> tile(512*512*4);
    for(int row=bottom/512;row<=top/512;++row) for(int col=left/512;col<=right/512;++col) {
        int err=0;
        const bool ok=f.read_tile(tile,col,row,level,err);
        double sum[4]={0,0,0,0};
        for(int y=0;y<512;++y) for(int x=0;x<512;++x) for(int c=0;c<4;++c) sum[c]+=tile[std::size_t(y)*2048+4*std::size_t(x)+c];
        std::printf("  tile col %d row %d level %d: ok=%d err=%d mean RGBA %.0f %.0f %.0f %.0f\n",col,row,level,int(ok),err,
                    sum[0]/262144,sum[1]/262144,sum[2]/262144,sum[3]/262144);
    }
    const auto img=image_from_cmr(f,*r);
    double sum[4]={0,0,0,0};std::size_t black=0,transparent=0;
    const std::size_t pixels=std::size_t(r->width)*r->height;
    for(std::size_t k=0;k<pixels;++k) {
        for(int c=0;c<4;++c) sum[c]+=img[4*k+c];
        if(img[4*k]==0 && img[4*k+1]==0 && img[4*k+2]==0) ++black;
        if(img[4*k+3]==0) ++transparent;
    }
    std::printf("output %dx%d mean RGBA %.1f %.1f %.1f %.1f; black %.3f; alpha0 %.3f\n",r->width,r->height,
                sum[0]/pixels,sum[1]/pixels,sum[2]/pixels,sum[3]/pixels,double(black)/pixels,double(transparent)/pixels);
    if(argc>7) {
        std::FILE* out=std::fopen(argv[7],"wb");
        std::fprintf(out,"P6\n%d %d\n255\n",r->width,r->height);
        for(int y=r->height-1;y>=0;--y) for(int x=0;x<r->width;++x) {
            const auto* p=&img[(std::size_t(y)*r->width+x)*4];std::fputc(p[0],out);std::fputc(p[1],out);std::fputc(p[2],out);
        }
        std::fclose(out);
    }
    return 0;
}

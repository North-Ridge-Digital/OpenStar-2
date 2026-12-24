#include "videlicet/picture_icon.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/render.hpp"
#include "videlicet/texture.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace videlicet;
int main(int argc,char** argv){try {
    if(argc!=4)throw std::runtime_error("icon_corpus IMAGE-directory-or-icon new-output-directory limit");
    const std::filesystem::path input=argv[1],out=argv[2];
    const bool single=std::filesystem::is_regular_file(input);
    const auto root=single?input.parent_path():input;
    if(!std::filesystem::create_directory(out))throw std::runtime_error("output directory must be new");
    const auto limit=std::stoul(argv[3]);std::vector<std::filesystem::path> paths;
    if(single) {
        if(input.extension()!=".icon")throw std::runtime_error("single input must be an .icon file");
        paths.push_back(input);
    } else for(const auto& entry:std::filesystem::recursive_directory_iterator(root))
        if(entry.is_regular_file() && entry.path().extension()==".icon")paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    std::ofstream report(out/"comparison.tsv");report<<"file\tstatus\tdifferent_bytes\tmaximum_error\tmean_absolute_error\tsource_width\tsource_height\tsource_format\tpeak_version\topaque_alpha\trgb_hypothesis_different_bytes\trgb_hypothesis_maximum_error\tbilinear_hypothesis_different_bytes\tbilinear_hypothesis_maximum_error\n";
    unsigned compared=0,exact=0,errors=0,previews=0;std::uint64_t differences=0,total=0,absolute=0;
    for(const auto& path:paths) {
        if(compared+errors>=limit)break;
        auto image_path=path;image_path.replace_extension(".peak");
        if(!std::filesystem::is_regular_file(image_path))continue;
        const auto relative=path.lexically_relative(root).generic_string();
        try {
            std::ifstream native(path,std::ios::binary);std::string magic;unsigned w,h,max;
            if(!(native>>magic>>w>>h>>max) || magic!="P6" || !w || !h || w>8192 || h>8192 || max!=255)
                throw std::runtime_error("unsupported native icon header");
            const auto separator=native.get();if(separator!=' ' && separator!='\n')throw std::runtime_error("icon header separator");
            std::vector<std::uint8_t> rgb{std::istreambuf_iterator<char>(native),{}};
            if(rgb.size()!=std::size_t(w)*h*3)throw std::runtime_error("icon payload size");
            const auto file=peak::load(image_path);
            const auto image=render::decode_image(file);
            bool opaque=true;
            for(std::size_t i=3;i<image.rgba.size();i+=4)opaque&=image.rgba[i]==255;
            runtime::StillPicture owner(false);owner.original().set_format(image.texture_format());
            owner.original().set_size(image.width,image.height);
            owner.original().write({image.texture_pixels(),std::size_t(image.width)*image.height*runtime::PictureData::pixel_size(image.texture_format())});
            owner.georeference()=image.georeference;
            const auto generated=render::picture_icon(owner,w,h);unsigned different=0,maximum=0;std::uint64_t error=0;
            for(std::size_t i=0;i<rgb.size();++i){const auto delta=unsigned(std::abs(int(rgb[i])-int(generated.rgb()[i])));different+=delta!=0;maximum=std::max(maximum,delta);error+=delta;}
            // Diagnostic counterfactual only: older saved previews may have
            // been generated from RGB before the asset acquired opaque alpha.
            // Never substitute this candidate for the actual-format result.
            int rgb_different=-1,rgb_maximum=-1;
            if(different && ((opaque && image.texture_format()==0x1908) || image.texture_format()==0x1906)) {
                std::vector<std::uint8_t> color; color.reserve(std::size_t(image.width)*image.height*3);
                for(std::size_t i=0;i<image.rgba.size();i+=4) {
                    // For alpha-only assets, test grayscale RGB input before
                    // any putative format conversion. This also distinguishes
                    // RGB's scalar half-average from alpha's MMX rounding.
                    if(image.texture_format()==0x1906)color.insert(color.end(),3,image.rgba[i+3]);
                    else color.insert(color.end(),image.rgba.begin()+i,image.rgba.begin()+i+3);
                }
                runtime::StillPicture candidate(false);candidate.original().set_format(0x1907);
                candidate.original().set_size(image.width,image.height);candidate.original().write(color);
                candidate.georeference()=image.georeference;
                const auto rgb_icon=render::picture_icon(candidate,w,h);rgb_different=rgb_maximum=0;
                for(std::size_t i=0;i<rgb.size();++i) {
                    const auto delta=std::abs(int(rgb[i])-int(rgb_icon.rgb()[i]));
                    rgb_different+=delta!=0;rgb_maximum=std::max(rgb_maximum,delta);
                }
            }
            int bilinear_different=-1,bilinear_maximum=-1;
            if(different && image.texture_format()==0x1906 && !image.georeference) {
                // Counterfactual: did an older preview use native bilinear
                // rather than the current engine's half/GLU dispatch?
                const float aspect=double(float(image.width))/float(image.height);
                unsigned fw=w,fh=h;
                if(aspect<=double(float(w)/float(h)))fw=unsigned(float(h)*double(aspect));
                else fh=unsigned(float(w)/double(aspect));
                if(fw && fh) {
                    const auto scaled=render::texture_scale_native(image.width,image.height,0x1906,
                        {image.texture_pixels(),std::size_t(image.width)*image.height},fw,fh);
                    const auto ox=(w-fw)/2,oy=(h-fh)/2;
                    bilinear_different=bilinear_maximum=0;
                    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)for(unsigned c=0;c<3;++c) {
                        const auto value=x>=ox && x<ox+fw && y>=oy && y<oy+fh?
                            scaled[(std::size_t(fh-1-(y-oy))*fw)+(x-ox)]:209;
                        const auto delta=std::abs(int(rgb[(std::size_t(y)*w+x)*3+c])-value);
                        bilinear_different+=delta!=0;bilinear_maximum=std::max(bilinear_maximum,delta);
                    }
                }
            }
            ++compared;exact+=different==0;differences+=different;total+=rgb.size();absolute+=error;
            report<<relative<<"\tcompared\t"<<different<<'\t'<<maximum<<'\t'<<double(error)/rgb.size()
                <<'\t'<<image.width<<'\t'<<image.height<<'\t'<<image.texture_format()<<'\t'<<file.header.version<<'\t'<<opaque
                <<'\t'<<rgb_different<<'\t'<<rgb_maximum<<'\t'<<bilinear_different<<'\t'<<bilinear_maximum<<'\n';
            if(different && previews<4) {
                render::Image pair;pair.width=w*2;pair.height=h;pair.rgba.resize(std::size_t(w)*2*h*4,255);
                for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)for(unsigned c=0;c<3;++c){
                    pair.rgba[(std::size_t(y)*w*2+x)*4+c]=rgb[(std::size_t(y)*w+x)*3+c];
                    pair.rgba[(std::size_t(y)*w*2+w+x)*4+c]=generated.rgb()[(std::size_t(y)*w+x)*3+c];
                }
                const auto name="pair-"+std::to_string(previews++)+".png";render::save_png(out/name,pair);
                render::save_png(out/("source-"+std::to_string(previews-1)+".png"),image);
                report<<"# "<<name<<" left=native right=reconstructed "<<relative<<'\n';
            }
        }catch(const std::exception& e){++errors;report<<relative<<"\terror: "<<e.what()<<"\t0\t0\t0\n";}
    }
    report.flush();if(!report)throw std::runtime_error("report write failed");
    std::cout<<"compared="<<compared<<" exact="<<exact<<" errors="<<errors<<" different_bytes="<<differences<<" bytes="<<total
        <<" mean_error="<<(total?double(absolute)/total:0)<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

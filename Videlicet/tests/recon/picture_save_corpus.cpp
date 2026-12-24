#include "videlicet/still_picture.hpp"
#include "videlicet/render.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/geotiff.hpp"
#include "videlicet/unprojected.hpp"
#include <filesystem>
#include <iostream>
using namespace videlicet;
int main(int argc,char** argv) {
    if(argc!=2){std::cerr<<"usage: picture_save_corpus IMAGE-directory\n";return 2;}
    std::size_t saved=0,dynamic=0,failures=0,georefs=0,bytes=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak")continue;
        try {
            const auto original=peak::load(entry.path());const auto tree=peak::parse_tags(original.payload);
            bool is_dynamic=false;
            const auto u32=[](const auto& b,std::size_t offset) {
                if(offset>b.size() || b.size()-offset<4)throw std::runtime_error("truncated corpus image field");
                std::uint32_t value=0;for(unsigned i=0;i<4;++i)value|=std::uint32_t(b[offset+i])<<(8*i);return value;
            };
            for(const auto& n:tree.nodes)if(n.group==7 && n.subtype==0x12 && u32(n.raw,0)!=0)is_dynamic=true;
            if(is_dynamic){++dynamic;continue;}
            const auto image=render::decode_image(original);
            runtime::StillPicture picture(false);picture.original().set_format(image.source_format);
            picture.original().set_size(image.width,image.height);
            picture.original().write(image.source_format==0x1908?image.rgba:image.native_pixels);
            for(const auto& n:tree.nodes)if(n.group==7 && n.subtype==0x11)
                picture.original().set_original_size(u32(n.raw,0),u32(n.raw,4));
            if(image.picture_load_policy)picture.apply_load_policy(*image.picture_load_policy);
            picture.georeference()=image.georeference;
            const auto encoded=picture.save_file_bytes(1);const auto file=peak::load(encoded);
            const auto reread=render::decode_image(file);
            if(reread.rgba!=image.rgba || reread.width!=image.width || reread.height!=image.height)
                throw std::runtime_error("saved image pixels differ");
            const auto& a=*image.picture_load_policy;const auto& b=*reread.picture_load_policy;
            if(a.compression_mode!=b.compression_mode || a.force_free!=b.force_free || a.attribution.main!=b.attribution.main ||
               (a.attribution.main && (a.attribution.name!=b.attribution.name || a.attribution.entries!=b.attribution.entries)))
                throw std::runtime_error("saved image policy/attribution differs");
            if(bool(image.georeference)!=bool(reread.georeference))throw std::runtime_error("georeference ownership lost");
            if(image.georeference){
                ++georefs;if(image.georeference->type!=reread.georeference->type)throw std::runtime_error("georeference type changed");
                if(image.georeference->type==3) {
                    const auto old=georef::decode_geotiff(*image.georeference),now=georef::decode_geotiff(*reread.georeference);
                    if(old.scale_count!=now.scale_count || old.transform_count!=now.transform_count || old.tiepoint_count!=now.tiepoint_count ||
                       old.pixel_scale!=now.pixel_scale || old.transform!=now.transform || old.tiepoints!=now.tiepoints ||
                       old.parameters!=now.parameters || old.parameter_ids!=now.parameter_ids || old.definition_valid!=now.definition_valid)
                        throw std::runtime_error("saved geographic arrays differ");
                    georef::GeoTiffProjection before(old),after(now);
                    for(float x:{0.0f,0.25f,0.5f,1.0f})for(float y:{0.0f,0.5f,1.0f}) {
                        georef::GeographicPoint p,q;
                        const bool ok1=before.from_normalized(image.width,image.height,{x,y,0},p);
                        const bool ok2=after.from_normalized(image.width,image.height,{x,y,0},q);
                        if(ok1!=ok2 || p.longitude!=q.longitude || p.latitude!=q.latitude || p.height!=q.height)
                            throw std::runtime_error("saved geographic mapping differs");
                    }
                }else if(image.georeference->type==7) {
                    const auto old=georef::decode_unprojected(*image.georeference),now=georef::decode_unprojected(*reread.georeference);
                    if(old.west!=now.west || old.east!=now.east || old.south!=now.south || old.north!=now.north)
                        throw std::runtime_error("saved unprojected bounds differ");
                }
            }
            bytes+=encoded.size();++saved;
            if(saved%250==0)std::cout<<"saved="<<saved<<" failures="<<failures<<std::endl;
        }catch(const std::exception& e){++failures;std::cerr<<entry.path()<<": "<<e.what()<<'\n';}
    }
    std::cout<<"saved="<<saved<<" dynamic_skipped="<<dynamic<<" georeferences="<<georefs<<" encoded_bytes="<<bytes<<" failures="<<failures<<'\n';
    return !saved || failures?1:0;
}

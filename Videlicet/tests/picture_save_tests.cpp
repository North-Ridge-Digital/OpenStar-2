#include "videlicet/picture_data.hpp"
#include "videlicet/peak_writer.hpp"
#include "videlicet/render.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/unprojected.hpp"
#include "videlicet/georeference_writer.hpp"
#include <bit>
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
void check(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
template<class F> void rejects(F fn) {bool failed=false;try{fn();}catch(const std::exception&){failed=true;}check(failed,"expected save rejection");}
int main() {try {
    peak::TagWriter writer;writer.begin(0x0706);writer.data(std::vector<std::uint8_t>{0,0xfe,0xfe,0xff,7});writer.end(0x0706);
    check(std::move(writer).finish()==std::vector<std::uint8_t>{0xfe,7,6,0,0xfe,0xfe,0xfe,0xfe,0xff,7,0xfe,0xf8,0xf9},"FE escaping/token bytes differ");
    peak::TagWriter bad;rejects([&]{bad.end(0x700);});rejects([&]{bad.begin(0xfe00);});
    bad.begin(0x700);rejects([&]{bad.end(0x703);});rejects([&]{std::move(bad).finish();});
    bad.end(0x700);check(std::move(bad).finish().size()==6,"writer rejection corrupted stack");
    for(unsigned format:{0x1906u,0x1907u,0x1908u,0x1909u,0x190au}) {
        runtime::PictureData pixels;pixels.set_format(format);pixels.set_size(254,2);
        pixels.set_original_size(1024,768);
        rejects([&]{pixels.save_tags();});
        std::vector<std::uint8_t> data(254*2*runtime::PictureData::pixel_size(format));
        for(std::size_t i=0;i<data.size();++i) data[i]=std::uint8_t(i);
        pixels.write(data);const auto saved=pixels.save_tags();const auto tree=peak::parse_tags(saved);
        check(tree.nodes.size()==6 && tree.nodes[1].group==7 && tree.nodes[1].subtype==3,"pixel block framing differs");
        check(tree.nodes[2].raw==std::vector<std::uint8_t>{254,0,0,0,2,0,0,0},"saved dimensions/escaping differ");
        check(tree.nodes[4].raw==data,"saved native pixels differ");
        check(tree.nodes[5].subtype==0x11 && tree.nodes[5].raw==std::vector<std::uint8_t>{0,4,0,0,0,3,0,0},"original image size lost");
        peak::File file;file.header.kind="Peak_Image";file.payload={0xfe,7,0};
        file.payload.insert(file.payload.end(),saved.begin(),saved.end());file.payload.insert(file.payload.end(),{0xfe,0xf8,0xff});
        const auto decoded=render::decode_image(file),direct=render::image_from_picture_data(pixels);
        check(decoded.width==254 && decoded.height==2 && decoded.source_format==format && decoded.rgba==direct.rgba,"saved pixel block changed image decoding");
        file.header={5,"Peak_Image","0",102400,0x601};
        const auto disk=peak::load(peak::encode_file(file.header,file.payload));
        check(render::decode_image(disk).rgba==direct.rgba,"encoded picture file changed decoded pixels");
        pixels.release_data();rejects([&]{pixels.save_tags();});
    }
    {
        // assign_view is set_size+set_format+write without the copy: identical
        // observable state, saved bytes and release/overwrite behavior.
        const auto owner=std::make_shared<std::vector<std::uint8_t>>(6*3*3);
        for(std::size_t i=0;i<owner->size();++i) (*owner)[i]=std::uint8_t(i*7+1);
        runtime::PictureData copied;copied.set_size(6,3);copied.set_format(0x1907);copied.write(*owner);
        runtime::PictureData viewed;viewed.assign_view(6,3,0x1907,*owner,owner);
        check(viewed.storage()==copied.storage() && viewed.recorded_size()==copied.recorded_size() &&
              viewed.contents_known() && viewed.width()==6 && viewed.height()==3 && viewed.format()==0x1907,"view state differs from write");
        check(std::equal(viewed.pixels().begin(),viewed.pixels().end(),copied.pixels().begin(),copied.pixels().end()),"view pixels differ");
        check(viewed.pixels().data()==owner->data(),"view copied its source");
        check(viewed.save_tags()==copied.save_tags(),"view save differs");
        std::vector<std::uint8_t> replacement(owner->size(),9);
        viewed.write(replacement);
        check(viewed.pixels().data()!=owner->data() && (*owner)[0]==1 && viewed.pixels()[0]==9,"write through view mutated the source");
        runtime::PictureData grown;grown.assign_view(6,3,0x1907,*owner,owner);
        grown.set_size(8,8);check(grown.storage()==runtime::PictureData::Storage::owned && !grown.contents_known(),"growth kept borrowed contents");
        runtime::PictureData released;released.assign_view(6,3,0x1907,*owner,owner);
        released.release_data();check(!released.has_data(),"release kept borrowed storage");
        runtime::PictureData busy;busy.set_format(0x1907);
        rejects([&]{busy.assign_view(6,3,0x1907,*owner,owner);});
        runtime::PictureData wrong;rejects([&]{wrong.assign_view(6,3,0x1908,*owner,owner);});
        runtime::PictureData none;rejects([&]{none.assign_view(0,3,0x1907,{},owner);});
    }
    {
        // Every content/extent/format change restamps the data; a copy keeps the
        // stamp it copied (identical content), and reads never restamp.
        runtime::PictureData data;
        auto last=data.revision();
        const auto changed=[&](const char* why) {check(data.revision()!=last,why);last=data.revision();};
        data.set_size(2,2);changed("set_size did not restamp");
        data.set_format(0x1908);changed("set_format did not restamp");
        data.write(std::vector<std::uint8_t>(16,1));changed("write did not restamp");
        (void)data.pixels();(void)data.save_tags();check(data.revision()==last,"reading restamped the data");
        const runtime::PictureData copy=data;check(copy.revision()==data.revision(),"copy changed the stamp");
        data.write(std::vector<std::uint8_t>(16,1));changed("rewriting equal bytes must still restamp");
        data.release_data();changed("release did not restamp");
        const auto owner=std::make_shared<std::vector<std::uint8_t>>(2*2*4);
        runtime::PictureData viewed;const auto before=viewed.revision();
        viewed.assign_view(2,2,0x1908,*owner,owner);check(viewed.revision()!=before,"assign_view did not restamp");
        check(data.revision()!=viewed.revision(),"different pictures shared a stamp");
    }
    runtime::PictureData empty;const auto empty_tree=peak::parse_tags(empty.save_tags());
    check(empty_tree.nodes.size()==6 && empty_tree.nodes[4].raw.empty() && empty_tree.nodes[5].raw==std::vector<std::uint8_t>(8),"zero-size native save missing empty pixel/original size record");
    runtime::PictureData shared;shared.set_no_image_data(true);shared.set_format(0x1908);shared.set_size(1,1);
    rejects([&]{shared.save_tags();});
    runtime::StillPicture picture(false);picture.original().set_format(0x1907);picture.original().set_size(4,4);
    picture.original().set_original_size(400,300);picture.original().write(std::vector<std::uint8_t>(48,0xfe));
    picture.set_free_policy(false,true);
    picture.attribution()={9,std::string("name\0\xfe",6),{"first","",std::string(1,char(0xfe))}};
    // Include escaped FE bytes inside a fixed-length, unclosed double field.
    georef::Unprojected bounds{std::bit_cast<double>(std::uint64_t(0xc05ed0000000fefe)),-61.5,18.75,52.125};
    picture.georeference()=georef::unprojected_record(bounds);
    check(picture.set_compression_level(2),"could not select image save compression");
    check(!picture.geometry().use_original,"unexpected initial original-data selection");
    const auto payload=picture.save_tags();check(picture.geometry().use_original,"save did not select original data");
    check(picture.original().format()==0x1908,"save did not perform RGB conversion");
    const auto full=peak::parse_tags(payload);
    std::vector<unsigned> order;
    for(auto child:full.nodes.at(1).children)order.push_back((unsigned(full.nodes[child].group)<<8)|full.nodes[child].subtype);
    check(order==std::vector<unsigned>{0x76c,0x704,0x707,0x2300,0x758,0x761,0x759,0x760,0x760,0x760,0x76f,0x76d,0x76e,0x762},"ordinary PICTURE field order differs");
    check(full.recovered_ancestor_closes==0,"unprojected fixed fields treated as nested blocks");
    for(unsigned compression:{0u,1u,6u,9u}) {
        const auto file=peak::load(picture.save_file_bytes(compression));
        check(file.header.type_id==5 && file.header.kind=="Peak_Image" && file.payload==payload,"ordinary picture container differs");
        const auto image=render::decode_image(file);
        check(image.rgba==render::image_from_picture_data(picture.original()).rgba,"ordinary image pixels changed");
        const auto& policy=*image.picture_load_policy;
        check(policy.force_free && policy.compression_mode==3 && policy.saved_compressed.has_valid_extent(3),"ordinary save load policy differs");
        check(policy.attribution.main==9 && policy.attribution.name==picture.attribution().name && policy.attribution.entries==picture.attribution().entries,"attribution length/escaping/order lost");
        check(image.georeference && image.georeference->type==7,"saved unprojected type missing");
        const auto decoded=georef::decode_unprojected(*image.georeference);
        check(decoded.west==bounds.west && decoded.east==bounds.east && decoded.south==bounds.south && decoded.north==bounds.north,"unclosed geographic bound fields lost");
    }
    rejects([&]{picture.save_file_bytes(10);});
    picture.attribution().main=0;picture.georeference().reset();
    const auto plain=peak::parse_tags(picture.save_tags());
    for(const auto& n:plain.nodes)check(n.group!=0x23 && !(n.group==7 && (n.subtype==0x58 || n.subtype==0x59 || n.subtype==0x60 || n.subtype==0x61)),"disabled metadata emitted");
    scene::Georeference unsupported;unsupported.type=8;picture.georeference()=unsupported;
    rejects([&]{picture.save_tags();});
    // A minimal native GeoTIFF without a valid projection definition is legal.
    peak::TagWriter geo;geo.begin(0x2300);geo.begin(0x2500);
    const auto field=[&](unsigned tag,auto value) {
        const auto raw=std::bit_cast<std::array<std::uint8_t,sizeof(value)>>(value);
        geo.begin(tag);geo.data(raw);geo.end(tag);
    };
    field(0x2503,std::int32_t(3));field(0x2504,std::int32_t(0));field(0x2505,std::int32_t(0));
    geo.begin(0x2506);for(float v:{1.0f,2.0f,0.0f})geo.data(std::bit_cast<std::array<std::uint8_t,4>>(v));geo.end(0x2506);
    field(0x2509,std::int32_t(0));geo.end(0x2500);geo.end(0x2300);
    const auto gt=peak::parse_tags(std::move(geo).finish());picture.georeference()=scene::read_georeference(gt,1);
    auto decoded_geo=render::decode_image(peak::load(picture.save_file_bytes(6)));
    auto gd=georef::decode_geotiff(*decoded_geo.georeference);
    check(gd.version==1 && gd.change_id==488 && gd.scale_count==3 && gd.pixel_scale[1]==2 && gd.definition_valid==0,"GeoTIFF no-definition save differs");
    // Defined geographic data exercises every fixed field and empty parameter arrays.
    auto& geo_record=*picture.georeference();auto& nodes=geo_record.serialized.nodes;
    for(auto& n:nodes)if(n.group==0x25 && n.subtype==9)n.raw={1,0,0,0};
    nodes[2].children.push_back(nodes.size());nodes.push_back({0x25,0xa,2,{}, {2,0}});
    decoded_geo=render::decode_image(peak::load(picture.save_file_bytes(6)));
    gd=georef::decode_geotiff(*decoded_geo.georeference);
    check(gd.model==2 && gd.definition_valid==1 && gd.parameter_count==0,"defined GeoTIFF save differs");
    std::cout<<"PEAK token/picture-data save tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

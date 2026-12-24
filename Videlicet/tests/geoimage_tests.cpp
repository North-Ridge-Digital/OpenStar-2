#include "videlicet/geoimage.hpp"
#include "videlicet/georeference.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/unprojected.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
namespace {
void check(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
void unprojected() {
    georef::Unprojected p;georef::NormalizedPoint xy;georef::GeographicPoint ll;
    check(p.to_normalized({0,0,12},xy) && xy.x==.5f && xy.y==.5f && xy.z==12,"type7 defaults/height wrong");
    check(p.to_normalized({540,0,0},xy,true) && xy.x==1,"type7 wrap boundary changed");
    check(p.to_normalized({541,0,0},xy,true)==false && xy.x>1,"type7 repeatedly wrapped longitude");
    check(p.to_normalized({181,0,0},xy,true) && xy.x>0 && xy.x<.01f,"type7 wrap missing");
    check(!p.from_normalized({2,-1,8},ll) && ll.longitude==540 && ll.latitude==-270 && ll.height==8,"type7 invalid inverse lost values");
    p={-100,100,-90,90};check(!p.to_normalized({260,0,0},xy,true) && xy.x>1,"type7 wrapped onto excluded strict seam");
    p={12,12,34,34};check(p.to_normalized({12,34,7},xy) && xy.x==12 && xy.y==34,"type7 degenerate axes normalized instead of native bounds");
    p={80,-80,30,-30};check(!p.to_normalized({0,0,0},xy) && xy.x==.5f,"type7 sorted reversed bounds");
    const auto update=georef::read_clip_vgr("GEOREF_TYPE 7\r\nWEST -126.8349\nEAST -65.17892\nSOUTH 22.19715\nNORTH 50.23161\n");
    check(update.success && update.value && update.value->west==double(float(-126.8349)),"VGR float setter rounding missing");
    const auto record=georef::unprojected_record(*update.value);
    check(scene::read_georeference(record.serialized,1).type==7,"type7 encoded wrong loader tag");
    const auto decoded=georef::decode_unprojected(record);
    check(decoded.west==update.value->west && decoded.north==update.value->north,"type7 record roundtrip failed");
    check(decoded.to_normalized({decoded.west,decoded.south,0},xy) && xy.x==0 && xy.y==0,"VGR lower corner wrong");
    auto edit=georef::read_clip_vgr("GEOREF_TYPE 7suffix\nWEST -100stuff ignored\nWEST -101\nNORTH bad\n",decoded);
    check(edit.value && edit.value->west==-101 && edit.value->north==0 && edit.value->east==decoded.east,"VGR repeated/prefix/same-type semantics wrong");
    auto ignored=georef::read_clip_vgr("GEOREF_TYPE 3\nWEST 3\n");
    check(ignored.success && !ignored.value,"VGR unsupported header mutated type");
    check(!georef::read_clip_vgr("\nGEOREF_TYPE 7\n").success,"VGR skipped invalid first line");
    bool failed=false;try {georef::read_clip_vgr("GEOREF_TYPE 7\nWEST inf\n");} catch(const std::invalid_argument&) {failed=true;}
    check(failed,"nonfinite VGR accepted");
    auto bad=record;bad.serialized.nodes[3].raw.clear();failed=false;
    try {georef::decode_unprojected(bad);} catch(const std::invalid_argument&) {failed=true;}
    check(failed,"truncated type7 bound accepted");
}
void point(const std::array<float,3>& a,const std::array<float,3>& b) {
    for(unsigned i=0;i<3;++i) check(std::abs(a[i]-b[i])<1e-4,"GeoImage vertex mismatch");
}
geometry::GeoImageProjection identity() {
    geometry::GeoImageProjection p;
    p.forward=[](georef::GeographicPoint a,georef::NormalizedPoint& b,bool) {b={float(a.longitude),float(a.latitude),0};return true;};
    p.inverse=[](georef::NormalizedPoint a,georef::GeographicPoint& b) {b={a.x,a.y,0};return true;};return p;
}
void resolution() {
    scene::Scene s;s.containers.resize(4);s.roots={0};
    s.containers[0].children={1,3};s.containers[1].parent=0;s.containers[1].children={2};
    s.containers[2].parent=1;s.containers[3].parent=0;
    scene::Georeference image;image.type=3;scene::Georeference empty;
    std::map<std::size_t,georef::ImageReference> images{{0,{&image,256,128}},{1,{&empty,64,64}}};
    georef::ImageLookup lookup=[&](std::size_t index)->std::optional<georef::ImageReference> {
        const auto found=images.find(index);if(found==images.end()) return {};return found->second;
    };
    check(!georef::closest(s,2,false,lookup),"local-only georef searched ancestors");
    auto r=georef::closest(s,2,true,lookup);
    check(r && r->container==0 && r->record==&image && r->image_width==256 && r->image_height==128,"empty image blocked ancestor");
    s.containers[1].georeference=empty;s.containers[1].georeference_active=false;
    r=georef::closest(s,2,true,lookup);
    check(r && r->container==1 && r->record->type==0 && r->image_width==64,"inactive container georef was discarded");
    images[1]={&image,100,200};r=georef::closest(s,1,false,lookup);
    check(r && r->record==&image,"inactive own georef prevented image override");
    s.containers[1].georeference_active=true;r=georef::closest(s,1,false,lookup);
    check(r && r->record==&*s.containers[1].georeference && r->image_height==200,"active own georef lost precedence/image size");
    s.containers[1].georeference_active.reset();
    check(georef::closest(s,1,false,lookup)->record==&image,"missing activation did not use native false default");
    s.containers[1].geometry_kind=4;s.containers[1].plugin_names={"GeoImage"};
    const auto uses_base=[](std::size_t i){return i==1;};
    auto base=georef::geoimage_base(s,2,{},false,lookup,uses_base);
    check(base.container==0 && base.georeference->record==&image,"GeoImage base ancestor not skipped");
    base=georef::geoimage_base(s,2,1,true,lookup,uses_base);
    check(base.container==1,"explicit base was incorrectly skipped");
    base=georef::geoimage_base(s,2,3,true,lookup,uses_base);
    check(base.container==3 && !base.georeference,"explicit container lost when reference missing");
    base=georef::geoimage_base(s,2,{},true,lookup,uses_base);
    check(!base.container,"unresolved explicit base fell back to ancestors");
    s.containers[2].geometry_strings["BaseContainer"]="T0/1";
    runtime::Instance instance(s),other(s);
    instance.set_geometry_string(2,"BaseContainer","T0/1/2");
    check(instance.geometry_string(2,"BaseContainer")=="T0/1/2" && other.geometry_string(2,"BaseContainer")=="T0/1" &&
        s.containers[2].geometry_strings.at("BaseContainer")=="T0/1","geometry reference instance isolation");
}
void mesh() {
    geometry::GeoImageInput input;input.image_width=200;input.image_height=100;
    auto result=geometry::geoimage({{"Tesselation",1},{"MapSize",80},{"Z",5}},input);
    check(result.mesh.primitives.size()==1 && result.mesh.primitives[0].vertices.size()==4,"flat grid strip");
    point(result.mesh.primitives[0].vertices[0],{-40,20,0});point(result.mesh.primitives[0].vertices[3],{40,-20,0});
    check(result.mesh.outline_primitives[0].vertices.size()==8,"native duplicate outline corners removed");
    check(result.mesh.primitives[0].texcoords[0]==std::array<std::int16_t,2>{0,32767},"GeoImage upper/lower UV ordering");
    check(result.mesh.normal==std::array<std::int16_t,3>{0,0,32767},"GeoImage normal");
    check(result.project({1,2,3})==std::array<float,7>{0,0,0,0,0,1,0},"PROJ missing reference normal");
    input.own=identity();input.base=identity();input.base_bounds={10,20,110,220};
    bool base_wrapped=false,own_wrapped=false;
    input.base->enable_wrap=[&]{base_wrapped=true;};input.own->enable_wrap=[&]{own_wrapped=true;};
    result=geometry::geoimage({{"Tesselation",2},{"cropMode",0},{"Z",2}},input);
    check(base_wrapped && !own_wrapped,"base wrap initialization");
    point(result.mesh.primitives[0].vertices[0],{10,120,2});
    point(result.mesh.primitives[1].vertices.back(),{110,120,2});
    check(result.uses_base && result.geographic_bounds==std::array<float,4>{0,1,0,1},"BASE/GBOX state");
    const auto projected=result.project({.25,.75,123});
    check(projected==std::array<float,7>{35,170,0,0,0,1,0},"PROJ response");
    const auto ll=result.unproject({35,170,999});
    check(ll.longitude==.25 && ll.latitude==.75 && ll.height==0,"UNPR response");
    auto crossing=identity();crossing.rectangular=true;
    crossing.inverse=[](georef::NormalizedPoint p,georef::GeographicPoint& ll) {
        auto lon=170+20*double(p.x);if(lon>180) lon-=360;
        ll={lon,-10+20*double(p.y),0};return true;
    };
    auto dateline=input;dateline.own=crossing;
    const auto bbox=geometry::geoimage({{"Tesselation",1}},dateline).geographic_bounds;
    check(bbox==std::array<float,4>{170,190,-10,10},"rectangular antimeridian GBOX");
    result=geometry::geoimage({{"Tesselation",2},{"cropMode",2},{"Z",2}},input);
    point(result.mesh.primitives[0].vertices[0],{10,120,2});
    auto failures=identity();failures.forward=[](georef::GeographicPoint,georef::NormalizedPoint& out,bool) {out={.25f,.75f,9};return false;};
    input.own=failures;
    result=geometry::geoimage({{"Tesselation",1},{"cropMode",2}},input);
    check(result.mesh.primitives.empty(),"base crop ignored conversion failure");
    input.own->enable_wrap=[&]{own_wrapped=true;};input.base=failures;
    result=geometry::geoimage({{"Tesselation",1},{"cropMode",1},{"Z",2},{"west",0},{"east",1},{"south",0},{"north",1}},input);
    check(!result.mesh.primitives.empty() && own_wrapped,"manual crop incorrectly gated on success");
    point(result.mesh.primitives[0].vertices[0],{35,170,2});
    input.base=identity();input.own=identity();
    input.own->forward=[](georef::GeographicPoint a,georef::NormalizedPoint& out,bool) {
        out={float(a.longitude),float(a.latitude),0};return a.longitude<.1 || a.longitude>.9;
    };
    result=geometry::geoimage({{"Tesselation",2},{"cropMode",2}},input);
    check(result.mesh.primitives.size()==2 && result.mesh.primitives[0].vertices.size()==4,"native strip gap was split or filled");
    point(result.mesh.primitives[0].vertices[2],{110,120,.001f});
    input.own->forward=[](georef::GeographicPoint a,georef::NormalizedPoint& out,bool) {
        out={float(a.longitude),float(a.latitude),0};return a.longitude==.5;
    };
    result=geometry::geoimage({{"Tesselation",2},{"cropMode",2},{"Z",4}},input);
    check(result.mesh.primitives[0].vertices.size()==3,"single surviving pair repair missing");
    point(result.mesh.primitives[0].vertices[1],{60,20,4});point(result.mesh.primitives[0].vertices[2],{60,20,0});
    input.own.reset();
    result=geometry::geoimage({{"Tesselation",1},{"MapSize",80},{"Z",3}},input);
    point(result.mesh.primitives[0].vertices[0],{-40,20,3}); // Missing own ref: nominal XY, valid base still adds Z.
    result=geometry::geoimage({{"Tesselation",1},{"MapSize",80},{"Z",3},{"UseBaseMap",0}},input);
    point(result.mesh.primitives[0].vertices[0],{-40,20,0});

    // Empty created PICTURE: IMAGE::get_size reports 0x0. Base bounds replace the
    // NaN MapSize/0*0 parent box, so own/base placement needs no image size.
    geometry::GeoImageInput empty;empty.image_width=0;empty.image_height=0;
    empty.own=identity();empty.base=identity();empty.base_bounds={10,20,110,220};
    result=geometry::geoimage({{"Tesselation",2},{"cropMode",0},{"Z",2}},empty);
    point(result.mesh.primitives[0].vertices[0],{10,120,2});
    check(result.projection_bounds==std::array<float,4>{10,20,110,220},"zero-size image lost base bounds");
    const auto rejects=[&](geometry::GeoImageInput in,std::map<std::string,float> p) {
        try {(void)geometry::geoimage(p,in);} catch(const std::invalid_argument&) {return true;}
        return false;
    };
    auto no_base=empty;no_base.base.reset();no_base.base_bounds.reset();
    check(rejects(no_base,{{"Tesselation",1}}),"zero-size nominal placement guessed");
    check(rejects(empty,{{"Tesselation",1},{"UseBaseMap",0}}),"zero-size unbased placement guessed");
    auto negative=empty;negative.image_width=-1;
    check(rejects(negative,{{"Tesselation",1}}),"negative image size accepted");
}
}
int main() {try {unprojected();resolution();mesh();std::cout<<"GeoImage selection/geometry tests passed\n";}
catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

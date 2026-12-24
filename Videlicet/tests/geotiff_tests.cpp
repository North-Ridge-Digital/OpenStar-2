#include "videlicet/geotiff.hpp"
#include <bit>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace videlicet;
using namespace videlicet::georef;
namespace {
void check(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
void near(double a,double b,double tolerance=1e-6) {check(std::abs(a-b)<tolerance,"GeoTIFF coordinate mismatch");}
template<class F> void rejects(F f) {
    bool rejected=false;try{f();}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,"unsupported/malformed GeoTIFF accepted");
}
template<class T> void put(std::vector<std::uint8_t>& bytes,std::size_t offset,T value) {
    const auto raw=std::bit_cast<std::array<std::uint8_t,sizeof(T)>>(value);
    for(std::size_t i=0;i<sizeof(T);++i) bytes.at(offset+i)=raw[i];
}
// Original PDB vizGeoGTiffInterface offsets; used ONLY by the DLL diagnostic.
std::vector<std::uint8_t> original_blob(const GeoTiff& d) {
    std::vector<std::uint8_t> b(488);
    put(b,0,d.version);put(b,4,d.change_id);put(b,8,d.scale_count);
    put(b,12,d.transform_count);put(b,16,d.tiepoint_count);
    for(unsigned i=0;i<3;++i) put(b,20+4*i,d.pixel_scale[i]);
    for(unsigned i=0;i<16;++i) put(b,32+4*i,d.transform[i]);
    for(unsigned i=0;i<6;++i) put(b,96+8*i,d.tiepoints[i]);
    put(b,144,d.definition_valid);put(b,152,d.model);put(b,154,d.pcs);put(b,156,d.gcs);
    put(b,158,d.length_unit);put(b,160,d.meters_per_unit);put(b,168,d.angle_unit);
    put(b,176,d.degrees_per_unit);put(b,184,d.datum);put(b,186,d.prime_meridian);
    put(b,192,d.prime_meridian_longitude);put(b,200,d.ellipsoid);
    put(b,208,d.semi_major);put(b,216,d.semi_minor);put(b,224,d.projection_code);
    put(b,226,d.projection);put(b,228,d.ct_projection);put(b,232,d.parameter_count);
    for(unsigned i=0;i<20;++i) {put(b,240+8*i,d.parameters[i]);put(b,400+4*i,d.parameter_ids[i]);}
    put(b,480,d.map_system);put(b,484,d.zone);return b;
}
GeoTiff geographic() {
    GeoTiff d;d.version=1;d.change_id=1;d.definition_valid=1;d.model=2;
    d.scale_count=3;d.tiepoint_count=6;d.pixel_scale={2,3,0};
    d.tiepoints={10,20,0,-120,60,0};return d;
}
GeoTiff mercator() {
    auto d=geographic();d.model=1;d.ct_projection=7;d.map_system=32767;
    d.length_unit=9001;d.ellipsoid=32767;d.semi_major=d.semi_minor=6371000;
    d.parameter_count=7;d.parameters={41.5,-108.400750000123,0,0,1,1234.12349,5678.98765};
    d.pixel_scale={15000,15000,0};d.tiepoints={128,128,0,0,0,0};return d;
}
void oracle_case(std::ostream& out,const GeoTiff& d,const std::string& name) {
    GeoTiffProjection projection(d);
    out<<"CASE\t"<<name<<'\t'<<std::hex<<std::setfill('0');
    for(auto byte:original_blob(d)) out<<std::setw(2)<<unsigned(byte);
    out<<std::dec<<std::setfill(' ')<<'\n'<<std::setprecision(17);
    for(double longitude:{-179.,-130.,-108.4,-95.,-70.,0.,179.,190.,540.})
        for(double latitude:{-80.,-40.,0.,28.,41.5,60.,80.,90.}) {
            NormalizedPoint p;
            const auto ok=projection.to_normalized(256,256,{longitude,latitude,1000},p);
            out<<"F\t256\t256\t"<<longitude<<'\t'<<latitude<<'\t'<<ok<<'\t'<<p.x<<'\t'<<p.y<<'\n';
        }
    for(float x:{-.25f,0.f,.25f,.5f,.75f,1.f,1.25f})
        for(float y:{-.25f,0.f,.25f,.5f,.75f,1.f,1.25f}) {
            GeographicPoint p;
            const auto ok=projection.from_normalized(256,256,{x,y,1000},p);
            out<<"I\t256\t256\t"<<x<<'\t'<<y<<'\t'<<ok<<'\t'<<p.longitude<<'\t'<<p.latitude<<'\n';
        }
}
scene::Georeference record(const GeoTiff& d) {
    scene::Georeference g;g.type=3;g.serialized.nodes.resize(3);
    auto& nodes=g.serialized.nodes;
    nodes[0].children={1};nodes[1]={0x23,0,0,{2},{}};nodes[2]={0x25,0,1,{},{}};
    const auto add=[&]<class T>(std::uint8_t tag,T value) {
        const auto index=nodes.size();std::vector<std::uint8_t> raw(sizeof(T));put(raw,0,value);
        nodes[2].children.push_back(index);nodes.push_back({0x25,tag,2,{},raw});
    };
    add(3,d.scale_count);add(4,d.transform_count);add(5,d.tiepoint_count);
    const auto list=[&](std::uint8_t tag,const auto& values,int size) {
        using T=typename std::decay_t<decltype(values)>::value_type;
        std::vector<std::uint8_t> raw(size*sizeof(T));
        for(int i=0;i<size;++i) put(raw,i*sizeof(T),values[i]);
        nodes[2].children.push_back(nodes.size());nodes.push_back({0x25,tag,2,{},raw});
    };
    list(6,d.pixel_scale,d.scale_count);list(7,d.transform,d.transform_count);list(8,d.tiepoints,d.tiepoint_count);
    add(0xa,d.model);add(1,d.version);add(2,d.change_id);add(9,d.definition_valid);
    add(0xb,d.pcs);add(0xc,d.gcs);add(0xd,d.length_unit);add(0xe,d.meters_per_unit);
    add(0xf,d.angle_unit);add(0x10,d.degrees_per_unit);add(0x11,d.datum);add(0x12,d.prime_meridian);
    add(0x13,d.prime_meridian_longitude);add(0x14,d.ellipsoid);add(0x15,d.semi_major);add(0x16,d.semi_minor);
    add(0x17,d.projection_code);add(0x18,d.projection);add(0x19,d.ct_projection);add(0x1a,d.parameter_count);
    list(0x1b,d.parameters,d.parameter_count);list(0x1c,d.parameter_ids,d.parameter_count);
    add(0x1d,d.map_system);add(0x1e,d.zone);add(0x77,std::int32_t(12345));return g;
}
}
int main(int argc,char** argv) {try {
    auto d=geographic();GeoTiffProjection geographic_map(d);NormalizedPoint uv;GeographicPoint ll;
    check(geographic_map.to_normalized(100,200,{-120,60,4321},uv),"geographic forward");
    near(uv.x,.1);near(uv.y,.9);near(uv.z,0);
    check(geographic_map.from_normalized(100,200,uv,ll),"geographic inverse");
    near(ll.longitude,-120,1e-4);near(ll.latitude,60,1e-4);near(ll.height,0);
    check(geographic_map.to_normalized(100,200,{180,60,0},uv,true),"geographic wrap");near(uv.x,-.2);
    check(geographic_map.to_normalized(100,200,{180,60,0},uv,false),"unwrapped geographic");near(uv.x,1.6);
    check(!geographic_map.to_normalized(0,200,{},uv),"zero dimensions accepted");near(uv.x,0);
    const auto inf=std::numeric_limits<double>::infinity();
    check(geographic_map.to_normalized(100,200,{inf,inf,0},uv),"native positive infinity replacement");
    check(!geographic_map.to_normalized(100,200,{-inf,0,0},uv),"negative infinity accepted");
    d.transform_count=16;d.transform={2,1,0,100,-1,3,0,200,0,0,1,0,0,0,0,1};
    GeoTiffProjection affine(d);
    check(affine.from_normalized(100,200,{.25f,.5f,999},ll),"affine inverse");
    near(ll.longitude,250);near(ll.latitude,475);
    check(affine.to_normalized(100,200,ll,uv),"affine forward");near(uv.x,.25);near(uv.y,.5);
    d.transform[0]=d.transform[1]=d.transform[4]=d.transform[5]=1;
    check(!GeoTiffProjection(d).to_normalized(100,200,{},uv),"singular affine accepted");
    d=mercator();
    for(auto ellipsoid:{32767,7030,7019,7008,7034}) {
        d.ellipsoid=std::int16_t(ellipsoid);GeoTiffProjection map(d);
        for(double lon:{-130.,-108.4,-70.}) for(double lat:{-70.,0.,41.5,70.}) {
            check(map.to_normalized(256,256,{lon,lat,0},uv),"Mercator forward");
            check(map.from_normalized(256,256,uv,ll),"Mercator inverse");
            near(ll.longitude,lon,1e-5);near(ll.latitude,lat,1e-5);
        }
        check(!map.to_normalized(256,256,{0,90,0},uv),"Mercator pole accepted");
        check(!map.to_normalized(256,256,{0,91,0},uv),"latitude domain accepted");
        check(!map.to_normalized(256,256,{600,0,0},uv),"longitude domain accepted");
    }
    auto original=mercator();auto changed=original;changed.parameters[4]=.125;
    GeoTiffProjection(original).to_normalized(256,256,{-95,40,0},uv);
    NormalizedPoint other;GeoTiffProjection(changed).to_normalized(256,256,{-95,40,0},other);
    near(uv.x,other.x);near(uv.y,other.y); // lat_ts supersedes positive +k.
    // Sample independently compared with original vizGeo.dll, not just an
    // inverse of our own forward implementation. Float output is native SDK.
    GeoTiffProjection(original).to_normalized(256,256,{-95,41.5,0},uv);
    near(uv.x,.79095041751861572,1e-7);near(uv.y,1.4924179315567017,1e-7);
    changed=original;changed.parameters[0]=-41.5;
    GeoTiffProjection(changed).to_normalized(256,256,{-95,41.5,0},other);
    near(uv.x,other.x);near(uv.y,other.y);
    changed=original;changed.length_unit=9015;
    check(!GeoTiffProjection(changed).from_normalized(256,256,{.5f,-.25f,0},ll),"inverse overflow flag");
    near(ll.longitude,0);near(ll.latitude,-2880000); // False does not mean zero outputs.
    changed=original;changed.definition_valid=0;
    check(GeoTiffProjection(changed).to_normalized(256,256,{-179,90,0},uv),"invalid definition linear fallback");
    near(uv.x,.49995338916778564,1e-7);near(uv.y,.50002342462539673,1e-7);
    check(GeoTiffProjection(changed).from_normalized(256,256,{.5f,-.25f,0},ll),"invalid definition inverse fallback");
    near(ll.longitude,0);near(ll.latitude,-2880000);
    changed=original;changed.ct_projection=1;rejects([&]{GeoTiffProjection p(changed);});
    changed=original;changed.map_system=-9001;rejects([&]{GeoTiffProjection p(changed);});
    changed=original;changed.parameters[0]=90;rejects([&]{GeoTiffProjection p(changed);});
    changed=original;changed.parameters[4]=0;rejects([&]{GeoTiffProjection p(changed);});
    auto g=record(geographic());const auto decoded=decode_geotiff(g);
    check(decoded.tiepoints==geographic().tiepoints && decoded.pixel_scale==geographic().pixel_scale,"typed field decode");
    auto complete=mercator();complete.parameter_count=20;complete.transform_count=16;
    for(int i=0;i<20;++i) {complete.parameters[i]=i+.123456789;complete.parameter_ids[i]=3000+i;}
    for(int i=0;i<16;++i) complete.transform[i]=i+.25f;
    const auto full=decode_geotiff(record(complete));
    check(original_blob(full)==original_blob(complete),"complete typed record changed payload values");
    auto bad=g;bad.type=4;rejects([&]{decode_geotiff(bad);});
    bad=g;bad.serialized.nodes[6].raw.pop_back();rejects([&]{decode_geotiff(bad);});
    bad=g;put(bad.serialized.nodes[3].raw,0,std::int32_t(-1));rejects([&]{decode_geotiff(bad);});
    bad=g;put(bad.serialized.nodes[3].raw,0,std::int32_t(99));
    check(decode_geotiff(bad).scale_count==3,"native scale count cap");
    bad=g;std::swap(bad.serialized.nodes[2].children[0],bad.serialized.nodes[2].children[3]);
    rejects([&]{decode_geotiff(bad);}); // Count after payload cannot invent array values.
    std::cout<<"GeoTIFF unit tests passed\n";
    if(argc==3) {
        const auto file=peak::load(argv[1]);const auto tags=peak::parse_tags(file.payload);
        bool found=false;std::ofstream out(argv[2]);if(!out) throw std::runtime_error("cannot write oracle fixture");
        for(std::size_t i=0;i<tags.nodes.size();++i) {
            const auto& n=tags.nodes[i];const auto& parent=tags.nodes.at(n.parent);
            if(n.group!=0x23 || n.subtype!=0 || parent.group!=7 || parent.subtype!=0) continue;
            const auto data=decode_geotiff(scene::read_georeference(tags,i));
            check(data.model==1 && data.ct_projection==7 && data.parameter_count==7,"base-map definition");
            oracle_case(out,data,"saved-base-map");found=true;
            std::cout<<std::setprecision(17)<<"base-map radius="<<data.semi_major
                <<" lon0="<<data.parameters[1]<<" scale="<<data.pixel_scale[0]<<'\n';
        }
        check(found,"base-map georeference not found");
        oracle_case(out,geographic(),"geographic");
        auto a=geographic();a.transform_count=16;a.transform={2,1,0,100,-1,3,0,200,0,0,1,0,0,0,0,1};
        oracle_case(out,a,"affine");
        a.transform[0]=a.transform[1]=a.transform[4]=a.transform[5]=1;
        oracle_case(out,a,"singular-affine");
        auto projected=mercator();projected.transform_count=16;projected.scale_count=0;projected.tiepoint_count=0;
        projected.transform={20000,5000,0,-1000000,1000,-30000,0,4000000,0,0,1,0,0,0,0,1};
        oracle_case(out,projected,"merc-affine");
        projected.length_unit=9015;oracle_case(out,projected,"merc-affine-error-outputs");
        auto invalid_flag=mercator();invalid_flag.definition_valid=0;
        oracle_case(out,invalid_flag,"merc-defnValid-zero");
        for(auto ellipsoid:{32767,7030,7019,7008,7034})
            for(auto unit:{9001,9002,9003,9006,9007,9013,9014,9015,32767}) {
                auto m=mercator();m.ellipsoid=std::int16_t(ellipsoid);m.length_unit=std::int16_t(unit);m.meters_per_unit=1.234567890123;
                oracle_case(out,m,"merc-"+std::to_string(ellipsoid)+"-"+std::to_string(unit));
            }
        if(!out) throw std::runtime_error("oracle fixture write failed");
        std::cout<<"Wrote 52 cases / 6292 forward and inverse original-DLL comparisons\n";
    } else check(argc==1,"usage: geotiff_tests [base-map.peak oracle-fixture.tsv]");
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

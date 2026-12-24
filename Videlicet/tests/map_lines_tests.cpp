#include "videlicet/map_lines.hpp"
#include "videlicet/render.hpp"
#include "videlicet/shapefile.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool near(double a,double b,double eps=1e-4) {return std::abs(a-b)<=eps;}

// Minimal ESRI writer: PolyLine records, each a list of parts of (x,y).
using Part=std::vector<std::array<double,2>>;
std::vector<std::uint8_t> make_shp(const std::vector<std::vector<Part>>& records) {
    std::vector<std::uint8_t> out(100,0);
    const auto be=[&](std::size_t at,std::uint32_t v) {for(int k=0;k<4;++k) out[at+k]=std::uint8_t(v>>(24-8*k));};
    const auto le=[&](std::size_t at,std::uint32_t v) {for(int k=0;k<4;++k) out[at+k]=std::uint8_t(v>>(8*k));};
    const auto f64=[&](std::size_t at,double d) {std::uint64_t v;std::memcpy(&v,&d,8);for(int k=0;k<8;++k) out[at+k]=std::uint8_t(v>>(8*k));};
    be(0,9994);le(28,1000);le(32,3);
    std::uint32_t number=1;
    for(const auto& parts:records) {
        std::size_t points=0;for(const auto& p:parts) points+=p.size();
        const std::size_t content=44+4*parts.size()+16*points,at=out.size();
        out.resize(at+8+content,0);
        be(at,number++);be(at+4,std::uint32_t(content/2));
        le(at+8,3);le(at+8+36,std::uint32_t(parts.size()));le(at+8+40,std::uint32_t(points));
        std::size_t index=0,p_at=at+8+44,xy=p_at+4*parts.size();
        for(std::size_t k=0;k<parts.size();++k) {le(p_at+4*k,std::uint32_t(index));index+=parts[k].size();}
        for(const auto& part:parts) for(const auto& v:part) {f64(xy,v[0]);f64(xy+8,v[1]);xy+=16;}
    }
    be(24,std::uint32_t(out.size()/2));
    return out;
}
std::vector<std::uint8_t> make_dbf(const std::vector<std::string>& values) {
    std::vector<std::uint8_t> out(32+32+1,0);
    out[0]=3;
    const std::uint32_t n=std::uint32_t(values.size());
    for(int k=0;k<4;++k) out[4+k]=std::uint8_t(n>>(8*k));
    out[8]=65;out[10]=1+4; // header 65 bytes, record = flag + 4
    std::memcpy(&out[32],"A",1);out[32+11]='C';out[32+16]=4;
    out[64]=0x0D;
    for(const auto& v:values) {out.push_back(' ');std::string s=v;s.resize(4,' ');out.insert(out.end(),s.begin(),s.end());}
    return out;
}
void write(const std::filesystem::path& path,const std::vector<std::uint8_t>& bytes) {
    std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));
}

int main() {try {
    {
        const auto shp=shapefile::parse_shp(make_shp({{{{-84,33},{-83,34}},{{-80,30},{-80,31},{-79,31}}},{}}));
        check(shp.shape_type==3 && shp.records.size()==2,"shp record count");
        check(shp.records[0].parts.size()==2 && shp.records[0].parts[1].size()==3,"shp parts split by index");
        check(shp.records[0].parts[0][1]==std::array<double,2>{-83,34},"shp point values");
        check(shp.records[1].parts.empty(),"empty PolyLine record");
        const auto dbf=shapefile::parse_dbf(make_dbf({"I","U","S"}));
        check(dbf.fields==std::vector<std::string>{"A"} && dbf.rows.size()==3 && dbf.rows[1][0]=="U","dbf trimmed values");
        bool caught=false;try {shapefile::parse_shp({1,2,3});} catch(const std::exception&) {caught=true;}
        check(caught,"non-shapefile rejected");
        // i2_coastlines_conus_ak_hi.shp has unindexed junk between records; the
        // .shx offsets are authoritative.
        auto gapped=make_shp({{{{1,1},{2,2}}},{{{3,3},{4,4}}}});
        const std::size_t first=100,second=first+8+(44+4+32);
        gapped.insert(gapped.begin()+std::ptrdiff_t(second),16,0xAB);
        std::vector<std::uint8_t> shx(100,0);shx[2]=0x27;shx[3]=0x0A; // 9994 big-endian
        for(const std::size_t at:{first,second+16}) {
            const std::uint32_t words=std::uint32_t(at/2),length=(44+4+32)/2;
            for(int k=0;k<4;++k) shx.push_back(std::uint8_t(words>>(24-8*k)));
            for(int k=0;k<4;++k) shx.push_back(std::uint8_t(length>>(24-8*k)));
        }
        const auto indexed=shapefile::parse_shp(gapped,&shx);
        check(indexed.records.size()==2 && indexed.records[1].parts[0][0]==std::array<double,2>{3,3},".shx offsets skip gaps");
    }
    {
        // sub_10010EB0 quirk: collinear interior points have importance 0, the
        // 4th-largest importance is 0, so the threshold drops to 0: all kept.
        std::vector<std::array<float,3>> line;for(int i=0;i<6;++i) line.push_back({float(i),0,0});
        check(geometry::simplify_map_polyline(line,1.0f).size()==6,"collinear points survive the 4-point floor");
        // A spike and two tiny bumps: tolerance 1 keeps the spike, and the floor
        // keeps the 4 most important points (both ends, the spike, one bump).
        std::vector<std::array<float,3>> bumpy{{0,0,0},{1,0.01f,0},{2,0,0},{3,5,0},{4,0,0},{5,0.02f,0},{6,0,0}};
        const auto kept=geometry::simplify_map_polyline(bumpy,1.0f);
        check(kept.front()==bumpy.front() && kept.back()==bumpy.back(),"endpoints kept");
        check(std::find(kept.begin(),kept.end(),bumpy[3])!=kept.end(),"spike kept");
        check(kept.size()>=4 && kept.size()<bumpy.size(),"bumps simplified down to the floor");
        check(geometry::simplify_map_polyline(bumpy,0.0f).size()==bumpy.size(),"zero tolerance keeps everything");
        check(geometry::map_lod_tolerance(1)==0.035f && geometry::map_lod_tolerance(2)==0.1f && geometry::map_lod_tolerance(0)==0,"LOD tolerances");
    }
    {
        // lodThresholds {0,.025,.11} scaled by PolygonQualityFactor/100 = 0.2.
        check(geometry::map_lod(3,20,0.001f,true)==0,"fine scale LOD 0");
        check(geometry::map_lod(3,20,0.01f,true)==1,"medium scale LOD 1");
        check(geometry::map_lod(3,20,0.03f,true)==2,"coarse scale LOD 2");
        check(geometry::map_lod(3,20,0.03f,false)==0,"Auto outside navigator/focus scenes is LOD 0");
        check(geometry::map_lod(1,20,0.0f,false)==1,"explicit polygon quality");
    }
    {
        const auto fixed=geometry::map_line_width(0,2,25,0,4,2,0.5f,0.1f);
        check(near(fixed.half_width,0.5f) && near(fixed.pixel_width,2) && fixed.final_alpha==1,"Fixed (Pixels) half width");
        const auto mm=geometry::map_line_width(2,3,25,0,4,2,0.5f,0.1f);
        check(near(mm.half_width,0.3f) && mm.pixel_width==100,"Fixed (mm) width");
        const auto clamped=geometry::map_line_width(1,2,25,0,4,2,0.5f,0.1f);
        check(near(clamped.half_width,1.0f) && near(clamped.pixel_width,4),"Scaling clamps to the max pixel width");
        const auto faded=geometry::map_line_width(1,2,25,0,4,2,0.5f,0.03f*25/25);
        check(near(faded.pixel_width,1.5f) && near(faded.final_alpha,0.5f),"Scaling fades below LineMinDrawSize");
        check(geometry::map_line_drawn(faded,2) && !geometry::map_line_drawn({0.1f,0.5f,1},2),"draw gate");
    }
    {
        std::array<float,16> ortho{};ortho[0]=ortho[5]=0.01f;ortho[10]=ortho[15]=1;ortho[12]=0.3f;ortho[13]=-0.2f;
        const auto upp=geometry::map_units_per_pixel(ortho,480);
        check(upp && near(*upp,2.0/(480*0.01),1e-3),"orthographic units per pixel");
    }
    {
        geometry::PolygonMesh mesh;
        geometry::append_map_line(mesh,{{0,0,0},{10,0,0}},{1.0f});
        check(mesh.primitives.size()==1 && mesh.primitives[0].mode==5 && mesh.primitives[0].colors.empty(),"plain ribbon strip");
        const auto& v=mesh.primitives[0].vertices;
        check(v.size()==4 && v[0]==std::array<float,3>{0,1,0} && v[1]==std::array<float,3>{0,-1,0} && v[3]==std::array<float,3>{10,-1,0},"ribbon offsets +/-Width");
        mesh={};
        geometry::append_map_line(mesh,{{0,0,0},{10,0,0},{10,10,0}},{1.0f});
        const auto& corner=mesh.primitives[0].vertices;
        check(near(corner[2][0],9) && near(corner[2][1],1) && near(corner[3][0],11) && near(corner[3][1],-1),"right-angle miter");
        mesh={};
        geometry::append_map_line(mesh,{{0,0,0},{10,0,0},{0,0.001f,0}},{1.0f});
        const auto& spike=mesh.primitives[0].vertices;
        const float reach=std::hypot(spike[2][0]-10,spike[2][1]);
        check(reach<=3.0f+1e-4f,"hairpin miter capped at 3x Width");
        mesh={};
        geometry::append_map_line(mesh,{{0,0,0},{10,0,0},{10,10,0},{0,10,0},{0,0,0}},{1.0f});
        check(mesh.primitives[0].vertices.size()==10,"closed ring repeats its first station");
        mesh={};
        geometry::MapLineStyle soft{1.0f,std::array<std::uint8_t,4>{10,20,30,200},50};
        geometry::append_map_line(mesh,{{0,0,0},{10,0,0}},soft);
        check(mesh.primitives.size()>2,"soft edge adds across-width bands");
        check(mesh.primitives.front().colors.front()[3]==0 && mesh.primitives[mesh.primitives.size()/2].colors.back()[3]==200,"soft edge alpha ramps to opaque");
        check(near(geometry::map_line_edge_alpha(0.125f,0.25f),0.5f),"edge profile midpoint");
    }
    {
        const auto dir=std::filesystem::temp_directory_path()/"videlicet_map_lines_test";
        std::filesystem::create_directories(dir);
        write(dir/"roads.shp",make_shp({{{{0,0},{1,0}}},{{{0,1},{1,1}}},{{{0,2},{1,2}}}}));
        write(dir/"roads.dbf",make_dbf({"I","U","S"}));
        geometry::MapOverlayRequest roads;
        roads.kind=geometry::MapOverlayRequest::Kind::roads;
        roads.shapefile=dir/"roads.shp";
        roads.road_types={"I","U","","",""};
        roads.parameters={{"Render1",1},{"Render2",0},{"WidthOptions",0},{"lineWidthInPixels",2}};
        roads.project=[](double lon,double lat) {return std::array<float,3>{float(lon*100),float(lat*100),0};};
        roads.units_per_pixel=1;roads.units_per_km=1;
        auto mesh=geometry::map_overlay(roads);
        check(mesh.primitives.size()==1 && mesh.primitives[0].vertices[0][1]==1,"only Render1 (type I) drawn, projected, 1-unit half width");
        roads.parameters["Render2"]=1;
        check(geometry::map_overlay(roads).primitives.size()==2,"Render2 adds type U; unmatched S never drawn");
        roads.parameters["LineMinDrawSize"]=4;
        check(geometry::map_overlay(roads).primitives.empty(),"below LineMinDrawSize nothing is drawn");
        roads.parameters.erase("LineMinDrawSize");
        roads.parameters["OutLineOptions"]=3;roads.parameters["OutLineWidth"]=100;
        roads.outline_color=0xff0000ffu;
        mesh=geometry::map_overlay(roads);
        check(mesh.primitives.size()==4 && mesh.primitives[0].colors[0]==std::array<std::uint8_t,4>{255,0,0,255},"outline pass first in OutLineColor");
        check(near(mesh.primitives[0].vertices[0][1]-mesh.primitives[2].vertices[0][1],1),"outline is OutLineWidth% wider");
        {
            // CalculateVerticesFlat projects once for every LOD and width: the projected lines are cached per projection key
            roads.parameters["OutLineOptions"]=0;
            int calls=0;
            roads.project=[&calls](double lon,double lat) {++calls;return std::array<float,3>{float(lon*100),float(lat*100),0};};
            roads.projection_key="projection-a";
            const auto first=geometry::map_overlay(roads);
            const int projected=calls;
            check(projected>0,"first request projects");
            roads.units_per_pixel=3;
            const auto wider=geometry::map_overlay(roads);
            check(calls==projected,"another width reused the projected lines");
            roads.projection_key.clear();
            const auto plain=geometry::map_overlay(roads);
            check(calls>projected && plain.primitives.size()==wider.primitives.size(),"no key: not cached");
            bool same=true;
            for(std::size_t i=0;i<plain.primitives.size();++i) same=same && plain.primitives[i].vertices==wider.primitives[i].vertices;
            check(same,"cached lines build the same mesh as fresh projection");
            check(first.primitives[0].vertices!=wider.primitives[0].vertices,"the width still comes from the request");
            roads.projection_key="projection-b";
            calls=0;
            (void)geometry::map_overlay(roads);
            check(calls>0,"another projection key projects again");
            roads.units_per_pixel=1;roads.projection_key.clear();
            roads.project=[](double lon,double lat) {return std::array<float,3>{float(lon*100),float(lat*100),0};};
            roads.parameters["OutLineOptions"]=3;
        }

        write(dir/"borders.shp",make_shp({{{{0,0},{1,0}}}}));
        geometry::MapOverlayRequest border;
        border.shapefile=dir/"borders.shp";
        border.parameters={{"Selection",1},{"WidthOptions",0},{"lineWidthInPixels",2},{"SoftEdge",0},{"BorderQuality",0}};
        border.project=roads.project;border.units_per_pixel=1;border.units_per_km=1;
        border.border_type=2;
        check(geometry::map_overlay(border).primitives.size()==1,"Draw=All draws every border level");
        border.parameters["Draw"]=0;border.parameters["DrawCountry"]=0;
        check(geometry::map_overlay(border).primitives.empty(),"Country-only hides a sub-region manager's lines");
        border.parameters.erase("Draw");border.parameters.erase("DrawCountry");
        border.map_setting=false;
        check(geometry::map_overlay(border).primitives.empty(),"no 3DMapSetting: RebuildDBorders never validates");
        border.map_setting=true;
        border.parameters["Selection"]=0;
        bool caught=false;try {geometry::map_overlay(border);} catch(const std::exception&) {caught=true;}
        check(caught,"global-manager path throws");
        std::filesystem::remove_all(dir);
    }
    {
        // Shared shapefile parse (geometry::shape_data): parsed once per file, safe from
        // several threads, and a table request upgrades the entry without re-parsing the shapes.
        const auto dir=std::filesystem::temp_directory_path()/"videlicet_shape_cache_test";
        std::filesystem::remove_all(dir);
        std::filesystem::create_directories(dir/"shapes");
        write(dir/"shapes"/"a.shp",make_shp({{{{0,0},{1,0}}},{{{0,1},{1,1}}}}));
        write(dir/"shapes"/"a.dbf",make_dbf({"I","U"}));
        const auto plain=geometry::shape_data(dir/"shapes"/"a.shp",false);
        check(plain->shp.records.size()==2 && !plain->has_table,"shape_data without a table");
        check(geometry::shape_data(dir/"shapes"/"a.shp",false)==plain,"a second request re-parsed the shapefile");
        const auto with_table=geometry::shape_data(dir/"shapes"/"a.shp",true);
        check(with_table->has_table && with_table->dbf.rows.size()==2 && with_table->shp.records.size()==2,"table upgrade");
        check(geometry::shape_data(dir/"shapes"/"a.shp",false)==with_table && geometry::shape_data(dir/"shapes"/"a.shp",true)==with_table,
              "the upgraded entry is not shared");
        // Concurrent first use of one file: every thread gets the same parse.
        write(dir/"shapes"/"b.shp",make_shp({{{{0,0},{1,0}}}}));
        write(dir/"shapes"/"b.dbf",make_dbf({"I"}));
        std::vector<std::shared_ptr<const geometry::ShapeData>> seen(6);
        std::vector<std::thread> threads;
        for(std::size_t i=0;i<seen.size();++i)
            threads.emplace_back([&,i] {seen[i]=geometry::shape_data(dir/"shapes"/"b.shp",true);});
        for(auto& thread:threads) thread.join();
        for(const auto& one:seen) check(one==seen.front() && one->has_table,"concurrent first use produced different parses");
        bool threw=false;try {geometry::shape_data(dir/"shapes"/"missing.shp",false);} catch(const std::exception&) {threw=true;}
        check(threw,"a missing shapefile did not throw");

        // Warming at BACKGROUND LOAD: prefetch_assets parses the scene's shapefiles ahead of the
        // frame. Deleting the files afterwards proves the later request is served from that parse.
        write(dir/"shapes"/"warm.shp",make_shp({{{{0,0},{2,0}}}}));
        write(dir/"shapes"/"warm.dbf",make_dbf({"I"}));
        write(dir/"shapes"/"warm_border.shp",make_shp({{{{0,0},{3,0}}}}));
        render::AssetRefs refs;
        refs.shapes={{"$DATA_ROOT/shapes/warm.shp",true},{"$DATA_ROOT/shapes/warm_border.shp",false},{"$DATA_ROOT/shapes/absent.shp",true}};
        (void)render::prefetch_assets(refs,dir);
        std::filesystem::remove(dir/"shapes"/"warm.shp");std::filesystem::remove(dir/"shapes"/"warm.dbf");
        std::filesystem::remove(dir/"shapes"/"warm_border.shp");
        const auto warm=geometry::shape_data(dir/"shapes"/"warm.shp",true);
        check(warm->has_table && warm->shp.records.size()==1,"prefetch did not warm the shapefile and its table");
        check(geometry::shape_data(dir/"shapes"/"warm_border.shp",false)->shp.records.size()==1,"prefetch did not warm the border shapefile");
        // A cancelled prefetch parses nothing more.
        write(dir/"shapes"/"late.shp",make_shp({{{{0,0},{1,1}}}}));
        std::atomic<bool> cancel{true};
        refs.shapes={{"$DATA_ROOT/shapes/late.shp",false}};
        (void)render::prefetch_assets(refs,dir,&cancel);
        std::filesystem::remove(dir/"shapes"/"late.shp");
        threw=false;try {geometry::shape_data(dir/"shapes"/"late.shp",false);} catch(const std::exception&) {threw=true;}
        check(threw,"a cancelled prefetch still parsed a shapefile");
        std::filesystem::remove_all(dir);
    }
    std::cout<<"Map line tests passed\n";
    return 0;
} catch(const std::exception& error) {
    std::cerr<<"Map line test failure: "<<error.what()<<"\n";return 1;
}}

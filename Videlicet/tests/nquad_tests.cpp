#include "videlicet/geometry.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<std::size_t N> void near(std::array<float,N> a,std::array<float,N> b) {
    for(std::size_t k=0;k<N;++k) if(std::abs(a[k]-b[k])>=.0001f)
        throw std::runtime_error("Nquad coordinate mismatch: "+std::to_string(a[k])+" expected "+std::to_string(b[k]));
}
int main(int argc,char** argv) {try {
    using geometry::nquad;
    const auto base=nquad({});
    check(base.primitives.size()==1 && base.primitives[0].mode==6,"native single-cell fan");
    const auto& p=base.primitives[0];
    near(p.vertices[0],{-50,-150,0});near(p.vertices[1],{50,-150,0});
    near(p.vertices[2],{50,150,0});near(p.vertices[3],{-50,150,0});
    check(base.normal==std::array<std::int16_t,3>{0,0,32767},"normal packing");
    check(p.texcoords==std::vector<std::array<std::int16_t,2>>{{0,0},{32767,0},{32767,32767},{0,32767}},"default UV");
    check(base.outline_primitives[0].vertices==p.vertices,"closed contour ordering");
    std::map<std::string,float> hand{{"widthT",1.7f},{"widthL",4.6f},{"height",48.9f},{"centerY",1}};
    auto m=nquad(hand);
    near(m.primitives[0].vertices[0],{-2.3f,0,0});near(m.primitives[0].vertices[2],{.85f,48.9f,0});
    hand["height"]=35.5f;near(nquad(hand).primitives[0].vertices[3],{-.85f,35.5f,0});
    // Anchoring is at the selected longitudinal end's width, not max(widthT,widthL).
    std::map<std::string,float> q{{"widthT",20},{"widthL",40},{"height",80},{"depth",60},{"shift",10}};
    m=nquad(q);near(m.primitives[0].vertices[0],{-25,-40,-30});
    near(m.primitives[0].vertices[2],{15,40,30});
    check(m.normal==std::array<std::int16_t,3>{0,-19660,26213},"tilted normal");
    for(int cx=0;cx<3;++cx) for(int cy=0;cy<3;++cy) {
        q["centerX"]=float(cx);q["centerY"]=float(cy);
        const float dx=(cy==1?5.0f:cy==2?-5.0f:0.0f)+(cx==1?1.0f:cx==2?-1.0f:0.0f)*(cy==1?20:cy==2?10:15);
        const float dy=cy==1?40.0f:cy==2?-40.0f:0.0f,dz=cy==1?30.0f:cy==2?-30.0f:0.0f;
        near(nquad(q).primitives[0].vertices[0],{-25+dx,-40+dy,-30+dz});
    }
    q["centerX"]=q["centerY"]=0;q["orientation"]=1;
    m=nquad(q);near(m.primitives[0].vertices[0],{-40,-5,30});
    near(m.primitives[0].vertices[2],{40,15,-30});
    check(m.normal==std::array<std::int16_t,3>{19660,0,26213},"horizontal normal");
    check(m.outline_primitives[0].vertices[0]==m.primitives[0].vertices[1],"horizontal outline start");
    for(int o=0;o<2;++o) {
        q["orientation"]=float(o);q["cropH"]=25;q["cropL"]=10;q["texCoord"]=0;
        m=nquad(q);const auto& v=m.primitives[0].vertices;
        if(o==0) {near(v[0],{-23,-32,-24});near(v[2],{15,20,15});}
        else {near(v[0],{-20,-10,15});near(v[2],{32,15,-24});}
        check(m.primitives[0].texcoords==p.texcoords,"stretch crop retained custom corners");
        q["texCoord"]=1;m=nquad(q);const auto& uv=m.primitives[0].texcoords;
        if(o==0) check(uv[0][1]==3276 && uv[2][1]==24575,"independent tile crop V");
        else check(uv[0][0]==8191 && uv[2][0]==29490,"independent tile crop U");
    }
    const auto tess=nquad({{"II",3},{"JJ",2}});
    check(tess.primitives.size()==3 && tess.outline_primitives[0].vertices.size()==10,"tessellation counts");
    for(const auto& strip:tess.primitives) check(strip.mode==5 && strip.vertices.size()==6,"native strips");
    near(tess.primitives[1].vertices[2],{-50.0f/3,0,0});
    const auto vertical=nquad({{"JJ",3}});
    check(vertical.primitives.size()==1 && vertical.primitives[0].vertices.size()==8,"one-column strip");
    check(nquad({{"cropH",-10}}).primitives[0].vertices==p.vertices,"negative crop ignored");
    near(nquad({{"cropH",100}}).primitives[0].vertices[2],{50,-150,0});
    // The foreign data_ptr must not be interpreted as an address or a dimension.
    check(nquad({{"data_ptr",std::numeric_limits<float>::quiet_NaN()}}).primitives[0].vertices==p.vertices,"foreign pointer ignored");
    {
        scene::Container::Extrusion extrusion;extrusion.bevel_size=0;
        extrusion.simple.points.resize(2);
        extrusion.simple.points[0].position={0,0,0};
        extrusion.simple.points[1].position={0,0,-20};
        extrusion.backface=true;
        const auto tilted=nquad({{"height",80},{"depth",60}});
        check(tilted.outlines.size()==1 && tilted.outlines[0].size()==5,"XYZ outline import closure");
        const auto expanded=geometry::polygon_extrusion_mesh(tilted,extrusion);
        check(expanded.size()==3,"Nquad front, side, back count");
        near(expanded[0].primitive.vertices[0],{-50,-40,-30});
        near(expanded[0].primitive.vertices[2],{50,40,30});
        near(expanded[1].primitive.vertices[0],{-50,-40,0});
        near(expanded[1].primitive.vertices[1],{-50,-40,-20});
        near(expanded[2].primitive.vertices[0],{-50,-40,-50});
        check(expanded[0].normals[0]==std::array<std::int16_t,3>{0,0,32767},"native front cap normal");
        check(expanded[2].normals[0]==std::array<std::int16_t,3>{0,0,-32767},"native back cap normal");
        check(expanded[0].primitive.texcoords==tilted.primitives[0].texcoords,"front cap UV preservation");
        for(const auto& uv:expanded[2].primitive.texcoords) check(uv==std::array<std::int16_t,2>{0,0},"native back cap zero UV");
        check(expanded[1].primitive.texcoords.empty(),"side UVs should not be inherited from outlines");
        for(int orientation:{0,1}) {
            const auto ring=nquad({{"isBorder",1},{"orientation",float(orientation)},{"height",100}});
            check(ring.outlines.size()==2 && ring.outlines[0].size()==5 && ring.outlines[1].size()==5,"two closed border extrusion contours");
            const auto hollow=geometry::polygon_extrusion_mesh(ring,extrusion);
            check(hollow.size()==4,"border extrusion needs both side walls");
            check(hollow[0].primitive.mode==5 && hollow[0].primitive.vertices.size()==10 &&
                  hollow[3].primitive.vertices.size()==11,"border caps must retain hole strip/parity");
            extrusion.bevel_size=2;
            const auto beveled=geometry::polygon_extrusion_mesh(ring,extrusion);
            check(beveled.size()>hollow.size(),"border bevel did not add side segments");
            for(const auto& batch:beveled) for(const auto& v:batch.primitive.vertices)
                for(float component:v) check(std::isfinite(component),"nonfinite border bevel");
            extrusion.bevel_size=0;
        }
        // Full XYZ controls closure, even if first and last projected XY match.
        const auto vertical=nquad({{"height",0},{"depth",50}});
        check(vertical.outlines[0].size()==5,"source Z difference lost closure point");
    }
    {
        std::map<std::string,float> border{{"isBorder",1},{"height",100}};
        auto shape=nquad(border);
        check(!shape.normal,"border incorrectly retained native-disabled normals");
        check(shape.primitives.size()==1 && shape.primitives[0].mode==5 &&
              shape.primitives[0].vertices.size()==10,"single closed border strip");
        near(shape.primitives[0].vertices[0],{-60,60,0});
        near(shape.primitives[0].vertices[1],{-50,50,0});
        check(shape.primitives[0].vertices[8]==shape.primitives[0].vertices[0],"border closing pair");
        check(shape.primitives[0].texcoords[0]==std::array<std::int16_t,2>{0,32767} &&
              shape.primitives[0].texcoords[8]==std::array<std::int16_t,2>{32767,32767},"border U seam");
        check(shape.outline_primitives.size()==2,"two border contours");
        near(shape.outline_primitives[0].vertices[0],{-60,-60,0});
        near(shape.outline_primitives[1].vertices[0],{-50,-50,0});
        near(shape.outline_primitives[1].vertices[1],{-50,50,0});
        check(shape.outline_primitives[0].texcoords[3]==std::array<std::int16_t,2>{32767,32767},"outer seam restart");
        border["fTxU_00"]=.8f;border["fTxV_11"]=.2f;
        check(nquad(border).primitives[0].texcoords==shape.primitives[0].texcoords,"border inherited panel UVs");
        border["borderL"]=20;shape=nquad(border);
        near(shape.primitives[0].vertices[0],{-59,60,0});
        near(shape.outline_primitives[0].vertices[0],{-72,-70,0});
        border["orientation"]=1;shape=nquad(border);
        near(shape.primitives[0].vertices[0],{-60,-59,0});
        near(shape.outline_primitives[0].vertices[0],{-60,-59,0});
        border["orientation"]=0;border["borderL"]=10;border["widthT"]=40;
        shape=nquad(border);const auto right=shape.primitives[0].vertices[2];
        check(std::abs(right[1]-60)<.0001f &&
              std::abs(((right[0]-20)*100+(right[1]-50)*30)/std::sqrt(10900.0f)-10)<.0001f,
              "tapered border must intersect offset edges");
        border["widthT"]=100;
        for(int u:{1,3}) for(int v:{1,2}) {
            border["II"]=float(u);border["JJ"]=float(v);shape=nquad(border);
            const unsigned batches=v==1?1:u==1?4:4*v;
            check(shape.primitives.size()==batches,"border subdivision batch count");
            for(const auto& batch:shape.primitives) {
                const unsigned count=v==1?8*u+2:u==1?2*(v+1):2*(u+1);
                check(batch.mode==5 && batch.vertices.size()==count,"border subdivision stream count");
                // Every nondegenerate triangle must face forward.
                for(std::size_t i=2;i<batch.vertices.size();++i) {
                    const auto a=batch.vertices[i-2],b=batch.vertices[i-1],c=batch.vertices[i];
                    const float area=((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))*(i%2?-1:1);
                    check(area>=-.001f,"border strip reversed winding");
                }
            }
            check(shape.outline_primitives[0].vertices.size()==unsigned(4*u) &&
                  shape.outline_primitives[1].vertices.size()==unsigned(4*u),"border contour subdivision uses II only");
        }
        border["II"]=border["JJ"]=1;border["cropH"]=100;
        shape=nquad(border); // Parallel intersection branch stays finite.
        for(const auto& batch:shape.primitives) for(const auto& point:batch.vertices)
            for(float v:point) check(std::isfinite(v),"collapsed border emitted nonfinite point");
    }
    for(auto invalid:std::vector<std::map<std::string,float>>{{{"II",0}},{{"JJ",1.5f}},{{"widthL",INFINITY}},
        {{"orientation",2}},{{"isBorder",1},{"borderH",INFINITY}},{{"height",0},{"depth",0}}}) {
        bool rejected=false;try{(void)nquad(invalid);}catch(const std::invalid_argument&){rejected=true;}
        check(rejected,"invalid/unsupported Nquad silently accepted");
    }
    std::cout<<"Nquad geometry unit tests passed\n";
    if(argc==2) {
        unsigned total=0,passed=0,unsupported=0,scenes=0,extrusions=0;
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=peak::load(entry.path());const auto s=scene::read(file,peak::parse_tags(file.payload));
            bool used=false;
            for(std::size_t i=0;i<s.containers.size();++i) {
                const auto& c=s.containers[i];if(c.plugin_names!=std::vector<std::string>{"Nquad"}) continue;
                ++total;used=true;
                std::cout<<entry.path().generic_string()<<'\t'<<i;
                std::cout<<"\textrusion="<<(c.extrusion_active && c.has_extrusion);
                for(const auto& [key,value]:c.geometry_parameters) std::cout<<'\t'<<key<<'='<<value;
                try {
                    const auto shape=nquad(c.geometry_parameters);
                    check(!shape.primitives.empty(),"corpus Nquad empty");
                    for(const auto& batch:shape.primitives) for(const auto& point:batch.vertices)
                        for(float value:point) check(std::isfinite(value),"corpus Nquad nonfinite");
                    if(c.extrusion_active && c.has_extrusion) {
                        ++extrusions;check(c.extrusion.has_value(),"missing active extrusion data");
                        (void)geometry::polygon_extrusion_mesh(shape,*c.extrusion);
                    }
                    ++passed;std::cout<<"\tPASS\n";
                }catch(const std::invalid_argument& e) {++unsupported;std::cout<<"\tUNSUPPORTED "<<e.what()<<'\n';}
            }
            scenes+=used;
        }
        std::cout<<"Nquad corpus scenes="<<scenes<<" total="<<total<<" passed="<<passed<<" unsupported="<<unsupported<<" extrusions="<<extrusions<<'\n';
        check(total!=0,"no Nquad scenes found");
    }
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

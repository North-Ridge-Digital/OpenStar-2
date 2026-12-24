#include "videlicet/geometry.hpp"
#include "videlicet/scene.hpp"
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>

void check(bool b) {if(!b) throw std::runtime_error("geometry assertion failed");}
int main(int argc,char** argv) {
    try {
        {
            videlicet::scene::Container::Polygon polygon;
            for(float size:{50.0f,20.0f}) {
                videlicet::scene::Container::Polygon::Spline spline;spline.style=0x80;
                for(auto p:std::array<std::array<float,2>,4>{{{-size,-size},{size,-size},{size,size},{-size,size}}}) {
                    videlicet::scene::Container::Polygon::Point point;point.position=p;spline.points.push_back(point);
                }
                polygon.splines.push_back(spline);
            }
            const auto mesh=videlicet::geometry::polygon_mesh(polygon);
            check(mesh.outline_primitives.size()==2);
            for(std::size_t k=0;k<2;++k) {
                const auto& edge=mesh.outline_primitives[k];
                check(edge.mode==2 && edge.vertices.size()==mesh.outlines[k].size());
                check(edge.texcoords.empty() && edge.colors.empty());
                for(std::size_t i=0;i<edge.vertices.size();++i)
                    check(edge.vertices[i]==std::array<float,3>{mesh.outlines[k][i][0],mesh.outlines[k][i][1],0});
            }
        }
        {
            using videlicet::geometry::ring;
            const auto full=ring({{"corners",8}},0);
            check(full.outline_primitives.size()==2);
            for(std::size_t k=0;k<2;++k) {
                const auto& contour=full.outline_primitives[k];
                check(contour.mode==2 && contour.vertices.size()==8 && contour.texcoords.empty() && contour.colors.empty());
                for(std::size_t i=0;i<8;++i)
                    check(contour.vertices[i]==std::array<float,3>{full.outlines[k][i][0],full.outlines[k][i][1],0});
            }
            const auto half=ring({{"corners",8},{"Angle",180}},0);
            check(half.outline_primitives.size()==1 && half.outline_primitives[0].vertices.size()==10);
            const auto sector=ring({{"corners",8},{"Angle",180},{"InnerRadius",0}},0);
            check(sector.outline_primitives[0].vertices.size()==6 &&
                  sector.outline_primitives[0].vertices.front()==std::array<float,3>{0,0,0});
            check(ring({{"Angle",0}},0).outline_primitives.empty());
        }
        {
            const auto circle=videlicet::geometry::circle({{"corners",8}},0);
            check(circle.outline_primitives.size()==1 && circle.outline_primitives[0].mode==2);
            const auto& edge=circle.outline_primitives[0];
            check(edge.vertices.size()==8 && edge.texcoords.size()==8);
            for(std::size_t i=0;i<8;++i) {
                check(edge.vertices[i]==circle.primitives[0].vertices[i+1]);
                check(edge.texcoords[i]==circle.primitives[0].texcoords[i+1]);
            }
            const auto rect=videlicet::geometry::rectangle({{"use_vertexcolors",1}},0,
                {{"upperleft",0xff00ff00},{"upperright",0xff00ff00},
                 {"lowerleft",0xff00ff00},{"lowerright",0xff00ff00}});
            const auto& outline=rect.outline_primitives[0];
            check(outline.vertices.size()==rect.outlines[0].size() && outline.texcoords.size()==outline.vertices.size());
            check(outline.colors.size()==outline.vertices.size());
            for(const auto& color:outline.colors) check(color==std::array<std::uint8_t,4>{0,255,0,255});
        }
        {
            using videlicet::geometry::wire_batches;
            const auto strip=wire_batches(5,5),fan=wire_batches(6,5),quad=wire_batches(8,6);
            check(strip.size()==3 && strip[0].mode==2 && strip[1].mode==3);
            check(strip[0].indices==std::vector<std::size_t>{0,1,2});
            check(strip[1].indices==std::vector<std::size_t>{1,3,2});
            check(strip[2].indices==std::vector<std::size_t>{2,4,3});
            check(fan[1].indices==std::vector<std::size_t>{0,3,2});
            check(fan[2].indices==std::vector<std::size_t>{0,4,3});
            check(quad[0].indices==std::vector<std::size_t>{0,1,2,3});
            check(quad[1].indices==std::vector<std::size_t>{2,4,5,3});
            check(wire_batches(4,6)[1].indices==std::vector<std::size_t>{3,4,5});
            check(wire_batches(7,8)[1].indices==std::vector<std::size_t>{4,5,6,7});
            for(unsigned mode:{0u,1u,2u,3u,9u}) {
                const auto batches=wire_batches(mode,4);
                check(batches.size()==1 && batches[0].mode==(mode==9?2:mode));
                check(batches[0].indices==std::vector<std::size_t>{0,1,2,3});
            }
            check(wire_batches(5,0).empty());
            for(auto [mode,count]:{std::pair{4u,4u},{5u,2u},{6u,1u},{7u,5u},{8u,5u},{10u,3u}}) {
                bool rejected=false;
                try {(void)wire_batches(mode,count);}catch(const std::invalid_argument&) {rejected=true;}
                check(rejected);
            }
        }
        {
            using videlicet::geometry::pack_texture_coordinate;
            check(pack_texture_coordinate(0)==0 && pack_texture_coordinate(1)==32767);
            check(pack_texture_coordinate(0.5f)==16383 && pack_texture_coordinate(-0.5f)==-16383);
            check(pack_texture_coordinate(2)==-2 && pack_texture_coordinate(-2)==2); // wraps, not clamps
            check(pack_texture_coordinate(100000)==0);
            check(pack_texture_coordinate(std::numeric_limits<float>::infinity())==0);
            check(pack_texture_coordinate(std::numeric_limits<float>::quiet_NaN())==0);
        }
        {
            using videlicet::geometry::ribbon_open_spline;
            check(ribbon_open_spline({}).empty() && ribbon_open_spline({{1,2,3}}).empty());
            const auto line=ribbon_open_spline({{-4,2,50},{8,6,50}});
            check(line.size()==1);
            for(unsigned axis=0;axis<3;++axis) {
                check(std::abs(line[0].c[axis])<1e-6 && std::abs(line[0].d[axis])<1e-6);
                check(std::abs(line[0].b[axis]-std::array<double,3>{12,4,0}[axis])<1e-6);
            }
            const auto arch=ribbon_open_spline({{0,0,1},{1,1,3},{2,0,1}});
            check(arch.size()==2);
            check(std::abs(arch[0].b[1]-1.5)<1e-6 && std::abs(arch[0].c[1])<1e-6 &&
                  std::abs(arch[0].d[1]+0.5)<1e-6);
            // Width is a spline component, not copied from an arbitrary endpoint.
            check(std::abs(arch[0].b[2]-3)<1e-6 && std::abs(arch[0].d[2]+1)<1e-6);
            const std::vector<std::array<float,3>> points{{0,0,50},{1,8,60},{3,-4,25},{12,2,5},
                {12,2,9},{-5,3,80},{3,19,10},{20,-2,30}};
            const auto curve=ribbon_open_spline(points);
            check(curve.size()==points.size()-1);
            for(std::size_t i=0;i<curve.size();++i) for(unsigned axis=0;axis<3;++axis) {
                const auto& s=curve[i];
                check(s.point[axis]==points[i][axis]);
                check(std::abs(s.point[axis]+s.b[axis]+s.c[axis]+s.d[axis]-points[i+1][axis])<1e-9);
                if(i+1<curve.size()) {
                    check(std::abs(s.b[axis]+2*s.c[axis]+3*s.d[axis]-curve[i+1].b[axis])<1e-9);
                    check(std::abs(2*s.c[axis]+6*s.d[axis]-2*curve[i+1].c[axis])<1e-4);
                }
                if(i==0) check(std::abs(s.c[axis])<1e-4);
                if(i+1==curve.size()) check(std::abs(2*s.c[axis]+6*s.d[axis])<1e-4);
            }
            bool rejected=false;
            try {(void)ribbon_open_spline({{0,std::numeric_limits<float>::infinity(),1}});}
            catch(const std::invalid_argument&) {rejected=true;}
            check(rejected);
            using videlicet::geometry::RibbonOpenSpline;
            check(!RibbonOpenSpline({}).sample_pseudo(0));
            const RibbonOpenSpline singleton({{2,3,4}});
            check(singleton.node_lengths()==std::vector<float>{0});
            check(singleton.sample_pseudo(2)->position==std::array<float,3>{2,3,4});
            check(singleton.sample_pseudo(-2)->slope==std::array<float,3>{0,0,0});
            const RibbonOpenSpline straight({{0,0,50},{100,0,50}});
            check(std::abs(straight.node_lengths().back()-100)<0.001f);
            check(straight.sample_pseudo(-1)->position==std::array<float,3>{0,0,50});
            check(straight.sample_pseudo(-1)->slope==std::array<float,3>{100,0,0});
            const auto middle=straight.sample_pseudo(straight.node_lengths().back()*0.5f);
            check(std::abs(middle->position[0]-50)<1e-5 && middle->position[2]==50);
            const auto end=straight.sample_pseudo(straight.node_lengths().back());
            check(end->position==std::array<float,3>{100,0,50});
            check(end->slope==std::array<float,3>{0,0,0}); // not extrapolated final derivative
            const float total=straight.node_lengths().back();
            const auto batch=straight.sample_batch_pseudo({0,total*0.5f,total,total*1.5f});
            check(batch.size()==4 && batch[2].slope==std::array<float,3>{100,0,0});
            check(std::abs(batch[3].position[0]-150)<1e-4);
            check(straight.sample_batch_pseudo({}).empty());
            const RibbonOpenSpline width_only({{0,0,0},{0,0,10}});
            check(std::abs(width_only.node_lengths().back()-10)<0.001f); // length includes width
            const RibbonOpenSpline tiny({{0,0,1},{0.0000001f,0,1}});
            check(tiny.sample_pseudo(tiny.node_lengths().back()*0.5f)->position[0]==0);
            const RibbonOpenSpline identical({{4,5,6},{4,5,6},{4,5,6}});
            check(identical.node_lengths()==std::vector<float>{0,0,0});
            check(identical.sample_pseudo(1)->position==std::array<float,3>{4,5,6});
            const RibbonOpenSpline curved({{0,0,50},{1,1,50},{2,0,50}});
            const auto sampled=curved.sample_pseudo(curved.node_lengths()[1]*0.5f);
            check(std::abs(sampled->position[0]-0.5)<1e-6 && std::abs(sampled->position[1]-0.6875)<1e-6);
            check(std::abs(sampled->slope[0]-1)<1e-6 && std::abs(sampled->slope[1]-1.125)<1e-6);
            check(curved.node_lengths().back()>2.8f && curved.node_lengths().back()<3.0f);
            const auto curved_batch=curved.sample_batch_pseudo({0,curved.node_lengths()[1],curved.node_lengths().back()});
            check(std::abs(curved_batch.back().slope[1]+1.5f)<1e-6);
            check(std::abs(curved_batch[1].slope[1])<1e-6);
            // The batch cursor never rewinds, unlike repeated single calls.
            const auto reverse=curved.sample_batch_pseudo({curved.node_lengths().back(),0});
            check(std::abs(reverse.back().position[1]+1)<1e-4);
            rejected=false;
            try {(void)straight.sample_pseudo(std::numeric_limits<float>::quiet_NaN());}
            catch(const std::invalid_argument&) {rejected=true;}
            check(rejected);
        }
        {
            using videlicet::geometry::ribbon;
            std::map<std::string,float> p{{"nofControlPoints",2},{"nofPolygons",2},
                {"controlPointX_1",0},{"controlPointX_2",100},{"controlPointW_1",20}};
            const auto mesh=ribbon(p);const auto& strip=mesh.primitives.at(0);
            check(strip.mode==5 && strip.vertices.size()==6 && strip.texcoords.size()==6);
            check(strip.vertices[0]==std::array<float,3>{0,10,0} && strip.vertices[1]==std::array<float,3>{0,-10,0});
            check(std::abs(strip.vertices[4][0]-100)<1e-4 && strip.vertices[4][1]==10);
            check(strip.texcoords[0]==std::array<std::int16_t,2>{0,32767});
            check(strip.texcoords.back()[0]>=32766 && strip.texcoords.back()[1]==0);
            check(mesh.outlines[0].size()==6 && mesh.outlines[0].front()==std::array<float,2>{0,-10} &&
                  mesh.outlines[0].back()==std::array<float,2>{0,10});
            check(mesh.outline_primitives.size()==1 && mesh.outline_primitives[0].mode==2);
            const auto& contour=mesh.outline_primitives[0];
            check(contour.vertices.size()==6 && contour.texcoords.size()==6);
            for(std::size_t i=0;i<6;++i) {
                check(contour.vertices[i]==std::array<float,3>{mesh.outlines[0][i][0],mesh.outlines[0][i][1],0});
                check(contour.texcoords[i]==std::array<std::int16_t,2>{0,0});
            }
            p["controlPointsAlign"]=0;check(ribbon(p).primitives[0].vertices[0][1]==20);
            p["controlPointsAlign"]=2;check(ribbon(p).primitives[0].vertices[1][1]==-20);
            for(unsigned direction=0;direction<4;++direction) {
                p["textureDirection"]=float(direction);const auto uv=ribbon(p).primitives[0].texcoords[0];
                check(uv==std::array<std::int16_t,2>{std::int16_t(direction==1?32767:0),std::int16_t(direction==0?32767:0)});
            }
            p["render"]=0;check(ribbon(p).primitives.empty() && ribbon(p).outlines[0].size()==6);
            for(const auto* mode:{"workingMode","periodic","rotation","useCaps","bumpOptions","use_progress","slaveMode"}) {
                p[mode]=1;bool rejected=false;
                try {(void)ribbon(p);}catch(const std::invalid_argument&) {rejected=true;}
                check(rejected);p[mode]=0;
            }
            // nofPolygons == 1 uses CVSinglePolygonSpline: the control polygon itself.
            using videlicet::geometry::RibbonPolylineSpline;
            const auto near=[](float a,float b) {return std::abs(a-b)<1e-3f;};
            const RibbonPolylineSpline straight({{0,0,10},{100,0,10},{200,0,10}});
            check(straight.node_lengths()==std::vector<float>{0,100,200});
            const auto end=*straight.control_point(0),mid=*straight.control_point(1);
            check(end.position==std::array<float,3>{0,0,10} && end.slope==std::array<float,3>{100,0,1});
            check(near(mid.position[2],10) && near(mid.slope[0],100) && near(mid.slope[1],0) && near(mid.slope[2],1));
            // Right angle: miter direction (1,1), scale 1/sin(45 deg).
            const RibbonPolylineSpline corner({{0,0,10},{100,0,10},{100,100,10}});
            const auto bend=*corner.control_point(1);
            check(near(bend.slope[0],1) && near(bend.slope[1],1) && near(bend.slope[2],1.41421356f) && near(bend.position[2],14.1421356f));
            check(!corner.control_point(3));
            // A hairpin would need 1/sin(small/2): capped at 5.
            const RibbonPolylineSpline hairpin({{0,0,10},{100,0,10},{0,30,10}});
            check(near(hairpin.control_point(1)->slope[2],5) && near(hairpin.control_point(1)->position[2],50));
            std::map<std::string,float> single{{"nofControlPoints",3},{"nofPolygons",1},
                {"controlPointX_1",0},{"controlPointX_2",100},{"controlPointX_3",100},
                {"controlPointY_1",0},{"controlPointY_2",0},{"controlPointY_3",100},{"controlPointW_1",20}};
            const auto polyline=ribbon(single);const auto& band=polyline.primitives.at(0);
            check(band.vertices.size()==6 && band.texcoords.size()==6);
            check(band.vertices[0]==std::array<float,3>{0,10,0} && band.vertices[1]==std::array<float,3>{0,-10,0});
            // Mid node: half width 10*sqrt2 along the miter normal (-1,1)/sqrt2 scaled: (100-10, 0+10)/(100+10, -10).
            check(near(band.vertices[2][0],90) && near(band.vertices[2][1],10) && near(band.vertices[3][0],110) && near(band.vertices[3][1],-10));
        }
        {
            using videlicet::geometry::rectangle;
            const auto plain=rectangle({},0);
            check(plain.primitives.size()==1 && plain.primitives[0].mode==5);
            check(plain.primitives[0].vertices==std::vector<std::array<float,3>>{{50,-50,0},{50,50,0},{-50,-50,0},{-50,50,0}});
            check(plain.outlines[0]==std::vector<std::array<float,2>>{{50,50},{-50,50},{-50,-50},{50,-50}});
            check(plain.primitives[0].texcoords[0]==std::array<std::int16_t,2>{32767,0});
            const auto tess=rectangle({{"Tesselation",10}},0);
            check(tess.primitives.size()==10 && tess.primitives[0].vertices.size()==22 && tess.outlines[0].size()==40);
            check(rectangle({{"Tesselation",10}},5).primitives.size()==1);
            const auto rounded=rectangle({{"bevel",10},{"corners",4},{"Tesselation",2}},0);
            check(rounded.primitives.size()==18 && rounded.outlines[0].size()==24);
            check(rounded.primitives[4].mode==6 && rounded.primitives[4].vertices.size()==6);
            check(rounded.primitives[4].vertices[0]==std::array<float,3>{-40,40,0});
            check(std::abs(rounded.primitives[4].vertices[1][1]-45)<1e-5);
            check(rounded.primitives[5].mode==5 && rounded.primitives[5].vertices.size()==10);
            for(const auto& batch:rounded.primitives) {
                check(batch.texcoords.size()==batch.vertices.size());
                for(auto p:batch.vertices) check(std::isfinite(p[0]) && std::isfinite(p[1]) && std::abs(p[0])<=50.00001 && std::abs(p[1])<=50.00001);
            }
            const auto collapsed=rectangle({{"width",0},{"height",0},{"bevel",10},{"corners",0}},0);
            check(collapsed.primitives.size()==4 && collapsed.outlines[0].size()==4);
            check(rectangle({{"width",0}},0).primitives.empty());
            const auto mask=rectangle({{"width",2000},{"height",108.5f}},0);
            check(mask.primitives.size()==1 && mask.primitives[0].vertices==
                  std::vector<std::array<float,3>>{{1000,-54.25f,0},{1000,54.25f,0},{-1000,-54.25f,0},{-1000,54.25f,0}});
            check(rectangle({{"width",-5},{"bevel",10}},0).outlines==
                  rectangle({{"width",20},{"bevel",10}},0).outlines);
            check(rectangle({{"height",-5}},0).primitives.empty());
            const auto white=rectangle({{"use_vertexcolors",1}},0);
            check(white.primitives[0].colors[0]==std::array<std::uint8_t,4>{255,255,255,255});
            // Shipped ranges (bevel 0..500) and the absent host clamp: a bevel of 60 widens the rectangle to 120.
            const auto wide=rectangle({{"bevel",60}},0);
            check(!wide.primitives.empty() && std::abs(wide.outlines[0].front()[1]-60)<1e-4);
            check(rectangle({{"Tesselation",8}},1).primitives.size()==4 && rectangle({{"Tesselation",200}},0).primitives.size()==200);
            // pointColor 100014C0 adds the truncated delta: lower-left 0 -> lower-right 255 at u 0.5
            // is 0 + int(127.5) = 127, upper-left 255 -> upper-right 0 is 255 + int(-127.5) = 128.
            const auto falling=rectangle({{"use_vertexcolors",1},{"Tesselation",2}},0,
                {{"upperleft",0xff0000ffu},{"upperright",0xff000000u},{"lowerleft",0xff0000ffu},{"lowerright",0xff000000u}});
            check(falling.primitives[0].colors[2]==std::array<std::uint8_t,4>{128,0,0,255});
            const auto gradient=rectangle({{"use_vertexcolors",1},{"Tesselation",2}},0,
                {{"upperleft",0xffffffff},{"upperright",0xff000000},{"lowerleft",0xff000000},{"lowerright",0xffffffff}});
            check(gradient.primitives[0].colors[3]==std::array<std::uint8_t,4>{127,127,127,255});
        }
        {
            using videlicet::geometry::circle;
            const auto mesh=circle({},0);const auto& fan=mesh.primitives[0];
            check(fan.mode==6 && fan.vertices.size()==82 && mesh.outlines[0].size()==80);
            check(fan.vertices[0]==std::array<float,3>{0,0,0} && fan.vertices[1]==std::array<float,3>{50,0,0});
            check(fan.texcoords.size()==82 && fan.texcoords[0]==std::array<std::int16_t,2>{16383,16383});
            check(fan.texcoords[1]==std::array<std::int16_t,2>{32767,16383});
            check(circle({},5).primitives[0].vertices.size()==17);
            check(circle({{"corners",3}},5).primitives[0].vertices.size()==5);
            // 1000102E truncates (double)corners / div: 80 / 1.6f is 49.99999 (float division rounds to 50).
            check(circle({},1).primitives[0].vertices.size()==51 && circle({},1).outlines[0].size()==49);
            // The 3..300 range is a GUI hint: the host stores values unclamped.
            check(circle({{"corners",400}},0).outlines[0].size()==400 && circle({{"corners",1}},0).outlines[0].size()==3);
        }
        {
            using videlicet::geometry::ring;
            auto mesh=ring({},0);
            check(mesh.primitives.size()==1 && mesh.primitives[0].mode==5 && mesh.primitives[0].vertices.size()==302);
            check(mesh.outlines.size()==2 && mesh.outlines[0].size()==150 && mesh.outlines[1].size()==150);
            check(ring({},5).primitives[0].vertices.size()==58);
            mesh=ring({{"Angle",90},{"corners",10}},0);
            check(mesh.primitives[0].vertices.size()==8 && mesh.outlines.size()==1 && mesh.outlines[0].size()==8);
            mesh=ring({{"InnerRadius",-1}},0);
            check(mesh.primitives[0].mode==6 && mesh.primitives[0].vertices.size()==151 && mesh.outlines.size()==1);
            mesh=ring({{"InnerRadius",0},{"Angle",90}},0);
            check(mesh.primitives[0].vertices.front()==std::array<float,3>{0,0,0});
            check(ring({{"Angle",0}},0).primitives.empty());
            check(ring({{"OuterRadius",0}},0).primitives.empty());
            const auto rotated=ring({{"Rotation",720}},0);
            check(rotated.primitives[0].vertices==ring({{"Rotation",0}},0).primitives[0].vertices);
            check(ring({{"corners",80}},1).primitives[0].vertices.size()==2*50);
            check(ring({{"OuterRadius",20000},{"corners",2000}},0).primitives[0].vertices.size()==4002);
        }
        {
            using namespace videlicet::geometry;
            const auto contour=extrusion_contour({{0,0},{10,0},{10,10},{0,10}},0.134f);
            const auto sides=extrusion_side_faces(contour,{{{0,0,0},0},{{0,0,-1},0},{{0,0,-2},0}});
            const auto normals=extrusion_shade(sides,0.134f);
            check(normals.size()==2 && normals[0].size()==16);
            check(normals[0][0]==std::array<float,3>{0,-1,0});
            check(normals[0][2]==std::array<float,3>{0,-1,0});
            check(normals[0][4]==std::array<float,3>{1,0,0});
            check(normals[0][1]==normals[1][0]);
            for(const auto& strip:normals) for(auto n:strip)
                check(std::abs(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]-1)<1e-6);
            const auto bevel=extrusion_side_faces(contour,{{{0,0,0},0},{{0,0,-1},0.2f},{{0,0,-2},0}});
            const auto hard=extrusion_shade(bevel,0.01f),smooth=extrusion_shade(bevel,1.0f);
            check(hard[0][1]!=hard[1][0]);
            for(unsigned k=0;k<3;++k) check(std::abs(smooth[0][1][k]-smooth[1][0][k])<1e-6);
            auto invalid=sides;invalid[1].vertices.pop_back();bool rejected=false;
            try {(void)extrusion_shade(invalid,0.134f);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
        }
        {
            using namespace videlicet::geometry;
            check(extrusion_normal({0,0,0},{1,0,0},{0,1,0})==std::array<float,3>{0,0,1});
            check(extrusion_normal({0,1,0},{1,0,0},{0,0,0})==std::array<float,3>{0,0,-1});
            check(extrusion_normal({0,0,0},{1,0,0},{2,0,0})==std::array<float,3>{0,0,0});
            check(std::abs(extrusion_corner_measure({0,0,0},{1,0,0},{0,1,0})-1)<1e-6);
            check(extrusion_corner_measure({0,0,0},{1,0,0},{-1,0,0})==0);
            check(extrusion_corner_measure({0,0,0},{1,0,0},{2,0,0})==2);
            check(std::isnan(extrusion_corner_measure({0,0,0},{0,0,0},{1,0,0})));
        }
        {
            using namespace videlicet::geometry;
            const std::vector<ExtrusionPathPoint> path{{{3,4,5},7},{{6,7,-8},9}};
            PolygonPrimitive strip{5,{{0,0,0},{1,0,0},{0,1,0},{1,1,0}}};
            const auto caps=extrusion_caps({strip},path);
            check(caps.size()==2 && caps[0].normal==std::array<float,3>{0,0,1} && caps[1].normal==std::array<float,3>{0,0,-1});
            check(caps[0].primitive.vertices[0]==std::array<float,3>{3,4,5});
            check(caps[1].primitive.vertices.size()==5 && caps[1].primitive.vertices[0]==caps[1].primitive.vertices[1]);
            check(caps[1].primitive.vertices[2]==std::array<float,3>{7,7,-8});
            auto fan=strip;fan.mode=6;
            const auto fan_caps=extrusion_caps({fan},path,false,true);
            check(fan_caps.size()==1 && fan_caps[0].primitive.vertices.size()==4 && fan_caps[0].primitive.vertices[1]==std::array<float,3>{7,8,-8});
            auto triangles=strip;triangles.mode=4;triangles.vertices.resize(3);
            const auto triangle_caps=extrusion_caps({triangles},path,false,true);
            check(triangle_caps[0].primitive.vertices[0]==std::array<float,3>{6,8,-8});
            check(extrusion_caps({strip},path,false,false).empty());
            check(extrusion_caps({strip},path,true,false).size()==1);
            strip.texcoords={{1,2},{3,4},{5,6},{7,8}};
            const auto textured=extrusion_caps({strip},path);
            check(textured[0].primitive.texcoords==strip.texcoords);
            check(textured[1].primitive.texcoords==std::vector<std::array<std::int16_t,2>>(5,{0,0}));
            for(unsigned mode:{4u,6u}) {
                auto face=strip;face.mode=mode;
                const auto back=extrusion_caps({face},path,false,true);
                check(back[0].primitive.texcoords==std::vector<std::array<std::int16_t,2>>(4,{0,0}));
            }
            strip.colors={{1,2,3,4},{5,6,7,8},{9,10,11,12},{13,14,15,16}};
            const auto colored=extrusion_caps({strip},path,true,false);
            check(colored[0].primitive.colors==strip.colors && colored[0].primitive.texcoords==strip.texcoords);
            bool rejected=false;
            try {(void)extrusion_caps({strip},path,false,true);}catch(const std::invalid_argument&) {rejected=true;}
            check(rejected);
            strip.colors.pop_back();rejected=false;
            try {(void)extrusion_caps({strip},path,true,false);}catch(const std::invalid_argument&) {rejected=true;}
            check(rejected);
        }
        {
            using namespace videlicet;
            scene::Container::Extrusion::Path p;
            auto sampled=geometry::extrusion_sample_path(p);
            check(sampled.size()==2 && sampled.back()==std::array<float,3>{0,0,-10});
            p.closed=true;
            check(geometry::extrusion_sample_path(p).size()==2);
            p.points.emplace_back();p.points.back().position={5,0,-10};
            check(geometry::extrusion_sample_path(p).size()==4);
            p.points.push_back(p.points.front());
            check(geometry::extrusion_sample_path(p).size()==4);
            p.interpolate=true;bool rejected=false;
            try {(void)geometry::extrusion_sample_path(p);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
            p.points.resize(1);
            check(geometry::extrusion_sample_path(p).size()==1);
        }
        {
            using namespace videlicet::geometry;
            const std::vector<std::array<float,3>> samples{{0,0,0},{0,0,-2}};
            const auto path=extrusion_profile_path(samples,{{0,0},{0.5f,0.57735027f},{1,0}});
            check(path.size()==3 && path[1].position==std::array<float,3>{0,0,-1} && path[1].bevel==0.57735027f && path.back().bevel==0);
            const auto bent=extrusion_profile_path({{0,0,0},{3,0,0},{3,4,0}},{{0,0},{0.5f,1},{1,0}});
            check(bent.size()==4 && bent[2].position==std::array<float,3>{3,0.5f,0});
            check(std::abs(bent[1].bevel-6.0f/7)<1e-6);
            const auto coincident=extrusion_profile_path(samples,{{0,0},{0.5f,1},{0.5f,1},{1,0}});
            check(coincident.size()==4 && coincident[1].position==coincident[2].position);
            const auto endpoint=extrusion_profile_path({{0,0,0},{0,0,-1},{0,0,-2}},{{0,0},{0.5f,1},{1,0}});
            check(endpoint.size()==3 && endpoint[1].bevel==1);
            const auto plain=extrusion_profile_path(samples,{});
            check(plain.size()==2 && plain.back().bevel==0);
            bool rejected=false;
            try {(void)extrusion_profile_path({{0,0,0},{0,0,0}},{{0,0},{1,0}});}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
        }
        {
            using namespace videlicet::geometry;
            std::vector<std::array<float,2>> square{{0,0},{10,0},{10,10},{0,10}};
            auto contour=extrusion_contour(square,0.134f);
            check(contour.size()==5 && !contour.front().corner && contour.back().corner);
            for(const auto& p:contour) check(std::abs(p.bevel_scale-std::sqrt(2.0f))<1e-6);
            check(contour[1].normal==std::array<float,2>{0,1});
            const auto sides=extrusion_side_faces(contour,{{{0,0,0},0},{{0,0,-1},1},{{0,0,-2},0}});
            check(sides.size()==2 && sides[0].mode==5 && sides[0].vertices.size()==16);
            check(sides[0].vertices[0]==std::array<float,3>{0,0,0});
            check(std::abs(sides[0].vertices[1][0]+1)<1e-6 && std::abs(sides[0].vertices[1][1]+1)<1e-6 && sides[0].vertices[1][2]==-1);
            check(sides[0].vertices[2]==sides[0].vertices[4] && sides[0].vertices[3]==sides[0].vertices[5]);
            check(sides[1].vertices.front()==sides[0].vertices[1]);
            const auto translated=extrusion_side_faces(contour,{{{5,7,0},0},{{5,7,-2},0}});
            check(translated[0].vertices[0]==std::array<float,3>{5,7,0} && translated[0].vertices[1]==std::array<float,3>{5,7,-2});
            square.push_back(square.front());
            check(extrusion_contour(square,0.134f).size()==5);
            std::reverse(square.begin(),square.end());
            for(const auto& p:extrusion_contour(square,0.134f)) check(p.bevel_scale<0);
            const auto line=extrusion_contour({{0,0},{5,0},{10,0},{10,10},{0,10}},0.134f);
            check(line[1].bevel_scale==0 && !line[1].corner);
            const auto sharp=extrusion_contour({{0,0},{100,0},{0.01f,0.01f}},0.134f);
            check(sharp[1].bevel_scale==2);
            const auto duplicate=extrusion_contour({{0,0},{10,0},{10,0},{10,10},{0,10}},0.134f);
            check(duplicate[1].bevel_scale==0 && duplicate[2].bevel_scale==0 && !duplicate[1].corner);
            const auto carried=extrusion_side_faces(line,{{{0,0,0},1},{{0,0,-2},1}});
            check(std::abs(carried[0].vertices[2][0]-4)<1e-6 && std::abs(carried[0].vertices[2][1]+1)<1e-6);
            const auto wrap=extrusion_contour({{5,0},{10,0},{10,10},{0,10},{0,0}},0.134f);
            const auto wrapped=extrusion_side_faces(wrap,{{{0,0,0},1},{{0,0,-2},0}});
            check(std::abs(wrapped[0].vertices[0][0]-4)<1e-6 && std::abs(wrapped[0].vertices[0][1]+1)<1e-6);
        }
        {
            using namespace videlicet;
            scene::Container::Extrusion e;
            check(geometry::extrusion_bevel_profile(e).empty());
            e.simple.points[1].position.z=-2;e.bevel_size=41.9f;
            auto profile=geometry::extrusion_bevel_profile(e);
            check(profile.size()==3 && profile[0].position==0 && profile[0].offset==0 &&
                  profile[1].position==0.5f && std::abs(profile[1].offset-0.57735027f)<1e-7 &&
                  profile[2].position==1 && profile[2].offset==0);
            e.backface=false;profile=geometry::extrusion_bevel_profile(e);
            check(profile.size()==2 && profile.back().position==1 && profile.back().offset>0);
            e.backface=true;e.bevel_back=false;e.bevel_type=1;e.bevel_size=1;
            profile=geometry::extrusion_bevel_profile(e);
            check(profile.size()==4 && profile[1].position==0.5f && profile[2].position==0.5f);
            e.bevel_size=0.25f;e.backface=false;profile=geometry::extrusion_bevel_profile(e);
            check(profile.size()==3 && profile[1].position==0.125f && profile[2].position==1 && profile[2].offset==0.25f);
            e.backface=true;e.bevel_type=2;e.bevel_size=100;
            profile=geometry::extrusion_bevel_profile(e);
            check(profile.size()==3 && std::abs(profile[1].offset-1.7320508f)<1e-6);
            for(unsigned type=3;type<=8;++type) {
                e.bevel_type=type;e.simple.points[1].position.z=-10;e.bevel_size=2;
                e.backface=true;e.bevel_closeness=2;
                profile=geometry::extrusion_bevel_profile(e);
                check(profile.size()>4 && profile.front().position==0 && profile.front().offset==0 &&
                      profile.back().position==1 && profile.back().offset==0);
                const float h=(type-3)%3==0?.06f:(type-3)%3==1?.1f:.2f;
                float x=(.8f+3*h)/8,y=(.8f-3*h)/8;
                if(type>=6) std::swap(x,y);
                // All recursive curves include t=.5. These values come from
                // the recovered cubic controls, not a circular approximation.
                check(std::any_of(profile.begin(),profile.end(),[&](auto p){return std::abs(p.position-x)<1e-6 && std::abs(p.offset-y*10)<1e-6;}));
                check(std::any_of(profile.begin(),profile.end(),[&](auto p){return std::abs(p.position-(1-x))<1e-6 && std::abs(p.offset-y*10)<1e-6;}));
                for(std::size_t i=1;i<profile.size();++i)
                    check(profile[i].position>=profile[i-1].position && profile[i].offset>=0 && profile[i].offset<=2.00001f);
                const auto fine_count=profile.size();e.bevel_closeness=20;
                check(geometry::extrusion_bevel_profile(e).size()<fine_count);
                e.bevel_closeness=0;check(!geometry::extrusion_bevel_profile(e).empty());
                e.bevel_closeness=1000;check(!geometry::extrusion_bevel_profile(e).empty());
                e.bevel_closeness=-2;const auto negative=geometry::extrusion_bevel_profile(e);
                e.bevel_closeness=2;const auto positive=geometry::extrusion_bevel_profile(e);
                check(negative.size()==positive.size());
                for(std::size_t i=0;i<positive.size();++i)
                    check(negative[i].position==positive[i].position && negative[i].offset==positive[i].offset);
                e.backface=false;profile=geometry::extrusion_bevel_profile(e);
                check(profile.back().position==1 && profile.back().offset==2 && profile[profile.size()-2].position==.2f);
                e.backface=true;e.bevel_size=100;profile=geometry::extrusion_bevel_profile(e);
                float peak=0;for(auto p:profile) peak=std::max(peak,p.offset);
                check(peak==5); // Curved types clamp to half the authored path length.
                const auto mesh=geometry::polygon_extrusion_mesh(geometry::rectangle({},0),e);
                check(mesh.size()>4);
                for(const auto& batch:mesh) for(const auto& p:batch.primitive.vertices)
                    for(float value:p) check(std::isfinite(value));
            }
            e.bevel_type=9;check(geometry::extrusion_bevel_profile(e).empty());
            e.bevel_type=3;e.bevel_closeness=std::numeric_limits<float>::infinity();bool rejected=false;
            try {(void)geometry::extrusion_bevel_profile(e);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
            e.bevel_type=0;e.simple.points[1].position={};rejected=false;
            try {(void)geometry::extrusion_bevel_profile(e);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
        }
        {
            using namespace videlicet;
            scene::Container::Polygon::Spline s;s.style=0x80;
            for(auto xy:std::vector<std::array<float,2>>{{0,0},{10,0},{10,10},{0,10}}) {
                scene::Container::Polygon::Point p;p.position=xy;s.points.push_back(p);
            }
            check(geometry::spline_can_close(s) && geometry::spline_ccw(s));
            const auto outer=geometry::spline_contour(s,0),hole=geometry::spline_contour(s,1);
            check(outer.size()==4 && outer.front()==s.points.front().position && hole.front()==s.points.back().position);
            s.points[0].state=0x4000;
            check(geometry::spline_contour(s,0).size()==5);
            s.points[0].state=0;s.points.resize(2);s.points[0].handles.resize(2);s.points[1].handles.resize(2);
            s.points[0].handles[1].position={0,10};s.points[1].handles[0].position={0,10};
            check(!geometry::spline_can_close(s));
            const auto curve=geometry::spline_contour(s,1);
            check(curve.size()>2 && curve.front()==s.points[0].position && curve.back()==s.points[1].position);
            bool midpoint=false;for(auto p:curve) if(p==std::array<float,2>{5,7.5f}) midpoint=true;
            check(midpoint);
            s.closeness=0;bool rejected=false;
            try {(void)geometry::spline_contour(s,0);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
        }
        {
            using namespace videlicet;
            using Polygon=scene::Container::Polygon;
            const auto box=[](float low,float high) {
                Polygon::Spline s;s.style=0x80;
                for(auto xy:std::vector<std::array<float,2>>{{low,low},{high,low},{high,high},{low,high}}) {
                    Polygon::Point p;p.position=xy;s.points.push_back(p);
                }
                return s;
            };
            Polygon polygon;polygon.splines={box(0,10),box(2,8),box(3,7),box(20,30),{}};
            const auto area=[](const geometry::PolygonMesh& mesh) {
                double total=0;
                const auto triangle=[&](auto a,auto b,auto c) {
                    check(a[2]==0 && b[2]==0 && c[2]==0);
                    total+=std::abs(double(b[0]-a[0])*(c[1]-a[1])-double(b[1]-a[1])*(c[0]-a[0]))*.5;
                };
                for(const auto& primitive:mesh.primitives) {
                    const auto& v=primitive.vertices;
                    check(primitive.mode==4 || primitive.mode==5 || primitive.mode==6);
                    if(primitive.mode==4) {
                        check(v.size()%3==0);
                        for(std::size_t i=0;i<v.size();i+=3) triangle(v[i],v[i+1],v[i+2]);
                    } else for(std::size_t i=2;i<v.size();++i)
                        triangle(v[primitive.mode==6?0:i-2],v[i-1],v[i]);
                }
                return total;
            };
            check(std::abs(area(geometry::polygon_mesh(polygon))-180)<1e-5);
            check(geometry::spline_priorities(polygon)==std::vector<unsigned>({0,1,2,0,0}));
            // Point-array conversion does not duplicate corners or normalize winding.
            polygon.splines[0].points[0].state=0x4000;
            std::reverse(polygon.splines[1].points.begin(),polygon.splines[1].points.end());
            check(geometry::spline_priorities(polygon)==std::vector<unsigned>({0,1,2,0,0}));
            Polygon::Spline probe;probe.points.resize(1);
            check(std::abs(area(geometry::polygon_mesh(polygon))-180)<1e-5);
            Polygon crossing;crossing.splines={box(0,10)};
            std::swap(crossing.splines[0].points[1],crossing.splines[0].points[2]);
            const auto crossed=geometry::polygon_mesh(crossing);
            check(std::abs(area(crossed)-50)<1e-5);
            bool intersection=false;
            for(const auto& primitive:crossed.primitives) for(auto v:primitive.vertices)
                if(v==std::array<float,3>{5,5,0}) intersection=true;
            check(intersection);
            Polygon concave;concave.splines.resize(1);
            for(auto xy:std::vector<std::array<float,2>>{{0,0},{4,0},{4,1},{1,1},{1,4},{0,4}}) {
                Polygon::Point point;point.position=xy;concave.splines[0].points.push_back(point);
            }
            check(std::abs(area(geometry::polygon_mesh(concave))-7)<1e-5);
            check(geometry::polygon_mesh(Polygon{}).primitives.empty());
            concave.has_animation=true;bool rejected=false;
            try {(void)geometry::polygon_mesh(concave);}catch(const std::invalid_argument&){rejected=true;}
            check(rejected);
            polygon.splines={box(0,10),probe};
            for(auto xy:std::vector<std::array<float,2>>{{0,0},{0,5},{5,0},{5,5}}) {
                polygon.splines[1].points[0].position=xy;
                check(geometry::spline_priorities(polygon)[1]==1);
            }
            for(auto xy:std::vector<std::array<float,2>>{{10,0},{10,5},{5,10},{-1,5}}) {
                polygon.splines[1].points[0].position=xy;
                check(geometry::spline_priorities(polygon)[1]==0);
            }
            // Open two-anchor arch: containment includes calculated curve points,
            // and the ray test implicitly connects the final vertex to the first.
            auto& arch=polygon.splines[0];arch.points.resize(2);arch.style=0;
            arch.points[0].handles.resize(2);arch.points[1].handles.resize(1);
            arch.points[0].handles[1].position={0,10};arch.points[1].handles[0].position={0,10};
            polygon.splines[1].points[0].position={5,5};
            check(geometry::spline_priorities(polygon)[1]==1);
            polygon.splines[1].points[0].position={5,8};
            check(geometry::spline_priorities(polygon)[1]==0);
        }
        {
            std::array<float,16> matrix{1,0,0,0,0,1,0,0,0,0,1,0,0,0,10,1};
            using videlicet::geometry::resolve_detail;
            check(resolve_detail(999,0,1,matrix,1279,0)==4); // strict >100
            matrix[14]=11;
            check(resolve_detail(999,0,1,matrix,1279,0)==5);
            check(resolve_detail(999,0,1,matrix,1280,0)==4);
            check(resolve_detail(999,0,1,matrix,1280,25)==2);
            matrix[14]=5;
            check(resolve_detail(999,0,1,matrix,720,0)==3); // strict >25
            check(resolve_detail(999,0,1,matrix,720,25)==0);
            check(resolve_detail(999,100,1,matrix,720,0)==0);
            check(resolve_detail(3,0,0,matrix,720,0,2)==2);
            check(resolve_detail(3,0,1,matrix,720,0)==3);
            matrix[0]=10;
            check(resolve_detail(999,0,1,matrix,720,0)==0);
        }
        if(argc==2) {
            auto file=videlicet::peak::load(std::filesystem::path(argv[1]));
            auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
            std::cout<<std::setprecision(17);
            for(std::size_t i=0;i<scene.containers.size();++i) {
                const auto& c=scene.containers[i];
                if(c.plugin_names!=std::vector<std::string>{"Noggi"}) continue;
                auto mesh=videlicet::geometry::noggi(c.geometry_parameters);
                check(mesh.strip?mesh.texcoords.empty():mesh.texcoords.size()==mesh.vertices.size());
                if(!mesh.vertices.empty()) {
                    check(!mesh.outlines.empty());
                    const auto count=mesh.strip?mesh.vertices.size()/2-1:mesh.vertices.size()-2;
                    for(const auto& contour:mesh.outlines) {
                        check(contour.size()==count);
                        for(const auto& point:contour) check(std::isfinite(point[0]) && std::isfinite(point[1]));
                    }
                }
                std::cout<<"mesh "<<i<<' '<<mesh.strip<<' '<<mesh.vertices.size()<<'\n';
                for(auto v:mesh.vertices) {
                    check(std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.u) && std::isfinite(v.v));
                    std::cout<<v.x<<' '<<v.y<<' '<<v.u<<' '<<v.v<<'\n';
                }
            }
            return 0;
        }
        std::map<std::string,float> p{{"width",100},{"height",60},{"stretch",0},
            {"bevel_0",0},{"bevel_1",0},{"bevel_2",0},{"bevel_3",0}};
        auto m=videlicet::geometry::noggi(p);
        check(!m.strip && m.vertices.size()==6 && m.vertices[1].x==50 && m.vertices[1].y==30);
        check(m.texcoords.size()==6 && m.texcoords[0]==std::array<std::int16_t,2>{16383,16383});
        check(m.texcoords[1]==std::array<std::int16_t,2>{32767,32767});
        check(m.outlines==std::vector<std::vector<std::array<float,2>>>{{{50,30},{-50,30},{-50,-30},{50,-30}}});
        p["geomType"]=1;p["outlineWidth"]=2;
        m=videlicet::geometry::noggi(p);
        check(m.strip && m.vertices.size()==10 && m.vertices[1].x==52 && m.vertices[1].y==32);
        check(m.texcoords.empty()); // outline leaves current SDK coordinates alone
        check(m.outlines==std::vector<std::vector<std::array<float,2>>>{{{52,32},{-52,32},{-52,-32},{52,-32}}});
        for(int direction=1;direction<=2;++direction) {
            auto directed=p;directed["innerOutline"]=float(direction);
            const auto shape=videlicet::geometry::noggi(directed);
            check(shape.outlines.size()==2 && shape.outlines[0]==m.outlines[0]);
            for(std::size_t i=0;i<4;++i) {
                const auto& v=m.vertices[2*(direction==1?3-i:i)];
                check(shape.outlines[1][i]==std::array<float,2>{float(v.x),float(v.y)});
            }
            double area=0;const auto& loop=shape.outlines[1];
            for(std::size_t i=0;i<loop.size();++i) {
                const auto a=loop[i],b=loop[(i+1)%loop.size()];area+=a[0]*b[1]-a[1]*b[0];
            }
            check(direction==1?area<0:area>0);
        }
        {
            auto outline=p;outline["stretch"]=100;
            const auto sheared=videlicet::geometry::noggi(outline);
            check(sheared.vertices[0].x==80 && sheared.vertices[0].y==30);
            check(sheared.vertices[1].x==double(84.82843f) && sheared.vertices[1].y==32);
            for(const auto& v:sheared.vertices)
                check(v.x==double(float(v.x)) && v.y==double(float(v.y)));
            outline["outlineWidth"]=0;
            const auto zero=videlicet::geometry::noggi(outline);
            for(std::size_t i=0;i<zero.vertices.size();i+=2)
                check(zero.vertices[i].x==zero.vertices[i+1].x && zero.vertices[i].y==zero.vertices[i+1].y);
        }
        p["geomType"]=0;p["doCrop"]=1;p["crop_left"]=-20;p["crop_right"]=20;
        p["crop_bottom"]=-10;p["crop_top"]=10;
        m=videlicet::geometry::noggi(p);
        for(auto v:m.vertices) check(std::abs(v.x)<=20 && std::abs(v.y)<=10);
        {
            auto crop=p;
            crop["stretch"]=100;
            crop["crop_right"]=1000;crop["crop_bottom"]=-1000;crop["crop_top"]=1000;
            crop["crop_left"]=20;
            const auto triangle=videlicet::geometry::noggi(crop);
            check(triangle.vertices.size()==5); // center, three points, closure
            check(triangle.outlines==std::vector<std::vector<std::array<float,2>>>{{{80,30},{20,30},{20,-30}}});
            check(triangle.vertices[1].x==80 && triangle.vertices[1].y==30);
            check(triangle.vertices[2].x==20 && triangle.vertices[2].y==30);
            check(triangle.vertices[3].x==20 && triangle.vertices[3].y==-30);
            check(triangle.vertices[2].u==double(0.4f) && triangle.vertices[2].v==1);
            crop["crop_left"]=-1000;crop["crop_right"]=-20;
            const auto opposite=videlicet::geometry::noggi(crop);
            check(opposite.vertices.size()==5);
            check(opposite.vertices[1].x==-20 && opposite.vertices[1].y==30);
            check(opposite.vertices[2].x==-80 && opposite.vertices[2].y==-30);
            check(opposite.vertices[3].x==-20 && opposite.vertices[3].y==-30);
            // Strictly crossing each of the four planes creates stored-float
            // intersections/UVs; uncut endpoints retain their authored values.
            constexpr std::array<const char*,4> planes{"crop_left","crop_right","crop_bottom","crop_top"};
            for(unsigned plane=0;plane<4;++plane) {
                for(unsigned j=0;j<4;++j) crop[planes[j]]=j%2?1000:-1000;
                crop[planes[plane]]=0.1234567f;
                const auto clipped=videlicet::geometry::noggi(crop);
                unsigned hits=0;
                for(std::size_t i=1;i+1<clipped.vertices.size();++i) {
                    const auto v=clipped.vertices[i];
                    if((plane<2?v.x:v.y)!=double(crop[planes[plane]])) continue;
                    ++hits;
                    check(v.x==double(float(v.x)) && v.y==double(float(v.y)));
                    const double unsheared=float(static_cast<long double>(v.x)-v.y);
                    check(v.u==double(float(static_cast<long double>(unsheared)/100+0.5L)));
                    check(v.v==double(float(static_cast<long double>(v.y)/60+0.5L)));
                }
                check(hits==2);
            }
        }
        p["crop_left"]=200;
        check(videlicet::geometry::noggi(p).vertices.empty());
        p["doCrop"]=0;p["hAlignment"]=0;p["vAlignment"]=0;p["stretch"]=20;
        m=videlicet::geometry::noggi(p);
        check(std::abs(m.vertices[0].x-56)<1e-8 && m.vertices[0].y==30);
        {
            // Constructor's m_stretch and alignment offsets are float stores,
            // not persistent doubles. Symmetric, unbeveled fan has center 0.
            auto aligned=p;
            aligned["width"]=123.456f;aligned["height"]=78.901f;
            aligned["stretch"]=33.333f;
            for(int horizontal=0;horizontal<3;++horizontal)
                for(int vertical=0;vertical<3;++vertical) {
                    aligned["hAlignment"]=float(horizontal);aligned["vAlignment"]=float(vertical);
                    const auto shape=videlicet::geometry::noggi(aligned);
                    const double half_width=double(aligned["width"])*0.5;
                    const double half_height=double(aligned["height"])*0.5;
                    double x=horizontal==0?half_width:horizontal==2?-half_width:0;
                    const double stretch=float(double(aligned["stretch"])/100.0);
                    if(vertical==0) x=float(x+half_height*stretch);
                    if(vertical==2) x=float(x-half_height*stretch);
                    check(shape.vertices.front().x==x);
                    check(shape.vertices.front().y==(vertical==0?half_height:vertical==2?-half_height:0));
                }
            // Two float bevels sum in the wide register, then width is rounded
            // at the conditional store. The centered fan exposes that width
            // through its alignment translation without depending on trig.
            aligned["width"]=1;aligned["height"]=100;
            aligned["bevel_0"]=aligned["bevel_2"]=0.1f;
            aligned["bevel_1"]=aligned["bevel_3"]=10.0f;
            aligned["stretch"]=0;aligned["vAlignment"]=1;
            aligned["hAlignment"]=1;
            const auto centered=videlicet::geometry::noggi(aligned);
            aligned["hAlignment"]=0;
            const auto shifted=videlicet::geometry::noggi(aligned);
            const double offset=double(float(double(0.1f)+10.0))*0.5;
            check(shifted.vertices.size()==centered.vertices.size());
            for(std::size_t i=0;i<centered.vertices.size();++i)
                check(shifted.vertices[i].x==double(float(centered.vertices[i].x+offset)));
        }
        auto round=p;
        round["width"]=round["height"]=20;
        round["geomType"]=1;round["stretch"]=0;
        for(const auto* name:{"bevel_0","bevel_1","bevel_2","bevel_3"}) round[name]=10;
        const auto near_closed=videlicet::geometry::noggi(round);
        check(near_closed.strip && near_closed.vertices.size()==90); // 44 unique path points + closing pair
        for(auto v:near_closed.vertices) check(std::isfinite(v.x) && std::isfinite(v.y));
        round["noEdgePoints"]=0;
        const auto four_corner=videlicet::geometry::noggi(round);
        check(four_corner.strip && four_corner.vertices.size()==10);
        for(std::size_t i=0;i<8;i+=2) {
            const auto& point=four_corner.vertices[i];
            for(std::size_t j=i+2;j<8;j+=2)
                check(std::hypot(point.x-four_corner.vertices[j].x,point.y-four_corner.vertices[j].y)>=0.001);
        }
        round["geomType"]=0;
        const auto four_fan=videlicet::geometry::noggi(round);
        check(!four_fan.strip && four_fan.vertices.size()==6);
        check(four_fan.vertices[1].x==four_fan.vertices.back().x &&
              four_fan.vertices[1].y==four_fan.vertices.back().y);
        {
            auto precision=round;
            precision["hAlignment"]=precision["vAlignment"]=1;
            const auto shape=videlicet::geometry::noggi(precision);
            // Float angle/trig stores from 10002820: cardinal points are not
            // mathematical zero. These constants are not old Python outputs.
            check(shape.vertices[2].x==double(-4.371139e-7f) && shape.vertices[2].y==10);
            check(shape.vertices[3].x==-10 && shape.vertices[3].y==double(-8.742278e-7f));
            check(shape.vertices[4].x==double(1.1924881e-7f) && shape.vertices[4].y==-10);
            check(shape.vertices[2].u==double(std::nextafter(0.5f,0.0f)));
            precision["stretch"]=100;
            const auto sheared=videlicet::geometry::noggi(precision);
            check(sheared.vertices[2].x==10 && sheared.vertices[2].y==10);
            // Recovering U from sheared X-Y incorrectly produces exactly .5.
            check(sheared.vertices[2].u==shape.vertices[2].u);
            for(std::size_t i=1;i+1<sheared.vertices.size();++i) {
                const auto v=sheared.vertices[i];
                check(v.x==double(float(v.x)) && v.y==double(float(v.y)));
                check(v.u==double(float(v.u)) && v.v==double(float(v.v)));
            }
        }
        p["noEdgePoints"]=-1;
        bool rejected=false;
        try{(void)videlicet::geometry::noggi(p);}catch(const std::invalid_argument&){rejected=true;}
        check(rejected);
        std::cout<<"Noggi geometry tests passed\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

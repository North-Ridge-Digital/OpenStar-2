#include "videlicet/geometry.hpp"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace videlicet;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
void near(std::array<float,3> a,std::array<float,3> b) {
    for(unsigned k=0;k<3;++k) check(std::abs(a[k]-b[k])<.0001f,"Arrow coordinate mismatch");
}
int main(int argc,char** argv) {try {
    using geometry::arrow;
    const auto defaults=arrow({});
    check(defaults.primitives.size()==3 && defaults.outline_primitives[0].vertices.size()==10,"default Arrow topology");
    check(defaults.normal==std::array<std::int16_t,3>{0,0,32767},"Arrow normal");
    near(defaults.primitives[0].vertices[1],{25,-15,0});
    near(defaults.primitives[1].vertices[0],{25,5,0});
    near(defaults.primitives[2].vertices[1],{75,15,0});
    for(int s1:{0,1}) for(int s2:{0,1}) {
        const auto m=arrow({{"Style1",float(s1)},{"Style2",float(s2)}});
        check(m.primitives.size()==unsigned(s1+s2+1),"Arrow endpoint batches");
        check(m.outline_primitives[0].vertices.size()==unsigned(4+3*s1+3*s2),"Arrow outline endpoints");
        check(m.outlines[0].front()==m.outlines[0].back(),"Arrow extrusion closure");
        for(const auto& batch:m.primitives) {
            check(batch.mode==5 && batch.texcoords.empty() && batch.colors.empty(),"Arrow native attributes");
            for(std::size_t i=2;i<batch.vertices.size();++i) {
                const auto a=batch.vertices[i-2],b=batch.vertices[i-1],c=batch.vertices[i];
                const float area=((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))*(i%2?-1:1);
                check(area>0,"Arrow winding");
            }
        }
    }
    near(arrow({{"Point2X",10}}).primitives[1].vertices[0],{4.1f,5,0});
    const auto tilted=arrow({{"Point2X",60},{"Point2Z",80}});
    near(tilted.primitives[1].vertices[0],{15,3,20});
    near(tilted.primitives[1].vertices[2],{45,3,60});
    check(arrow({{"Point2X",0}}).primitives.empty(),"zero length Arrow");
    for(float size:{0.0f,-1.0f,std::numeric_limits<float>::min()})
        check(arrow({{"Style1",0},{"Style2",0},{"ArrowLength",size}}).primitives.empty(),"native flat-end head-length early return");
    check(!arrow({{"Width",0},{"ArrowWidth",-5}}).primitives.empty(),"Arrow UI hints treated as geometry limits");
    bool rejected=false;try {(void)arrow({{"Style1",2}});}catch(const std::invalid_argument&){rejected=true;}
    check(rejected,"unknown Arrow style silently approximated");
    scene::Container::Extrusion e;e.bevel_size=1;
    const auto ext=geometry::polygon_extrusion_mesh(defaults,e);
    check(ext.size()>defaults.primitives.size()*2,"Arrow extrusion lacks side walls");
    const auto tilted_ext=geometry::polygon_extrusion_mesh(tilted,e);
    near(tilted_ext.front().primitive.vertices[0],{0,0,0});
    for(const auto& batch:tilted_ext) for(const auto& p:batch.primitive.vertices)
        for(float v:p) check(std::isfinite(v),"nonfinite Arrow extrusion");
    std::cout<<"Arrow unit tests passed\n";
    if(argc==2) {
        unsigned count=0,scenes=0,extrusions=0;
        for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
            if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
            const auto file=peak::load(entry.path());const auto s=scene::read(file,peak::parse_tags(file.payload));
            bool used=false;
            for(std::size_t i=0;i<s.containers.size();++i) {
                const auto& c=s.containers[i];if(c.plugin_names!=std::vector<std::string>{"Arrow"}) continue;
                ++count;used=true;const auto mesh=arrow(c.geometry_parameters);
                check(!mesh.primitives.empty(),"empty corpus Arrow");
                if(c.extrusion_active && c.has_extrusion) {++extrusions;check(c.extrusion.has_value(),"missing Arrow extrusion");(void)geometry::polygon_extrusion_mesh(mesh,*c.extrusion);}
                std::cout<<entry.path().generic_string()<<'\t'<<i<<'\t'<<c.name<<"\tPASS";
                for(const auto& [name,value]:c.geometry_parameters) std::cout<<'\t'<<name<<'='<<value;
                std::cout<<'\n';
            }
            scenes+=used;
        }
        std::cout<<"Arrow containers="<<count<<" scenes="<<scenes<<" extrusions="<<extrusions<<'\n';
        check(count>0,"no corpus Arrows");
    }
}catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}}

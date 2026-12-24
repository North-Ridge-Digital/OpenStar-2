#include "videlicet/data_graph_point.hpp"
#include "videlicet/data_in_range.hpp"
#include "videlicet/data_material.hpp"
#include "videlicet/data_math_object.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/runtime.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace videlicet::datapool;
namespace {
int line_failed=0;
void check(bool ok,int line) {if(!ok) {line_failed=line;throw std::runtime_error("assertion failed");}}
#define CHECK(x) check((x),__LINE__)
bool near(float a,float b) {return std::abs(a-b)<1e-6f;}
using Plugin=videlicet::scene::FunctionPlugin;
Plugin plugin(std::string name,std::size_t container,std::vector<videlicet::scene::PluginParameter> parameters) {
    Plugin p;p.name=std::move(name);p.container=container;p.parameters=std::move(parameters);return p;
}
}
int main() {try {
    using videlicet::runtime::Instance;
    {
        // Material::read 10001410 via DataMaterialTable::read 10001790.
        MaterialTable table;
        read_material_table("0  0 ff ff ff 680000ff 100 0.0510204\n7 1 ffffffff 80808080 0 ff0000ff 50 0.5\n",table);
        CHECK(!table[0].enlighted && table[0].emission==0x680000ffu && table[0].alpha==100);
        CHECK(table[7].enlighted && table[7].ambient==0xffffffffu && table[7].diffuse==0x80808080u && near(table[7].shininess,0.5f));
        CHECK(table[1].enlighted && table[1].diffuse==0xffffffffu && table[1].alpha==1); // Material::Material defaults
        bool bad=false;try {read_material_table("300 1 0 0 0 0 1 1",table);} catch(const std::invalid_argument&) {bad=true;}
        CHECK(bad);
    }
    {
        Instance::MaterialValue m;m.color={0.5f,0.5f,0.5f,0.8f};m.lit=true;
        m.state.ambient={0.2f,0.2f,0.2f,1};m.state.diffuse={0.3f,0.3f,0.3f,1};m.state.emission={0,0,0,1};
        // EMISSION r g b: setColor writes red/green/blue; update_color then
        // makes color the per-channel max(diffuse, emission, ambient*0.2).
        auto e=apply_material_command(m,"EMISSION 255 128 0");
        CHECK(near(e.state.emission[0],1) && near(e.state.emission[1],128/255.0f) && near(e.state.emission[2],0));
        CHECK(near(e.color[0],1) && near(e.color[1],128/255.0f) && near(e.color[2],0.3f) && near(e.color[3],0.8f));
        // A short command keeps unwritten channels, quantized by get_long.
        auto partial=apply_material_command(m,"emission 64");
        CHECK(near(partial.state.emission[0],64/255.0f) && near(partial.state.emission[1],0));
        // COLOR re-derives ambient/diffuse/specular/emission (update_material).
        auto c=apply_material_command(m,"COLOR 255 0 0");
        CHECK(near(c.state.ambient[0],0.2f) && near(c.state.diffuse[0],0.8f) && near(c.state.emission[0],0) && near(c.color[3],0.8f));
        CHECK(near(apply_material_command(m,"ALPHA 50").color[3],0.5f));
        // Unknown or mixed-case keys stop processing; later tokens are ignored.
        CHECK(apply_material_command(m,"Emission 255 0 0").state.emission==m.state.emission);
        CHECK(apply_material_command(m,"XY EMISSION 255 0 0").state.emission==m.state.emission);
        // setVIZMaterial 10001000.
        MaterialEntry entry{false,0x000000ffu,0x33333333u,0x7f7f7fffu,0x680000ffu,100,0.5f};
        auto v=apply_material_entry(m,entry);
        CHECK(!v.lit && near(v.state.emission[0],0x68/255.0f) && near(v.state.shininess,64) && near(v.color[3],1));
        CHECK(near(v.color[0],0x68/255.0f) && near(v.color[1],0x33/255.0f));
    }
    {
        // Range::Range 10001100 / check_value 100011C0 and onParamChange(4).
        const auto ranges=parse_ranges("#A range description will be something like\n#     ( 0, 100 ) = BlaBla;\n"
                                       "#For more details\n[0,4] = low;(4,10] = mid;[10,20) = high;(1,2) = tail");
        CHECK(ranges.size()==3); // unterminated "tail" dropped; leading '#' segment skipped
        CHECK(*ranges[0].check(0)==" low" && *ranges[0].check(4)==" low");
        CHECK(!ranges[1].check(4) && *ranges[1].check(10)==" mid");
        CHECK(*ranges[2].check(10)==" high" && !ranges[2].check(20));
    }
    {
        // _getFloat 10001160: running off the end costs one zero parse.
        auto one=parse_graph_point("12");CHECK(one.count==2 && one.values[0]==12 && one.values[1]==0);
        auto empty=parse_graph_point("");CHECK(empty.count==1 && empty.values[0]==0);
        auto three=parse_graph_point(" 1\t2 3");CHECK(three.count==3 && three.values[2]==3);
    }
    {
        // DataMathObject::calculation 10001180.
        MathOperation sub{0,1,0,false,2};
        CHECK(calculate(sub,"10","2.5")=="7.50");
        sub.swap=true;CHECK(calculate(sub,"10","2.5")=="-7.50");
        CHECK(calculate({0,3,0,false,0},"5","0")=="0");
        CHECK(calculate({0,3,0,false,0},"125","60")=="2");
        CHECK(calculate({1,0,1,false,0},"125","60")=="5");
        CHECK(calculate({1,0,0,false,0},"125","0")=="0");
    }
    {
        // Session wiring: DataInRange -> result field -> DataMaterialIndex,
        // the Pollencast chain, with a scene DataMaterialTable.
        videlicet::scene::Scene s;s.containers.resize(2);s.containers[1].parent=0;
        s.containers[1].material_enabled=true;s.containers[1].color=std::array<float,4>{1,1,1,1};
        s.containers[1].material_state=videlicet::scene::Container::MaterialState{};
        Plugin table=plugin("DataMaterialTable",0,{{"LocalTable",1,true},{"AutoLoad",1,false},
            {"data",8,std::string("2 0 ff ff ff ff0000ff 100 0.2\n")}});table.container.reset();
        s.function_plugins={plugin("DataObject",0,{{"FieldName",8,std::string("day")},{"TypeStr",8,std::string("Day")}}),table,
            plugin("DataInRange",1,{{"FieldName",8,std::string("index")},{"result",8,std::string("style")},{"resScope",12,std::uint32_t(0)},
                                    {"ranges",8,std::string("[0,5] =2;")}}),
            plugin("DataMaterialIndex",1,{{"FieldName",8,std::string("style")}})};
        Instance instance(s);
        Schemas schemas;schemas.load("Day={string index;string style;};");
        LocalDataSession session(instance,schemas);
        CHECK(session.unsupported_plugins().empty());
        auto* object=dynamic_cast<Structure*>(session.scope(2).get_field("day"));
        (void)object;
        auto* index=dynamic_cast<Value*>(session.scope(2).get_field("index"));
        CHECK(index);
        index->set("3");
        const auto material=instance.material(1);
        CHECK(material && !material->lit && near(material->state.emission[0],1) && near(material->color[0],1));
    }
    std::cout<<"data plugin tests passed\n";
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"data plugin test failure line "<<line_failed<<": "<<e.what()<<"\n";return 1;
}}

// The SDK geometry plugins (Circle, Ring, Rectangle, Noggi) against the original plugin binaries (docs/GEOMETRY_ORACLE.md).
// The oracle file is the ev* call stream the unit's own Circle/Ring/Rectangle/Noggi.evp emit for each parameter set and LOD,
// recorded by tests/recon/geometry_oracle_viz.cpp (a 32-bit process named viz.exe that the .evp files bind their imports to).
// usage: geometry_oracle_tests <oracle file> [--verbose]   (exit 77 when the file is absent)
#include "videlicet/geometry.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace videlicet;
namespace {
float from_bits(const std::string& hex) {std::uint32_t u=std::uint32_t(std::stoul(hex,nullptr,16));float f;std::memcpy(&f,&u,4);return f;}
std::uint32_t to_bits(float f) {std::uint32_t u;std::memcpy(&u,&f,4);return u;}
struct OracleVertex {float x,y,z;bool has_tex=false;float u=0,v=0;bool has_color=false;std::uint32_t color=0;bool has_normal=false;std::array<float,3> normal{};};
struct Oracle {
    int geom_type=0;bool normals=false,tex=false,colors=false;
    std::vector<std::pair<int,std::vector<OracleVertex>>> meshes;  // evNewMesh type, vertices
    std::vector<std::vector<OracleVertex>> outlines;
};
struct Case {std::string plugin;std::map<std::string,float> parameters;std::map<std::string,std::uint32_t> colors;int lod=0;Oracle oracle;std::string line;};

std::vector<Case> read(const std::filesystem::path& path) {
    std::ifstream in(path);
    std::vector<Case> cases;
    std::string line;
    Case* current=nullptr;
    std::vector<OracleVertex>* target=nullptr;
    bool have_tex=false,have_color=false,have_normal=false;float u=0,v=0;std::uint32_t color=0;std::array<float,3> normal{};
    while(std::getline(in,line)) {
        if(line.rfind("CASE ",0)==0) {
            cases.emplace_back();current=&cases.back();current->line=line.substr(5);
            std::istringstream s(current->line);s>>current->plugin;
            std::string tok;
            while(s>>tok) {
                const bool is_color=tok[0]=='#';if(is_color) tok=tok.substr(1);
                const auto eq=tok.find('=');
                if(is_color) current->colors[tok.substr(0,eq)]=std::uint32_t(std::stoul(tok.substr(eq+1),nullptr,16));
                else current->parameters[tok.substr(0,eq)]=std::stof(tok.substr(eq+1));
            }
            target=nullptr;have_tex=have_color=have_normal=false;
        } else if(!current) continue;
        else if(line.rfind("LOD ",0)==0) current->lod=std::stoi(line.substr(4));
        else if(line[0]=='G') {std::istringstream s(line.substr(2));int n,t,c;s>>current->oracle.geom_type>>n>>t>>c;current->oracle.normals=n;current->oracle.tex=t;current->oracle.colors=c;}
        else if(line[0]=='M') {current->oracle.meshes.push_back({std::stoi(line.substr(2)),{}});target=&current->oracle.meshes.back().second;}
        else if(line[0]=='O') {current->oracle.outlines.emplace_back();target=&current->oracle.outlines.back();}
        else if(line[0]=='T') {std::istringstream s(line.substr(2));std::string a,b;s>>a>>b;u=from_bits(a);v=from_bits(b);have_tex=true;}
        else if(line[0]=='N') {std::istringstream s(line.substr(2));std::string a,b,c;s>>a>>b>>c;normal={from_bits(a),from_bits(b),from_bits(c)};have_normal=true;}
        else if(line[0]=='C') {color=std::uint32_t(std::stoul(line.substr(2),nullptr,16));have_color=true;}
        else if(line[0]=='V' && target) {
            std::istringstream s(line.substr(2));std::string a,b,c;s>>a>>b>>c;
            target->push_back({from_bits(a),from_bits(b),from_bits(c),have_tex,u,v,have_color,color,have_normal,normal});
        }
    }
    return cases;
}

struct Result {bool ok=true;std::string why;};
void fail(Result& r,const std::string& why) {if(r.ok) {r.ok=false;r.why=why;}}
bool same(float a,float b) {return to_bits(a)==to_bits(b);}
std::string f2s(float f) {char t[48];std::snprintf(t,sizeof t,"%.9g",double(f));return t;}

void compare_outlines(Result& r,const std::vector<std::vector<OracleVertex>>& expected,const std::vector<std::vector<std::array<float,2>>>& actual) {
    if(expected.size()!=actual.size()) {fail(r,"outline count "+std::to_string(actual.size())+" != "+std::to_string(expected.size()));return;}
    for(std::size_t o=0;o<expected.size();++o) {
        if(expected[o].size()!=actual[o].size()) {fail(r,"outline "+std::to_string(o)+" size "+std::to_string(actual[o].size())+" != "+std::to_string(expected[o].size()));return;}
        for(std::size_t i=0;i<expected[o].size();++i)
            if(!same(expected[o][i].x,actual[o][i][0]) || !same(expected[o][i].y,actual[o][i][1])) {
                fail(r,"outline "+std::to_string(o)+" vertex "+std::to_string(i)+" ("+f2s(actual[o][i][0])+","+f2s(actual[o][i][1])+") != ("+f2s(expected[o][i].x)+","+f2s(expected[o][i].y)+")");return;}
    }
}

Result compare_polygon(const Case& c,const geometry::PolygonMesh& mesh) {
    Result r;
    const auto& o=c.oracle;
    if(o.meshes.size()!=mesh.primitives.size()) {fail(r,"mesh count "+std::to_string(mesh.primitives.size())+" != "+std::to_string(o.meshes.size()));return r;}
    for(std::size_t m=0;m<o.meshes.size();++m) {
        const auto& [type,verts]=o.meshes[m];
        const auto& p=mesh.primitives[m];
        const unsigned mode=type==1?5u:type==2?6u:0u;
        if(p.mode!=mode) fail(r,"mesh "+std::to_string(m)+" mode "+std::to_string(p.mode)+" != "+std::to_string(mode));
        if(p.vertices.size()!=verts.size()) {fail(r,"mesh "+std::to_string(m)+" vertices "+std::to_string(p.vertices.size())+" != "+std::to_string(verts.size()));return r;}
        for(std::size_t i=0;i<verts.size();++i) {
            if(!same(p.vertices[i][0],verts[i].x) || !same(p.vertices[i][1],verts[i].y) || !same(p.vertices[i][2],verts[i].z))
                {fail(r,"mesh "+std::to_string(m)+" vertex "+std::to_string(i)+" ("+f2s(p.vertices[i][0])+","+f2s(p.vertices[i][1])+","+f2s(p.vertices[i][2])+") != ("+f2s(verts[i].x)+","+f2s(verts[i].y)+","+f2s(verts[i].z)+")");return r;}
            if(o.tex) {
                const std::array<std::int16_t,2> t{geometry::pack_texture_coordinate(verts[i].u),geometry::pack_texture_coordinate(verts[i].v)};
                if(i>=p.texcoords.size() || p.texcoords[i]!=t)
                    {fail(r,"mesh "+std::to_string(m)+" texcoord "+std::to_string(i)+(i<p.texcoords.size()?" ("+std::to_string(p.texcoords[i][0])+","+std::to_string(p.texcoords[i][1])+")":" missing")+" != ("+std::to_string(t[0])+","+std::to_string(t[1])+")");return r;}
            }
            if(o.colors && verts[i].has_color) {
                const auto w=verts[i].color;
                const std::array<std::uint8_t,4> col{std::uint8_t(w),std::uint8_t(w>>8),std::uint8_t(w>>16),std::uint8_t(w>>24)};
                if(i>=p.colors.size() || p.colors[i]!=col) {
                    char t[96];
                    if(i<p.colors.size()) std::snprintf(t,sizeof t," %02x%02x%02x%02x != %02x%02x%02x%02x",p.colors[i][0],p.colors[i][1],p.colors[i][2],p.colors[i][3],col[0],col[1],col[2],col[3]);
                    else std::snprintf(t,sizeof t," missing");
                    fail(r,"mesh "+std::to_string(m)+" color "+std::to_string(i)+t);return r;
                }
            }
        }
    }
    compare_outlines(r,o.outlines,mesh.outlines);
    return r;
}

// GEOM_PLUGIN::evNormal 49DFD0 (viz.exe): each component is stored as (int)(x * 32767.0), the product in double.
std::array<std::int16_t,3> viz_normal(const std::array<float,3>& n) {
    return {std::int16_t(int(double(n[0])*32767.0)),std::int16_t(int(double(n[1])*32767.0)),std::int16_t(int(double(n[2])*32767.0))};
}
Result compare_shaded(const Case& c,const std::vector<geometry::ShadedPolygonPrimitive>& shaded) {
    geometry::PolygonMesh mesh;
    for(const auto& s:shaded) mesh.primitives.push_back(s.primitive);
    Result r=compare_polygon(c,mesh);
    if(!r.ok || !c.oracle.normals) return r;
    for(std::size_t m=0;m<shaded.size();++m) {
        const auto& verts=c.oracle.meshes[m].second;
        for(std::size_t i=0;i<verts.size();++i) {
            const auto n=viz_normal(verts[i].normal);
            if(i>=shaded[m].normals.size() || shaded[m].normals[i]!=n) {
                fail(r,"mesh "+std::to_string(m)+" normal "+std::to_string(i)+(i<shaded[m].normals.size()?" ("+std::to_string(shaded[m].normals[i][0])+","+
                    std::to_string(shaded[m].normals[i][1])+","+std::to_string(shaded[m].normals[i][2])+")":" missing")+" != ("+
                    std::to_string(n[0])+","+std::to_string(n[1])+","+std::to_string(n[2])+")");
                return r;
            }
        }
    }
    return r;
}

Result compare_noggi(const Case& c,const geometry::Mesh& mesh) {
    Result r;
    const auto& o=c.oracle;
    const std::size_t meshes=mesh.vertices.empty()?0:1;
    if(o.meshes.size()!=meshes) {fail(r,"mesh count "+std::to_string(meshes)+" != "+std::to_string(o.meshes.size()));return r;}
    if(meshes) {
        const auto& [type,verts]=o.meshes[0];
        if((type==1)!=mesh.strip) fail(r,"strip flag");
        if(verts.size()!=mesh.vertices.size()) {fail(r,"vertices "+std::to_string(mesh.vertices.size())+" != "+std::to_string(verts.size()));return r;}
        for(std::size_t i=0;i<verts.size();++i) {
            if(!same(float(mesh.vertices[i].x),verts[i].x) || !same(float(mesh.vertices[i].y),verts[i].y) || verts[i].z!=0)
                {fail(r,"vertex "+std::to_string(i)+" ("+f2s(float(mesh.vertices[i].x))+","+f2s(float(mesh.vertices[i].y))+") != ("+f2s(verts[i].x)+","+f2s(verts[i].y)+")");return r;}
            if(verts[i].has_tex) {
                const std::array<std::int16_t,2> t{geometry::pack_texture_coordinate(verts[i].u),geometry::pack_texture_coordinate(verts[i].v)};
                if(i>=mesh.texcoords.size() || mesh.texcoords[i]!=t)
                    {fail(r,"texcoord "+std::to_string(i)+(i<mesh.texcoords.size()?" ("+std::to_string(mesh.texcoords[i][0])+","+std::to_string(mesh.texcoords[i][1])+")":" missing")+" != ("+std::to_string(t[0])+","+std::to_string(t[1])+")");return r;}
            }
        }
    }
    compare_outlines(r,o.outlines,mesh.outlines);
    return r;
}
}

int main(int argc,char** argv) {
    if(argc<2 || !std::filesystem::exists(argv[1])) {std::cout<<"oracle file absent; skipped\n";return 77;}
    const bool verbose=argc>2 && std::string(argv[2])=="--verbose";
    const auto cases=read(argv[1]);
    std::map<std::string,std::pair<unsigned,unsigned>> totals;  // plugin -> cases, failures
    std::map<std::string,unsigned> reasons;
    for(const auto& c:cases) {
        Result r;
        try {
            if(c.plugin=="Noggi") r=compare_noggi(c,geometry::noggi(c.parameters));
            else if(c.plugin=="Circle") r=compare_polygon(c,geometry::circle(c.parameters,unsigned(c.lod)));
            else if(c.plugin=="Ring") r=compare_polygon(c,geometry::ring(c.parameters,unsigned(c.lod)));
            else if(c.plugin=="Rectangle") r=compare_polygon(c,geometry::rectangle(c.parameters,unsigned(c.lod),c.colors));
            else if(c.plugin=="Sphere") r=compare_shaded(c,geometry::sphere(c.parameters,unsigned(c.lod)));
            else continue;
        } catch(const std::exception& e) {fail(r,std::string("threw: ")+e.what());}
        auto& t=totals[c.plugin];++t.first;
        if(!r.ok) {
            ++t.second;
            const auto key=c.plugin+": "+r.why.substr(0,r.why.find_first_of("0123456789("));
            if(reasons[key]++<3 || verbose) std::cout<<"MISMATCH "<<c.plugin<<" LOD "<<c.lod<<" ["<<c.line<<"]: "<<r.why<<"\n";
        }
    }
    unsigned failures=0;
    for(const auto& [plugin,t]:totals) {std::cout<<plugin<<": "<<t.first<<" cases, "<<t.second<<" mismatches\n";failures+=t.second;}
    for(const auto& [k,n]:reasons) std::cout<<"  "<<n<<"x "<<k<<"\n";
    if(cases.empty()) {std::cout<<"no cases\n";return 1;}
    return failures?1:0;
}

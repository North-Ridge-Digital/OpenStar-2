#include "videlicet/scene.hpp"
#include "videlicet/geometry.hpp"
#include <iostream>
#include <cmath>
#include <algorithm>
int main(int argc,char** argv) {
    try {
        if(argc!=2) return 2;
        const auto file=videlicet::peak::load(argv[1]);
        const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        std::size_t polygons=0,splines=0,points=0,handles=0,vertices=0,batches=0,mesh_vertices=0,side_batches=0,side_vertices=0,cap_batches=0,cap_vertices=0;
        for(const auto& c:scene.containers) if(c.polygon) {
            ++polygons;const auto& p=*c.polygon;
            if(c.extrusion) {
                const auto& e=*c.extrusion;
                std::cout<<"extrusion active="<<c.extrusion_active<<" expert="<<e.expert_mode<<" bevel="<<e.bevel_size
                         <<" type="<<e.bevel_type<<" back="<<e.backface<<" simple_points="<<e.simple.points.size()<<"\n";
                for(const auto& point:e.simple.points)
                    std::cout<<"  path "<<point.position.x<<","<<point.position.y<<","<<point.position.z<<"\n";
                for(const auto& vertex:videlicet::geometry::extrusion_bevel_profile(e))
                    std::cout<<"  bevel "<<vertex.position<<","<<vertex.offset<<"\n";
            }
            const auto mesh=videlicet::geometry::polygon_mesh(p);
            if(c.extrusion && c.extrusion_active) {
                const auto& e=*c.extrusion;
                const auto sampled=videlicet::geometry::extrusion_sample_path(e.simple);
                const auto profile=videlicet::geometry::extrusion_bevel_profile(e);
                const auto path=videlicet::geometry::extrusion_profile_path(sampled,profile);
                const auto caps=videlicet::geometry::extrusion_caps(mesh.primitives,path,true,e.backface);
                cap_batches+=caps.size();
                for(const auto& cap:caps) cap_vertices+=cap.primitive.vertices.size();
                const float angle=std::min(e.shading_angle,89.999901f);
                const float radians=angle*3.14159265358979323846/180.0;
                const float cosine=std::cos(radians),threshold=1.0-cosine;
                for(const auto& outline:mesh.outlines) {
                    const auto contour=videlicet::geometry::extrusion_contour(outline,threshold);
                    const auto sides=videlicet::geometry::extrusion_side_faces(contour,path);
                    const auto normals=videlicet::geometry::extrusion_shade(sides,threshold,e.simple.closed);
                    for(const auto& strip:normals) for(auto n:strip) {
                        const float length=n[0]*n[0]+n[1]*n[1]+n[2]*n[2];
                        if(!std::isfinite(length) || std::abs(length-1)>0.001f)
                            throw std::runtime_error("forecast side normal is not finite/unit length");
                    }
                    side_batches+=sides.size();
                    for(const auto& side:sides) side_vertices+=side.vertices.size();
                }
            }
            batches+=mesh.primitives.size();
            for(const auto& primitive:mesh.primitives) mesh_vertices+=primitive.vertices.size();
            std::cout<<c.name<<" kind="<<c.geometry_kind.value_or(0)<<" splines="<<p.splines.size()
                     <<" declared="<<p.declared_splines<<"\n";
            const auto priorities=videlicet::geometry::spline_priorities(p);
            for(std::size_t i=0;i<p.splines.size();++i) {
                const auto& s=p.splines[i];
                ++splines;points+=s.points.size();
                vertices+=videlicet::geometry::spline_contour(s,priorities[i]).size();
                std::cout<<"  style="<<s.style<<" state="<<s.state<<" closeness="<<s.closeness<<" points="<<s.points.size()<<" priority="<<priorities[i]<<"\n";
                for(const auto& point:s.points) handles+=point.handles.size();
            }
        }
        std::cout<<"polygons="<<polygons<<" splines="<<splines<<" points="<<points<<" handles="<<handles<<" contour_vertices="<<vertices<<"\n";
        std::cout<<"mesh_batches="<<batches<<" mesh_vertices="<<mesh_vertices<<"\n";
        std::cout<<"side_batches="<<side_batches<<" side_vertices="<<side_vertices<<"\n";
        std::cout<<"cap_batches="<<cap_batches<<" cap_vertices="<<cap_vertices<<"\n";
        return polygons?0:1;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}

#include "videlicet/geometry.hpp"
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace videlicet::geometry {
// G:\viz\plugin\Src\Sphere.cc PLUGIN_NEW_GEOM: a latitude/longitude sphere of
// radius 50, one EV_TRIANGLE_STRIP per latitude band (vertex pairs from the
// previous and current latitude row for each longitude), per-vertex normals
// and texture coordinates (evNewGeom "SPHERE", EV_TRIANGLE_MESH, normals and
// texcoords on, colors off). Registration order: tesselation (int 40, 3..360),
// rotation_lon (float 0..360), angle_lon (float 0..360, the "opening" angle),
// texture (radio: Absolute / Relative / Centred). Arithmetic keeps the
// original's float/double mix: M_PI expressions are double and only narrowed
// where the source stores into a float.
std::vector<ShadedPolygonPrimitive> sphere(const std::map<std::string,float>& parameters,unsigned lod) {
    const auto get=[&](const char* name,float fallback) {
        auto it=parameters.find(name);const float v=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite Sphere parameter");
        return v;
    };
    const int tesselation=int(get("tesselation",40.0f));
    const float rotation_lon=get("rotation_lon",0.0f);
    const float angle_lon=get("angle_lon",0.0f);
    const int texture=int(get("texture",0.0f));

    static constexpr std::array<float,6> div{1.0f,1.6f,2.0f,2.6f,4.0f,5.3f};
    int step=int(double(tesselation)/double(div[lod<6?lod:5])); // Sphere.evp _PLUGIN_NEW_GEOM 100010D0 divides in double
    if(step<3) step=3;

    constexpr double pi=std::numbers::pi;
    // 360.0/rotation_lon and 180.0/angle_lon are double divisions that reach
    // infinity at 0 exactly as in the original (IEEE, no trap).
    const float rot_lon=float((2.0*pi)/(360.0/double(rotation_lon)));
    const float open_lon=float(2.0*pi-pi/(180.0/double(angle_lon)));

    // Sphere.evp 100010D0 (unoptimised x87, 53-bit precision): fild lat, fmul pi, fidiv step, so the angles are
    // lat*pi/step in double, stored as float; anglex = lon*open_lon/step + rot_lon - open_lon likewise.
    const auto latitude=[&](int lat) {
        float angley=float(double(lat)*pi/double(step));
        angley=float(double(angley)-pi/2.0);
        return angley;
    };
    const auto longitude=[&](int lon) {
        float anglex=float(double(lon)*double(open_lon)/double(step)+double(rot_lon)-double(open_lon));
        anglex=float(double(anglex)-pi/2.0);
        return anglex;
    };
    // fcos/fsin 10001810/100017C0 return cosf/sinf 10001830/100017E0: the CRT's double cos/sin of the float, stored as float.
    const auto fcos=[](float x) {return float(std::cos(double(x)));};
    const auto fsin=[](float x) {return float(std::sin(double(x)));};
    // The products of two floats are formed in double and only the stored result is rounded.
    const auto vertex=[&](float anglex,float angley) {
        const float x=float(double(fcos(anglex))*double(fcos(angley))*50.0);
        const float y=float(double(fsin(angley))*50.0);
        const float z=float(double(fsin(anglex))*double(fcos(angley))*50.0);
        return std::array<float,3>{x,y,z};
    };
    // evNormal's arguments are float(fcos*fcos) etc.; GEOM_PLUGIN::evNormal 49DFD0 stores (int)(x * 32767.0) in double.
    const auto normal=[&](float anglex,float angley) {
        const auto pack=[](float v) {return std::int16_t(int(double(v)*32767.0));};
        return std::array<std::int16_t,3>{pack(float(double(fcos(anglex))*double(fcos(angley)))),pack(fsin(angley)),
                                          pack(float(double(fsin(anglex))*double(fcos(angley))))};
    };
    const auto texcoord_u=[&](int lon) {
        if(texture==0) return float(1.0-(1.0/step)*lon);
        if(texture==1) {
            const float factor=angle_lon/360.0f;
            const float start=1.0f-factor;
            return float(double(start)-(double(start)/step)*lon);
        }
        if(texture==2) {
            const float factor=angle_lon/360.0f;
            const float start=float(0.5+(1.0-double(factor))/2.0);
            return float(double(start)-((1.0-double(factor))/step)*lon);
        }
        return 0.0f;
    };

    std::vector<ShadedPolygonPrimitive> result;
    for(int lat=1;lat<=step;++lat) {
        const float angley=latitude(lat);
        const float angley_offset=latitude(lat-1);
        const float ty=float((1.0/step)*lat);
        const float ty_offset=float((1.0/step)*(lat-1));
        ShadedPolygonPrimitive strip;
        strip.primitive.mode=5; // EV_TRIANGLE_STRIP.
        const bool textured=texture>=0 && texture<=2;
        for(int lon=0;lon<=step;++lon) {
            const float anglex=longitude(lon);
            const float u=texcoord_u(lon);
            strip.normals.push_back(normal(anglex,angley_offset));
            if(textured) strip.primitive.texcoords.push_back({pack_texture_coordinate(u),pack_texture_coordinate(ty_offset)});
            strip.primitive.vertices.push_back(vertex(anglex,angley_offset));
            strip.normals.push_back(normal(anglex,angley));
            if(textured) strip.primitive.texcoords.push_back({pack_texture_coordinate(u),pack_texture_coordinate(ty)});
            strip.primitive.vertices.push_back(vertex(anglex,angley));
        }
        result.push_back(std::move(strip));
    }
    return result;
}
}

#include "videlicet/geoimage.hpp"
#include <cmath>
#include <stdexcept>

namespace videlicet::geometry {
std::array<float,7> GeoImageMesh::project(georef::GeographicPoint point) const {
    if(!projection) return {0,0,0,0,0,1,0};
    georef::NormalizedPoint xy{};point.height=0;
    projection->forward(point,xy,false);
    return {float(double(projection_bounds[2]-projection_bounds[0])*xy.x+projection_bounds[0]),
            float(double(projection_bounds[3]-projection_bounds[1])*xy.y+projection_bounds[1]),xy.z,0,0,1,0};
}
georef::GeographicPoint GeoImageMesh::unproject(std::array<float,3> point) const {
    georef::GeographicPoint result{};
    if(projection) {
        const float x=(double(point[0])-projection_bounds[0])/(projection_bounds[2]-projection_bounds[0]);
        const float y=(double(point[1])-projection_bounds[1])/(projection_bounds[3]-projection_bounds[1]);
        projection->inverse({x,y,0},result);
    }
    return result;
}
GeoImageMesh geoimage(const std::map<std::string,float>& parameters,const GeoImageInput& input) {
    const auto get=[&](const char* name,float fallback) {
        const auto found=parameters.find(name);const auto value=found==parameters.end()?fallback:found->second;
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite GeoImage parameter");
        return value;
    };
    const auto tess=get("Tesselation",30),crop=get("cropMode",0);
    // UI limits are not a geometry clamp. Bound allocations while accepting
    // authored subdivisions beyond the UI's maximum 100.
    if(tess<1 || tess>1024 || std::trunc(tess)!=tess || std::trunc(crop)!=crop || crop<0 || crop>2)
        throw std::invalid_argument("unsupported GeoImage tessellation/crop mode");
    if(input.image_width<0 || input.image_height<0) throw std::invalid_argument("invalid GeoImage image size");
    // An empty created PICTURE reports 0x0 (BuildGeometry 100020A0 via IMAGE::get_size).
    // Its MapSize/0*0 parent box is replaced by valid base-geometry bounds; only
    // the paths that actually consume that NaN remain unreconstructed.
    const bool sized=input.image_width>0 && input.image_height>0;
    const auto zero_size_pending=[] {throw std::invalid_argument("GeoImage placement from a zero-size image pending");};
    const auto n=int(tess),stride=n+1;
    const bool use_base=get("UseBaseMap",1)!=0,wrap=get("UseGeorefWrap",1)!=0;
    const float size=get("MapSize",100),delta=use_base && input.base?get("Z",.001f):0;
    const float west=get("west",-180),east=get("east",180),south=get("south",-90),north=get("north",90);
    if(use_base && input.base && input.base->enable_wrap) input.base->enable_wrap();
    if(crop==1 && wrap && input.own && input.own->enable_wrap) input.own->enable_wrap();
    GeoImageMesh result;
    result.uses_base=use_base;result.projection=use_base && input.base?input.base:input.own;
    result.geographic_bounds={west,east,south,north};
    if(crop!=1) {
        result.geographic_bounds={};
        if(input.own) {
            georef::GeographicPoint low{},high{};
            if(input.own->rectangular) {
                // VizGeoHelper::GetLatLonBBoxWidth samples the diagonal at
                // float thirds and adds positive, antimeridian-adjusted spans.
                std::array<georef::GeographicPoint,4> samples{};
                for(int i=0;i<4;++i) {
                    const float t=double(i)*.3333333432674408;
                    input.own->inverse({t,t,0},samples[i]);
                }
                double span=0;
                for(int i=0;i<3;++i) {
                    auto next=samples[i+1].longitude;const auto previous=samples[i].longitude;
                    if(!std::isfinite(next) || !std::isfinite(previous)) throw std::runtime_error("nonfinite GeoImage longitude bounds");
                    if(next<previous) next+=360*std::ceil((previous-next)/360);
                    span+=next-previous;
                }
                georef::GeographicPoint center{};input.own->inverse({.5f,.5f,0},center);
                low={center.longitude-span*.5,samples[0].latitude,0};
                high={center.longitude+span*.5,samples[3].latitude,0};
            } else {
                // GeoRefBase::getLonLatBBox 4C5DD0 ignores conversion flags.
                input.own->inverse({0,0,0},low);input.own->inverse({1,1,0},high);
            }
            result.geographic_bounds={float(low.longitude),float(high.longitude),float(low.latitude),float(high.latitude)};
        }
    }
    if(use_base && input.base_bounds) result.projection_bounds=*input.base_bounds;
    else {
        if(!sized) zero_size_pending();
        const float panel_height=double(size)/input.image_width*input.image_height;
        result.projection_bounds={-size*.5f,-panel_height*.5f,size*.5f,panel_height*.5f};
    }
    const auto& bounds=result.projection_bounds;
    const float width=bounds[2]-bounds[0],height=bounds[3]-bounds[1];
    const auto scale=[&](georef::NormalizedPoint uv) {
        return std::array<float,3>{float(double(uv.x)*width+bounds[0]),float(double(uv.y)*height+bounds[1]),delta};
    };
    struct Point {std::array<float,3> position{};float u=0,v=0;bool inside=false;};
    std::vector<Point> points(std::size_t(stride)*stride);
    for(int row=0;row<stride;++row) for(int column=0;column<stride;++column) {
        auto& p=points[row*stride+column];
        const float u=double(column)/n,v=double(row)/n;
        georef::NormalizedPoint xy{},uv{};georef::GeographicPoint ll{};
        if(use_base && crop==1 && input.base) {
            // Differences/subexpressions are evaluated in extended precision
            // by the original x87 path before coordinates are stored as floats.
            ll={ (double(east)-west)*u+west,(double(north)-south)*v+south,0 };
            input.base->forward(ll,xy,true);
            p.position=scale(xy);
            if(input.own) input.own->forward(ll,uv,wrap);
            p.u=uv.x;p.v=uv.y;
            p.inside=!(p.u<0 || p.u>1 || p.v<0 || p.v>1);
        } else if(!use_base || !input.own || !input.base) {
            if(!sized) zero_size_pending();
            p.position={float((double(u)-.5)*size),float((double(v)-.5)*size/input.image_width*input.image_height),delta};
            p.u=u;p.v=v;p.inside=true;
        } else if(crop==2) {
            p.position=scale({u,v,0});
            p.inside=input.base->inverse({u,v,0},ll);
            if(p.inside) p.inside=input.own->forward(ll,uv,false);
            p.u=uv.x;p.v=uv.y;
            if(p.u<0 || p.v<0 || p.u>1 || p.v>1) p.inside=false;
        } else {
            p.inside=input.own->inverse({u,v,0},ll);
            if(p.inside) p.inside=input.base->forward(ll,xy,true);
            p.position=scale(xy);p.u=u;p.v=v;
        }
    }
    const auto emit=[&](PolygonPrimitive& primitive,const Point& p) {
        primitive.vertices.push_back(p.position);
        primitive.texcoords.push_back({pack_texture_coordinate(p.u),pack_texture_coordinate(p.v)});
    };
    result.mesh.normal=std::array<std::int16_t,3>{0,0,32767};
    for(int row=0;row<n;++row) {
        PolygonPrimitive strip;strip.mode=5;
        for(int column=0;column<stride;++column) {
            const auto& lower=points[row*stride+column];const auto& upper=points[(row+1)*stride+column];
            if(lower.inside && upper.inside) {emit(strip,upper);emit(strip,lower);}
        }
        if(strip.vertices.size()==2) {
            auto last=strip.vertices.back();last[2]=0;
            strip.vertices.push_back(last);strip.texcoords.push_back(strip.texcoords.back());
        }
        if(!strip.vertices.empty()) result.mesh.primitives.push_back(std::move(strip));
    }
    PolygonPrimitive outline;outline.mode=2;
    const auto edge=[&](int index) {if(points[index].inside) emit(outline,points[index]);};
    for(int i=0;i<stride;++i) edge(i);
    for(int i=0;i<stride;++i) edge(n+i*stride);
    for(int i=0;i<stride;++i) edge(stride*stride-i-1);
    for(int i=0;i<stride;++i) edge(stride*(n-i));
    if(!outline.vertices.empty()) {
        std::vector<std::array<float,2>> contour;
        for(const auto& p:outline.vertices) contour.push_back({p[0],p[1]});
        result.mesh.outlines.push_back(std::move(contour));
        result.mesh.outline_primitives.push_back(std::move(outline));
    }
    return result;
}
}

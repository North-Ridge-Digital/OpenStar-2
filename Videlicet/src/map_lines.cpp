#include "videlicet/map_lines.hpp"
#include "videlicet/shapefile.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <memory>
#include <mutex>
#include <stdexcept>

namespace videlicet::geometry {
namespace {
using MapLines=std::vector<std::vector<std::array<float,3>>>;
// Projected (LOD 0, lod = -1) and simplified (lod 1 / 2) lines of recent map overlays; bounded, shared between threads.
struct ProjectedEntry {std::string key;int lod;std::shared_ptr<const MapLines> lines;};
std::mutex projected_mutex;
std::vector<ProjectedEntry> projected_entries;
std::shared_ptr<const MapLines> projected_cache_find(const std::string& key,int lod) {
    std::lock_guard lock(projected_mutex);
    for(const auto& e:projected_entries) if(e.lod==lod && e.key==key) return e.lines;
    return nullptr;
}
void projected_cache_store(const std::string& key,int lod,std::shared_ptr<const MapLines> lines) {
    std::lock_guard lock(projected_mutex);
    for(const auto& e:projected_entries) if(e.lod==lod && e.key==key) return;
    if(projected_entries.size()>=16) projected_entries.erase(projected_entries.begin());
    projected_entries.push_back({key,lod,std::move(lines)});
}
// sub_1000F7C0: squared distance from p to the infinite line through a,b (XY only).
double line_distance2(const std::array<float,3>& p,const std::array<float,3>& a,const std::array<float,3>& b) {
    const double vx=p[0]-a[0],vy=p[1]-a[1];
    double dx=a[0]-b[0],dy=a[1]-b[1];
    const double length=std::sqrt(dx*dx+dy*dy);
    if(length==0) return vx*vx+vy*vy;
    dx/=length;dy/=length;
    const double along=dx*vx+dy*vy;
    return vx*vx+vy*vy-along*along;
}
}

std::vector<std::array<float,3>> simplify_map_polyline(const std::vector<std::array<float,3>>& points,float tolerance) {
    const std::size_t n=points.size();
    if(n<=2) return points;
    std::vector<double> importance(n,0.0);
    importance.front()=importance.back()=1e9;
    // sub_1000F9D0: the first strictly-farther interior point splits each span.
    std::vector<std::pair<std::size_t,std::size_t>> spans{{0,n-1}};
    while(!spans.empty()) {
        const auto [a,b]=spans.back();spans.pop_back();
        if(a+1>=b) continue;
        std::size_t best=a+1;double farthest=0;
        for(std::size_t i=a+1;i<b;++i) {
            const double d=line_distance2(points[i],points[a],points[b]);
            if(farthest<d) {farthest=d;best=i;}
        }
        importance[best]=farthest;
        spans.push_back({best,b});spans.push_back({a,best});
    }
    // sub_10010EB0: keep importance >= min(tol^2, 4th-largest importance).
    double threshold=double(tolerance)*tolerance;
    auto sorted=importance;
    std::sort(sorted.begin(),sorted.end(),std::greater<>());
    if(n>3) {if(threshold>sorted[3]) threshold=sorted[3];}
    else threshold=0;
    std::vector<std::array<float,3>> kept;
    for(std::size_t i=0;i<n;++i) if(importance[i]>=threshold) kept.push_back(points[i]);
    return kept;
}

float map_lod_tolerance(int lod) {
    // VizGeoHelper::CalculateVerticesFlat: LOD 1 -> 0.035, LOD 2 -> 0.1.
    if(lod==1) return 0.035f;
    if(lod==2) return 0.1f;
    return 0;
}

int map_lod(int polygon_quality,float quality_factor_percent,float degrees_per_pixel,bool navigator_or_focus) {
    if(polygon_quality!=3) {
        if(polygon_quality<0 || polygon_quality>2) throw std::invalid_argument("invalid 3DMapSetting polygon quality");
        return polygon_quality;
    }
    if(!navigator_or_focus) return 0;
    static constexpr float thresholds[3]={0.0f,0.025f,0.11f};
    const float factor=quality_factor_percent/100.0f;
    for(int lod=2;lod>=0;--lod) if(thresholds[lod]*factor<degrees_per_pixel) return lod;
    return 0;
}

MapLineWidth map_line_width(int width_options,float line_width_pixels,float line_width_km,
    float min_pixels,float max_pixels,float min_draw_size,float units_per_pixel,float units_per_km) {
    MapLineWidth result;
    if(width_options==2) {
        result.half_width=line_width_pixels/10.0f;
        result.pixel_width=100.0f;
        return result;
    }
    if(width_options==0) min_pixels=max_pixels=line_width_pixels;
    else if(width_options==1) {if(max_pixels<min_pixels) max_pixels=min_pixels;}
    else throw std::invalid_argument("invalid map line width option");
    // C3DMapSetting::CalcBorderWidth: km width, clamped to the pixel range.
    const float half_pixel=0.5f*units_per_pixel;
    float width=units_per_km*line_width_km*0.5f;
    const float minimum=half_pixel*min_pixels,maximum=half_pixel*max_pixels;
    if(minimum>width) width=minimum;
    else if(maximum<width) width=maximum;
    result.half_width=width;
    result.pixel_width=half_pixel>0?width/half_pixel:0;
    if(width_options==1) {
        const float floor=min_draw_size-1.0f;
        if(result.pixel_width>=floor && min_draw_size>result.pixel_width) result.final_alpha=result.pixel_width-floor;
    }
    return result;
}

std::optional<float> map_units_per_pixel(const std::array<float,16>& combined,unsigned height) {
    if(height==0) return std::nullopt;
    // Row k of clip = M * (x,y,0,1): x, y and constant coefficients.
    const auto row=[&](int k) {return std::array<double,3>{combined[0*4+k],combined[1*4+k],combined[3*4+k]};};
    const auto r0=row(0),r1=row(1),r3=row(3);
    const auto solve=[&](const std::array<double,3>& a,const std::array<double,3>& b)->std::optional<std::array<double,2>> {
        const double det=a[0]*b[1]-a[1]*b[0];
        if(std::abs(det)<1e-12) return std::nullopt;
        return std::array<double,2>{(-a[2]*b[1]+a[1]*b[2])/det,(-a[0]*b[2]+a[2]*b[0])/det};
    };
    const double k=2.0/height; // one pixel in NDC
    const auto centre=solve(r0,r1);
    const auto above=solve(r0,{r1[0]-k*r3[0],r1[1]-k*r3[1],r1[2]-k*r3[2]});
    if(!centre || !above) return std::nullopt;
    const float distance=float(std::hypot((*above)[0]-(*centre)[0],(*above)[1]-(*centre)[1]));
    if(!std::isfinite(distance) || distance<=0) return std::nullopt;
    return distance;
}

bool map_line_drawn(const MapLineWidth& width,float min_draw_size) {
    return min_draw_size-1.0f<=width.pixel_width;
}

float map_line_edge_alpha(float t,float fade_size) {
    if(fade_size<=0 || (t>=fade_size && t<=1-fade_size)) return 1;
    // smoothstep(1.0, 0.0, 1-col) == col*col*(3-2*col) for col clamped to [0,1].
    float col=(t<=fade_size?t:1-t)/fade_size;
    col=std::clamp(col,0.0f,1.0f);
    return col*col*(3-2*col);
}

namespace {
float get(const std::map<std::string,float>& p,const char* name,float fallback) {
    const auto found=p.find(name);
    if(found==p.end()) return fallback;
    if(!std::isfinite(found->second)) throw std::invalid_argument(std::string("nonfinite map line parameter ")+name);
    return found->second;
}
std::array<std::uint8_t,4> to_bytes(std::array<float,4> rgba,float alpha_scale) {
    std::array<std::uint8_t,4> out{};
    for(int k=0;k<4;++k) {
        const float v=std::clamp(k==3?rgba[k]*alpha_scale:rgba[k],0.0f,1.0f);
        out[k]=static_cast<std::uint8_t>(std::lround(v*255));
    }
    return out;
}
}

std::shared_ptr<const ShapeData> shape_data(const std::filesystem::path& path,bool need_table) {
    // One entry per file, each with its own lock: a worker parsing one file does
    // not stop the render thread from using another.
    struct Entry {std::mutex mutex;std::shared_ptr<const ShapeData> data;};
    static std::mutex index_mutex;
    static std::map<std::filesystem::path,std::shared_ptr<Entry>> index;
    std::shared_ptr<Entry> entry;
    {
        std::lock_guard lock(index_mutex);
        auto& slot=index[path];
        if(!slot) slot=std::make_shared<Entry>();
        entry=slot;
    }
    std::lock_guard lock(entry->mutex);
    if(entry->data && (entry->data->has_table || !need_table)) return entry->data;
    auto data=std::make_shared<ShapeData>();
    data->shp=entry->data?entry->data->shp:shapefile::read_shp(path);
    if(need_table) {
        auto dbf=path;dbf.replace_extension(".dbf");
        data->dbf=shapefile::read_dbf(dbf);
        data->has_table=true;
    }
    entry->data=data;
    return data;
}

PolygonMesh map_overlay(const MapOverlayRequest& request) {
    const auto& p=request.parameters;
    const bool border=request.kind==MapOverlayRequest::Kind::border;
    PolygonMesh mesh;
    mesh.normal={0,0,32767};
    if(get(p,"wireframe",0)!=0) throw std::runtime_error("map line wireframe mode not reconstructed");
    const int outline=int(get(p,"OutLineOptions",0));
    if(outline==1 || outline==2) throw std::runtime_error("map line Master/Slave outline dispatch not reconstructed");
    if(outline!=0 && outline!=3) throw std::invalid_argument("invalid map line outline option");
    int lod=0;
    std::uint32_t final_draw=0;
    if(border) {
        // C3DBorders::RebuildDBorders/OnRender branches actually exercised by the corpus.
        if(get(p,"Selection",0)==0) throw std::runtime_error("3DBorder global border-manager (Selection off) path not reconstructed");
        if(get(p,"ControlledMode",0)!=0) throw std::runtime_error("3DBorder controlled (master-dispatched) mode not reconstructed");
        if(get(p,"Include_SubRegions",0)!=0) throw std::runtime_error("3DBorder sub-region pass not reconstructed");
        if(get(p,"borderLength",100)<100) throw std::runtime_error("3DLineShader SHORTENED border-length effect not reconstructed");
        if(!request.map_setting) return mesh; // RebuildDBorders bails; m_bValidRender stays false.
        // C3DBorders::updateDraw -> m_iFinalDraw; CVizBorderManager::Render level bits.
        const int draw=int(get(p,"Draw",2)),country=int(get(p,"DrawCountry",2)),region=int(get(p,"DrawRegion",2));
        if(draw==0) final_draw=country==0?1:country==1?8:9;
        else if(draw==1) final_draw=region==0?2:region==1?4:6;
        else final_draw=15;
        if(request.border_type<0) {
            if(final_draw!=15) throw std::runtime_error("3DBorder level filter without its 3DBorderManager not reconstructed");
        } else {
            if(request.border_type>3) throw std::invalid_argument("invalid 3DBorderManager border type");
            if(!(final_draw&(1u<<request.border_type))) return mesh;
        }
        const int quality=int(get(p,"BorderQuality",1));
        lod=quality==0?map_lod(request.polygon_quality,request.polygon_quality_factor,request.degrees_per_pixel,request.navigator_or_focus):quality-1;
        if(lod<0 || lod>2) throw std::invalid_argument("invalid 3DBorder quality");
    } else {
        if(!request.map_setting) return mesh; // Get3DMapSetting fails; OnExecPerField returns early.
        for(int k=0;k<5;++k) if(get(p,("Render"+std::to_string(k+1)).c_str(),0)!=0) final_draw|=1u<<k;
        if(!final_draw) return mesh;
    }
    // Width: borders outside navigator/focus scenes turn Scaling into Fixed (mm).
    int width_options=int(get(p,"WidthOptions",1));
    if(border && width_options==1 && !request.navigator_or_focus) width_options=2;
    const float km=border?get(p,"lineWidth",25):get(p,"lineWidth",50)/1000.0f;
    const auto width=map_line_width(width_options,get(p,"lineWidthInPixels",2),km,
        get(p,"lineMinWidthPixels",0),get(p,"lineMaxWidthPixels",4),get(p,"LineMinDrawSize",2),
        request.units_per_pixel,request.units_per_km);
    if(!map_line_drawn(width,get(p,"LineMinDrawSize",2))) return mesh;
    const float soft=get(p,"SoftEdge",border?50:0);
    const auto data=shape_data(request.shapefile,!border);
    if(!border && data->dbf.rows.size()!=data->shp.records.size()) throw std::runtime_error("shapefile/dBASE record count mismatch: "+request.shapefile.string());
    // Road classes: the .dbf type column equal to RoadType1..5 selects Render1..5.
    const auto road_class=[&](std::size_t record)->int {
        const auto& row=data->dbf.rows.at(record);
        if(request.road_type_column<0 || std::size_t(request.road_type_column)>=row.size()) throw std::invalid_argument("invalid 3DRoadsManager type column");
        const auto& value=row[request.road_type_column];
        for(int k=0;k<5;++k) if(!request.road_types[k].empty() && value==request.road_types[k]) return k;
        return -1;
    };
    // VizGeoHelper::CalculateVerticesFlat projects every vertex once (LOD 0) and builds LOD 1 / 2 from that copy, so the projected lines do not depend on the LOD or on the width. They are
    // cached per shapefile, record filter and projection (the capture pass of a map page asks for another LOD and width than the main pass, and the second pass projected again).
    const bool perf=std::getenv("VIDELICET_PERF_DEBUG")!=nullptr;
    const auto perf_start=std::chrono::steady_clock::now();
    double project_ms=0,simplify_ms=0;std::size_t input_points=0;
    std::string cache_key;
    if(!request.projection_key.empty()) {
        cache_key=request.shapefile.generic_string()+'|'+(border?'b':'r')+'|'+std::to_string(final_draw)+'|'+std::to_string(request.road_type_column);
        if(!border) for(const auto& type:request.road_types) cache_key+='|'+type;
        cache_key+='|';cache_key+=request.projection_key;
    }
    std::shared_ptr<const MapLines> base=cache_key.empty()?nullptr:projected_cache_find(cache_key,-1);
    if(!base) {
        auto fresh=std::make_shared<MapLines>();
        for(std::size_t r=0;r<data->shp.records.size();++r) {
            if(!border) {const int k=road_class(r);if(k<0 || !(final_draw&(1u<<k))) continue;}
            for(const auto& part:data->shp.records[r].parts) {
                std::vector<std::array<float,3>> projected;projected.reserve(part.size());
                const auto t0=perf?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
                for(const auto& ll:part) projected.push_back(request.project(ll[0],ll[1]));
                input_points+=part.size();
                if(perf) project_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
                fresh->push_back(std::move(projected));
            }
        }
        base=fresh;
        if(!cache_key.empty()) projected_cache_store(cache_key,-1,base);
    }
    std::shared_ptr<const MapLines> simplified;
    if(lod>0 && !request.unprojected) {
        if(!cache_key.empty()) simplified=projected_cache_find(cache_key,lod);
        if(!simplified) {
            const auto t1=perf?std::chrono::steady_clock::now():std::chrono::steady_clock::time_point{};
            auto fresh=std::make_shared<MapLines>();
            fresh->reserve(base->size());
            for(const auto& line:*base) fresh->push_back(simplify_map_polyline(line,map_lod_tolerance(lod)));
            if(perf) simplify_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count();
            simplified=fresh;
            if(!cache_key.empty()) projected_cache_store(cache_key,lod,simplified);
        }
    }
    const MapLines& lines=simplified?*simplified:*base;
    const bool needs_color=outline==3 || soft>0 || width.final_alpha!=1;
    MapLineStyle main;
    main.half_width=width.half_width;
    main.soft_edge=soft;
    if(needs_color) main.color=to_bytes(request.material_color,width.final_alpha);
    if(outline==3) {
        // OnRender/OnRenderDummy Stand Alone: outline pass first, then the line itself.
        const std::uint32_t packed=request.outline_color.value_or(0xffffffffu);
        std::array<float,4> rgba{};
        for(int k=0;k<4;++k) rgba[k]=float((packed>>(8*k))&0xff)/255.0f;
        MapLineStyle back;
        back.half_width=width.half_width+get(p,"OutLineWidth",0)/100.0f*width.half_width;
        back.soft_edge=get(p,"OutlineFade",0);
        back.color=to_bytes(rgba,width.final_alpha);
        for(const auto& line:lines) append_map_line(mesh,line,back);
    }
    for(const auto& line:lines) append_map_line(mesh,line,main);
    if(perf) std::cerr<<"[perf]   map_overlay "<<(border?"border":"roads")<<" points="<<input_points<<" lines="<<lines.size()
        <<" project="<<project_ms<<"ms simplify="<<simplify_ms<<"ms total="
        <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-perf_start).count()<<"ms lod="<<lod<<'\n';
    return mesh;
}

void append_map_line(PolygonMesh& mesh,std::vector<std::array<float,3>> points,const MapLineStyle& style) {
    if(style.soft_edge>0 && !style.color) throw std::invalid_argument("soft-edged map line needs an explicit color");
    points.erase(std::unique(points.begin(),points.end()),points.end());
    if(points.size()<2) return;
    const bool closed=points.size()>=4 && points.front()==points.back();
    if(closed) points.pop_back();
    const std::size_t n=points.size();
    const std::size_t segments=closed?n:n-1;
    std::vector<std::array<float,2>> normals(segments);
    for(std::size_t s=0;s<segments;++s) {
        const auto& a=points[s];const auto& b=points[(s+1)%n];
        float dx=b[0]-a[0],dy=b[1]-a[1];
        const float length=std::sqrt(dx*dx+dy*dy);
        dx/=length;dy/=length;
        normals[s]={-dy,dx};
    }
    // Per-point offset direction: segment normal at open ends, miter elsewhere,
    // with LineNormalsFlat's miter length cap of 3.
    std::vector<std::array<float,2>> offsets(n);
    for(std::size_t i=0;i<n;++i) {
        const bool has_previous=closed || i>0,has_next=closed || i+1<n;
        if(!has_previous) {offsets[i]=normals[0];continue;}
        if(!has_next) {offsets[i]=normals[segments-1];continue;}
        const auto& n0=normals[(i+segments-1)%segments];const auto& n1=normals[i%segments];
        float mx=n0[0]+n1[0],my=n0[1]+n1[1];
        const float length=std::sqrt(mx*mx+my*my);
        if(length<1e-6f) {offsets[i]=n1;continue;}
        mx/=length;my/=length;
        const float cosine=mx*n1[0]+my*n1[1];
        const float scale=std::min(3.0f,cosine>0?1.0f/cosine:3.0f);
        offsets[i]={mx*scale,my*scale};
    }
    // Across-width stations: plain lines need only the two edges; soft edges
    // sample the fragment shader's profile across the ribbon.
    std::vector<float> stations{0.0f,1.0f};
    const float fade=style.soft_edge/200.0f;
    if(style.soft_edge>0) {
        stations.clear();
        constexpr int ramp=6;
        for(int k=0;k<=ramp;++k) stations.push_back(fade*k/ramp);
        for(int k=ramp;k>=0;--k) stations.push_back(1-fade*k/ramp);
        stations.erase(std::unique(stations.begin(),stations.end()),stations.end());
    }
    const auto vertex=[&](std::size_t i,float t) {
        const auto& p=points[i%n];const auto& o=offsets[i%n];
        const float side=style.half_width*(1-2*t); // t=0 -> +Width, t=1 -> -Width
        return std::array<float,3>{p[0]+o[0]*side,p[1]+o[1]*side,p[2]};
    };
    const std::size_t count=closed?n+1:n;
    for(std::size_t band=0;band+1<stations.size();++band) {
        PolygonPrimitive strip;strip.mode=5; // GL_TRIANGLE_STRIP
        strip.vertices.reserve(count*2);
        for(std::size_t i=0;i<count;++i) {
            for(const float t:{stations[band],stations[band+1]}) {
                strip.vertices.push_back(vertex(i,t));
                if(style.color) {
                    auto c=*style.color;
                    c[3]=static_cast<std::uint8_t>(std::lround(c[3]*map_line_edge_alpha(t,fade)));
                    strip.colors.push_back(c);
                }
            }
        }
        mesh.primitives.push_back(std::move(strip));
    }
}
}

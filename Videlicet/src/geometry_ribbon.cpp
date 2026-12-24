#include "videlicet/geometry.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace videlicet::geometry {
PolygonMesh ribbon(const std::map<std::string,float>& parameters) {
    const auto get=[&](const std::string& name,float fallback) {
        const auto it=parameters.find(name);const auto value=it==parameters.end()?fallback:it->second;
        if(!std::isfinite(value)) throw std::invalid_argument("nonfinite 2DRibbon parameter: "+name);
        return value;
    };
    for(const auto* name:{"workingMode","periodic","rotation","useCaps","bumpOptions","use_progress",
                          "preserveConstant","useTextureFactor","slaveMode"})
        if(get(name,0)!=0) throw std::invalid_argument(std::string("2DRibbon mode pending: ")+name);
    const float count=get("nofControlPoints",6),resolution=get("nofPolygons",6);
    if(count<2 || count>50 || count!=std::floor(count))
        throw std::invalid_argument("2DRibbon requires 2..50 named control points");
    if(resolution<1 || resolution>100 || resolution!=std::floor(resolution))
        throw std::invalid_argument("2DRibbon invalid resolution");
    const float align=get("controlPointsAlign",1),direction=get("textureDirection",0);
    const float texture_length=get("texturelength",100),texture_start=get("textureStart",100);
    if(align<0 || align>2 || align!=std::floor(align) || direction<0 || direction>3 || direction!=std::floor(direction)
       || texture_length<=0) throw std::invalid_argument("invalid 2DRibbon alignment/texture parameters");
    const bool constant=get("constantWidth",1)!=0,render=get("render",1)!=0;
    std::vector<std::array<float,3>> points;
    for(unsigned i=1;i<=unsigned(count);++i) {
        const auto suffix=std::to_string(i);
        points.push_back({get("controlPointX_"+suffix,float(i-1)*100-250),get("controlPointY_"+suffix,0),
                          get("controlPointW_"+(constant?"1":suffix),50)});
    }
    // BuildGeometry 10008D50 picks CVSinglePolygonSpline when nof_polygons == 1.
    const bool polyline=resolution==1;
    std::optional<RibbonOpenSpline> curve;std::optional<RibbonPolylineSpline> polygon;
    if(polyline) polygon.emplace(points);else curve.emplace(points);
    const auto& lengths=polyline?polygon->node_lengths():curve->node_lengths();
    if(lengths.back()<=0) throw std::invalid_argument("2DRibbon zero-length texture progression unresolved");
    PolygonMesh mesh;PolygonPrimitive strip;strip.mode=5;
    std::vector<std::array<float,2>> left,right;
    const float inverse=float(1.0/double(texture_length));
    const float offset=float((double(texture_length)-texture_start)*inverse);
    const double scale=double(inverse)*100.0;
    const auto emit=[&](const RibbonSplineSample& sample,float progression) {
        float nx=sample.slope[0],ny=sample.slope[1];
        const double magnitude=std::sqrt(double(nx)*nx+double(ny)*ny);
        if(magnitude>0) {
            const float reciprocal=float(1.0/float(magnitude));
            nx=float(double(reciprocal)*nx);ny=float(double(reciprocal)*ny);
        }
        const float half=float(0.5*sample.position[2]);
        const float l=align==0?sample.position[2]:align==1?half:0;
        const float r=align==2?sample.position[2]:align==1?half:0;
        const std::array<float,2> lp{float(double(sample.position[0])-double(ny)*l),
                                    float(double(nx)*l+sample.position[1])};
        const std::array<float,2> rp{float(double(ny)*r+sample.position[0]),
                                    float(double(sample.position[1])-double(nx)*r)};
        left.push_back(lp);right.push_back(rp);
        if(!render) return;
        const float u=std::clamp(progression,0.0f,1.0f);
        const auto vertex=[&](const auto& point,bool is_left) {
            const float edge=(is_left==(direction<2))?1.0f:0.0f;
            const float s=(int(direction)%2)==0?u:edge,t=(int(direction)%2)==0?edge:u;
            strip.vertices.push_back({point[0],point[1],0});
            strip.texcoords.push_back({std::int16_t(s*32767),std::int16_t(t*32767)});
        };
        vertex(lp,true);vertex(rp,false);
    };
    emit(polyline?*polygon->control_point(0):*curve->sample_pseudo(0),offset);
    for(std::size_t i=0;i+1<points.size();++i) {
        const float step=float((double(lengths[i+1])-lengths[i])/resolution);
        if(polyline) {
            // One sample per segment, at the far control point (GetControlPointCoordinates).
            emit(*polygon->control_point(i+1),float((double(step)+lengths[i])*scale/lengths.back()+offset));
            continue;
        }
        // BuildGeometry 10009985: resolution+4 samples, consume indices 1..resolution.
        std::vector<float> requests;
        for(unsigned j=0;j<unsigned(resolution)+4;++j) requests.push_back(float(double(j)*step+lengths[i]));
        const auto samples=curve->sample_batch_pseudo(requests);
        for(unsigned j=1;j<=unsigned(resolution);++j)
            emit(samples[j],float((double(j)*step+lengths[i])*scale/lengths.back()+offset));
    }
    if(render) mesh.primitives.push_back(std::move(strip));
    // BuildOutline 10006E20: right forward, then left backward; no duplicate close.
    mesh.outlines.push_back(std::move(right));
    for(auto i=left.rbegin();i!=left.rend();++i) mesh.outlines.back().push_back(*i);
    // Mode 0 declares texcoords, including outline geometry. BuildOutline
    // never sets outline UVs, so add_VT copies its initial zero coordinate.
    PolygonPrimitive contour;contour.mode=2;
    for(const auto& p:mesh.outlines.back()) {
        contour.vertices.push_back({p[0],p[1],0});
        contour.texcoords.push_back({0,0});
    }
    mesh.outline_primitives.push_back(std::move(contour));
    return mesh;
}

std::vector<RibbonSplineSegment> ribbon_open_spline(const std::vector<std::array<float,3>>& points) {
    for(const auto& p:points) for(float v:p)
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite ribbon control point");
    if(points.size()<2) return {};
    const auto count=points.size();
    std::vector<RibbonSplineSegment> result(count-1);
    std::vector<float> rhs(count),upper(count),solution(count),reduced(count);
    // 2DRibbon.evp Calculate 1000D7E0: solve independently for x, y, width.
    // Endpoint diagonals are 2; interior diagonals 4; both off-diagonals 1.
    // Nodes/coefficient storage is double, solver arrays and stores are float.
    for(unsigned component=0;component<3;++component) {
        rhs.front()=float(3.0*(double(points[1][component])-points[0][component]));
        for(std::size_t i=1;i+1<count;++i)
            rhs[i]=float(3.0*(double(points[i+1][component])-points[i-1][component]));
        rhs.back()=float(3.0*(double(points.back()[component])-points[count-2][component]));
        // Solve_TriLinear 1000BE80, including the float denominator store.
        upper[0]=0.5f;reduced[0]=float(double(rhs[0])/2.0);
        for(std::size_t i=1;i<count;++i) {
            const float denominator=float((i+1==count?2.0:4.0)-upper[i-1]);
            upper[i]=float(1.0/double(denominator));
            reduced[i]=float((double(rhs[i])-reduced[i-1])/denominator);
        }
        solution.back()=reduced.back();
        for(std::size_t i=count-1;i-->0;)
            solution[i]=float(double(reduced[i])-double(solution[i+1])*upper[i]);
        for(std::size_t i=0;i+1<count;++i) {
            auto& segment=result[i];
            const double p=points[i][component],next=points[i+1][component];
            segment.point[component]=p;
            segment.b[component]=solution[i];
            segment.c[component]=3.0*(next-p)-2.0*solution[i]-solution[i+1];
            segment.d[component]=2.0*(p-next)+solution[i]+solution[i+1];
        }
    }
    return result;
}

RibbonOpenSpline::RibbonOpenSpline(std::vector<std::array<float,3>> points)
    :points_(std::move(points)),segments_(ribbon_open_spline(points_)),lengths_(points_.size(),0) {
    if(points_.empty()) return;
    auto previous=points_.front();
    float length=0;
    constexpr float tolerance=0.01f; // CVMultiplePolygonSpline constructor 10008080
    for(std::size_t i=0;i<segments_.size();++i) {
        const auto& s=segments_[i];
        // Calculate 1000D7E0 includes u=0 on every segment and retains the
        // previous sampled position across boundaries, including float drift.
        for(float u=0;double(u)<1.0+double(tolerance)*0.5;u=float(double(u)+tolerance)) {
            float squared=0;
            for(unsigned axis=0;axis<3;++axis) {
                const double t=u;
                const float position=float(t*s.b[axis]+s.point[axis]+t*s.c[axis]*t+t*s.d[axis]*t*t);
                const float delta=float(double(position)-previous[axis]);
                squared=float(double(delta)*delta+squared);
                previous[axis]=position;
            }
            const float distance=float(std::sqrt(double(squared)));
            length=float(double(distance)+length);
        }
        if(!std::isfinite(length)) throw std::invalid_argument("nonfinite ribbon spline length");
        lengths_[i+1]=length;
    }
}

std::optional<RibbonSplineSample> RibbonOpenSpline::sample_pseudo(float length) const {
    if(!std::isfinite(length)) throw std::invalid_argument("nonfinite ribbon sample length");
    if(points_.empty()) return std::nullopt;
    RibbonSplineSample result;
    if(length<=0 || length>=lengths_.back()) {
        const auto index=length<=0?std::size_t(0):points_.size()-1;
        result.position=points_[index];
        // AddNode zeroes coefficients; Calculate writes only nodes before the
        // last. The last-node slope really is zero in 1000E8F0's endpoint branch.
        if(index<segments_.size()) for(unsigned axis=0;axis<3;++axis)
            result.slope[axis]=float(segments_[index].b[axis]);
        return result;
    }
    for(std::size_t i=0;i<segments_.size();++i) {
        if(length>lengths_[i+1]) continue;
        return evaluate(i,length);
    }
    return std::nullopt;
}

RibbonSplineSample RibbonOpenSpline::evaluate(std::size_t i,float length) const {
    RibbonSplineSample result;
    const double span=double(lengths_[i+1])-lengths_[i];
    const float u=span>=0.000001192092895507812?float((double(length)-lengths_[i])/span):0;
    const float u2=float(double(u)*u),u3=float(double(u2)*u);
    const auto& s=segments_[i];
    for(unsigned axis=0;axis<3;++axis) {
        result.position[axis]=float(double(u)*s.b[axis]+s.point[axis]+double(u2)*s.c[axis]+double(u3)*s.d[axis]);
        result.slope[axis]=float(2.0*s.c[axis]*u+s.b[axis]+3.0*s.d[axis]*u2);
    }
    return result;
}

std::vector<RibbonSplineSample> RibbonOpenSpline::sample_batch_pseudo(const std::vector<float>& lengths) const {
    for(float length:lengths)
        if(!std::isfinite(length)) throw std::invalid_argument("nonfinite ribbon batch length");
    if(lengths.empty()) return {};
    if(segments_.empty()) throw std::invalid_argument("ribbon batch requires two control points");
    std::vector<RibbonSplineSample> result;result.reserve(lengths.size());
    std::size_t segment=0;
    // 1000F320's initial comparison really is '<'. Preserve the original
    // cursor behavior even for negative/decreasing requests, not a fresh search.
    while(lengths.front()<lengths_[segment] && segment+1<segments_.size()) ++segment;
    for(float length:lengths) {
        while(length>lengths_[segment+1] && segment+1<segments_.size()) ++segment;
        result.push_back(evaluate(segment,length));
    }
    return result;
}

// C2DLine::Calculate 1000D620 (float storage, zero for coincident ends).
RibbonPolylineSpline::Segment RibbonPolylineSpline::make_segment(float x1,float y1,float x2,float y2) {
    Segment s{x1,y1,x2,y2,0,0,0};
    if(x1==x2 && y1==y2) return s;
    s.dx=x2-x1;s.dy=y2-y1;
    s.length=float(std::sqrt(double(s.dx*s.dx+s.dy*s.dy)));
    return s;
}
RibbonPolylineSpline::RibbonPolylineSpline(std::vector<std::array<float,3>> points)
    :points_(std::move(points)),lengths_(points_.size(),0) {
    for(const auto& p:points_) for(float v:p)
        if(!std::isfinite(v)) throw std::invalid_argument("nonfinite ribbon control point");
    // Calculate 10010DA0: nodes need at least two entries; m_fLength is a float running sum.
    if(points_.size()<2) return;
    float total=0;
    for(std::size_t i=1;i<points_.size();++i) {
        segments_.push_back(make_segment(points_[i-1][0],points_[i-1][1],points_[i][0],points_[i][1]));
        total=segments_.back().length+total;
        lengths_[i]=total;
    }
}
std::optional<RibbonSplineSample> RibbonPolylineSpline::control_point(std::size_t index) const {
    if(index>=points_.size() || segments_.empty()) return std::nullopt;
    const auto& node=points_[index];
    RibbonSplineSample sample;
    if(index==0 || index+1==points_.size()) {
        // End nodes: exact position, direction of the first/last segment, scale 1.
        const auto& s=index==0?segments_.front():segments_.back();
        sample.position=node;
        sample.slope={s.dx,s.dy,1.0f};
        return sample;
    }
    // Skip zero-length neighbours (<= 0.01): backwards on the left, forwards on the right.
    std::size_t left=index-1,right=index;
    while(segments_[left].length<=0.01f && left>0) --left;
    if(segments_[right].length<=0.01f)
        for(std::size_t next=index+1;next<segments_.size();++next) {
            right=next;
            if(segments_[right].length>0.01f) break;
        }
    // The left line is reversed so both directions leave the vertex (C2DLine::Set + Calculate).
    const auto& l0=segments_[left];
    const auto reversed=make_segment(l0.v2x,l0.v2y,l0.v1x,l0.v1y);
    const auto& r=segments_[right];
    const auto normalize=[](const Segment& s) {
        if(s.length>0.00000011920929f) return std::array<float,2>{s.dx/s.length,s.dy/s.length};
        return std::array<float,2>{0,0};
    };
    const auto u=normalize(reversed),w=normalize(r);
    const float sx=w[0]+u[0],sy=w[1]+u[1];
    const float cross=w[1]*u[0]-u[1]*w[0];
    if(std::abs(cross)<0.01f || cross==0)
        sample.slope={-reversed.dx,-reversed.dy,0}; // straight through: the left segment's forward direction
    else if(cross>0) sample.slope={-sy,sx,0};
    else sample.slope={sy,-sx,0};
    // Interior angle from the two outgoing vectors; scale = 1/sin(angle/2) above 0.01, capped at 5.
    float scale=1;
    const double dot=double(r.dy)*reversed.dy+double(-r.dx)*(-reversed.dx);
    const double magnitude=std::sqrt(double(r.dy)*r.dy+double(r.dx)*r.dx);
    const double angle=std::acos(dot/(magnitude*reversed.length));
    const double half=std::abs(std::sin(std::abs(angle*0.5)));
    if(half>0.01) scale=float(1.0/half);
    if(scale>5.0f) scale=5.0f;
    sample.position={node[0],node[1],scale*node[2]};
    sample.slope[2]=scale;
    return sample;
}
}

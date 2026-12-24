#include "videlicet/geotiff.hpp"
#include <algorithm>
#include <bit>
#include <charconv>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace videlicet::georef {
namespace {
template<class T> T read(const peak::TagNode& node,std::size_t offset=0) {
    if(offset>node.raw.size() || sizeof(T)>node.raw.size()-offset)
        throw std::invalid_argument("truncated GeoTIFF field");
    using Bits=std::conditional_t<sizeof(T)==8,std::uint64_t,
               std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint16_t>>;
    Bits bits=0;
    for(std::size_t i=0;i<sizeof(T);++i) bits|=Bits(node.raw[offset+i])<<(i*8);
    return std::bit_cast<T>(bits);
}
int count(const peak::TagNode& node,int cap) {
    const auto value=read<std::int32_t>(node);
    if(value<0) throw std::invalid_argument("negative GeoTIFF field count");
    return std::min(value,cap);
}
template<class T,std::size_t N> void array(const peak::TagNode& node,std::array<T,N>& out,int size) {
    for(int i=0;i<size;++i) out[i]=read<T>(node,std::size_t(i)*sizeof(T));
}
// GTIFGetProj4Defn formats parameters before PROJ parses them. Use locale-free
// decimal text rounding, not an arithmetic round(value*10^n) approximation.
double decimal(double value,int places) {
    if(!std::isfinite(value)) throw std::invalid_argument("nonfinite GeoTIFF projection parameter");
    char buffer[512];
    const auto written=std::to_chars(buffer,buffer+sizeof buffer,value,std::chars_format::fixed,places);
    if(written.ec!=std::errc{}) throw std::invalid_argument("GeoTIFF parameter formatting failed");
    double result=0;
    const auto parsed=std::from_chars(buffer,written.ptr,result,std::chars_format::fixed);
    if(parsed.ec!=std::errc{}) throw std::invalid_argument("GeoTIFF parameter parsing failed");
    return result;
}
constexpr double pi=3.14159265358979323846, half_pi=pi/2;
constexpr double radians=0.0174532925199433, degrees=57.29577951308232;
double adjlon(double value) {
    if(std::abs(value)>3.14159265359)
        return value+pi-std::floor((value+pi)/(2*pi))*(2*pi)-pi;
    return value;
}
bool finite(double x,double y) { return std::isfinite(x) && std::isfinite(y); }
}

GeoTiff decode_geotiff(const scene::Georeference& record) {
    if(record.type!=3) throw std::invalid_argument("not a GeoTIFF georeference");
    const auto& tree=record.serialized;
    GeoTiff d;
    std::array<bool,31> seen{};
    int scales=0,transforms=0,tiepoints=0,parameters=0;
    bool found=false;
    // Only direct subtype records of the retained 2300 root are loaders.
    for(auto root:tree.nodes.at(0).children) {
        const auto& r=tree.nodes.at(root);
        if(r.group!=0x23 || r.subtype!=0) continue;
        for(auto index:r.children) {
            const auto& block=tree.nodes.at(index);
            if(block.group!=0x25 || block.subtype!=0) continue;
            found=true;
            for(auto child:block.children) {
                const auto& n=tree.nodes.at(child);
                if(n.group!=0x25 || n.subtype==0 || n.subtype>0x1e) continue;
                seen[n.subtype]=true;
                switch(n.subtype) {
                    case 1:d.version=read<float>(n);break;
                    case 2:d.change_id=read<std::int32_t>(n);break;
                    case 3:d.scale_count=count(n,3);break;
                    case 4:d.transform_count=count(n,16);break;
                    case 5:d.tiepoint_count=count(n,6);break;
                    case 6:array(n,d.pixel_scale,d.scale_count);scales=d.scale_count;break;
                    case 7:array(n,d.transform,d.transform_count);transforms=d.transform_count;break;
                    case 8:array(n,d.tiepoints,d.tiepoint_count);tiepoints=d.tiepoint_count;break;
                    case 9:d.definition_valid=read<std::int32_t>(n);break;
                    case 0xa:d.model=read<std::int16_t>(n);break;
                    case 0xb:d.pcs=read<std::int16_t>(n);break;
                    case 0xc:d.gcs=read<std::int16_t>(n);break;
                    case 0xd:d.length_unit=read<std::int16_t>(n);break;
                    case 0xe:d.meters_per_unit=read<double>(n);break;
                    case 0xf:d.angle_unit=read<std::int16_t>(n);break;
                    case 0x10:d.degrees_per_unit=read<double>(n);break;
                    case 0x11:d.datum=read<std::int16_t>(n);break;
                    case 0x12:d.prime_meridian=read<std::int16_t>(n);break;
                    case 0x13:d.prime_meridian_longitude=read<double>(n);break;
                    case 0x14:d.ellipsoid=read<std::int16_t>(n);break;
                    case 0x15:d.semi_major=read<double>(n);break;
                    case 0x16:d.semi_minor=read<double>(n);break;
                    case 0x17:d.projection_code=read<std::int16_t>(n);break;
                    case 0x18:d.projection=read<std::int16_t>(n);break;
                    case 0x19:d.ct_projection=read<std::int16_t>(n);break;
                    case 0x1a:d.parameter_count=count(n,20);break;
                    case 0x1b:array(n,d.parameters,d.parameter_count);parameters=d.parameter_count;break;
                    case 0x1c:array(n,d.parameter_ids,d.parameter_count);break;
                    case 0x1d:d.map_system=read<std::int32_t>(n);break;
                    case 0x1e:d.zone=read<std::int32_t>(n);break;
                }
            }
        }
    }
    if(!found || scales<d.scale_count || transforms<d.transform_count ||
       tiepoints<d.tiepoint_count || parameters<d.parameter_count)
        throw std::invalid_argument("incomplete GeoTIFF record");
    // Save omits the entire projection definition when defnValid is zero.
    if(!d.definition_valid) return d;
    if(!seen[0xa]) throw std::invalid_argument("missing GeoTIFF model");
    if(d.model!=2) {
        if(!seen[0xd] || !seen[0x14] || !seen[0x19] || !seen[0x1d])
            throw std::invalid_argument("incomplete GeoTIFF projection definition");
        if(d.ellipsoid!=7030 && d.ellipsoid!=7019 && d.ellipsoid!=7008 && d.ellipsoid!=7034 &&
           (!seen[0x15] || !seen[0x16]))
            throw std::invalid_argument("missing GeoTIFF ellipsoid axes");
    }
    return d;
}

GeoTiffProjection::GeoTiffProjection(GeoTiff data):data_(std::move(data)) {
    const auto& d=data_;
    if(d.scale_count<0 || d.scale_count>3 || d.transform_count<0 || d.transform_count>16 ||
       d.tiepoint_count<0 || d.tiepoint_count>6 || d.parameter_count<0 || d.parameter_count>20)
        throw std::invalid_argument("invalid GeoTIFF array counts");
    // copyGTiffToDefn leaves openGTiffData's zeroed handle untouched when
    // defnValid is zero. The DLL then takes its failed-projection fallback.
    if(!d.definition_valid) return;
    if(d.model==2) {geographic_=true;return;}
    if(d.ct_projection!=7 || d.map_system==-9001)
        throw std::invalid_argument("GeoTIFF projection not reconstructed (requires geographic or Mercator)");
    if(d.parameter_count<7) throw std::invalid_argument("incomplete GeoTIFF Mercator parameters");
    double es=0,b=0;
    const auto flattening=[&](double rf) {const auto f=1/rf;es=f*(2-f);};
    switch(d.ellipsoid) {
        case 7030:a_=6378137;flattening(298.257223563);break;
        case 7019:a_=6378137;flattening(298.257222101);break;
        case 7008:a_=6378206.4;b=6356583.8;es=1-b*b/(a_*a_);break;
        case 7034:a_=6378249.145;flattening(293.4663);break;
        default:a_=decimal(d.semi_major,3);b=decimal(d.semi_minor,3);
            if(a_<=0 || b<=0) throw std::invalid_argument("invalid GeoTIFF axes");
            es=1-b*b/(a_*a_);break;
    }
    if(es<0 || es>=1) throw std::invalid_argument("invalid GeoTIFF eccentricity");
    e_=std::sqrt(es);
    switch(d.length_unit) {
        case 9001:to_meter_=1;break;
        case 9002:to_meter_=.3048;break;
        case 9003:to_meter_=.304800609601219;break;
        case 9006:to_meter_=.30479841;break;
        case 9007:to_meter_=.201168;break;
        case 9013:to_meter_=.91439523;break;
        case 9014:to_meter_=1.8288;break;
        case 9015:to_meter_=1852;break;
        default:to_meter_=decimal(d.meters_per_unit,10);break;
    }
    if(to_meter_<=0) throw std::invalid_argument("invalid GeoTIFF length unit");
    const auto latitude=std::abs(decimal(d.parameters[0],9)*radians);
    if(latitude>=half_pi || decimal(d.parameters[4],6)<=0)
        throw std::invalid_argument("invalid GeoTIFF Mercator setup");
    // pj_init validates +k, but pj_merc replaces k0 whenever +lat_ts exists.
    const auto sine=std::sin(latitude);
    k_=std::cos(latitude)/std::sqrt(1-es*sine*sine);
    lon0_=decimal(d.parameters[1],9)*radians;
    x0_=decimal(d.parameters[5],3);y0_=decimal(d.parameters[6],3);
    projected_=true;
}

bool GeoTiffProjection::image_to_model(double& x,double& y) const {
    const auto& d=data_;
    if(d.transform_count==16) {
        const auto a=x,b=y;
        x=d.transform[0]*a+d.transform[1]*b+d.transform[3];
        y=d.transform[4]*a+d.transform[5]*b+d.transform[7];
    } else {
        if(d.scale_count<3 || d.tiepoint_count<6) return false;
        x=(x-d.tiepoints[0])*d.pixel_scale[0]+d.tiepoints[3];
        y=(y-d.tiepoints[1])*(-double(d.pixel_scale[1]))+d.tiepoints[4];
    }
    return finite(x,y);
}
bool GeoTiffProjection::model_to_image(double& x,double& y) const {
    const auto& d=data_;
    if(d.transform_count==16) {
        const double a=d.transform[0],b=d.transform[1],c=d.transform[3],
                     e=d.transform[4],f=d.transform[5],g=d.transform[7];
        const auto det=a*f-b*e;
        if(!std::isfinite(det) || std::abs(det)<1e-15) return false;
        const auto inverse=1/det,oldx=x,oldy=y;
        x=(inverse*f)*oldx-(b*inverse)*oldy+(b*g-f*c)*inverse;
        y=-(e*inverse)*oldx+(a*inverse)*oldy+inverse*(e*c-a*g);
    } else {
        if(d.scale_count<3 || d.tiepoint_count<6) return false;
        x=(x-d.tiepoints[3])/d.pixel_scale[0]+d.tiepoints[0];
        y=(y-d.tiepoints[4])/(-double(d.pixel_scale[1]))+d.tiepoints[1];
    }
    return finite(x,y);
}

bool GeoTiffProjection::to_normalized(int width,int height,GeographicPoint point,
                                     NormalizedPoint& output,bool wrap) const {
    output={}; // GeoRef::lonLat2xyNormalized initializes all outputs.
    if(width<=0 || height<=0) return false;
    double x=point.longitude,y=point.latitude;
    // Native GeoRefGeotiff::lonLat2xy uses NEGATIVE pixelScale.x for its wrap
    // interval, and shifts at most once, only if it reduces distance to it.
    if(wrap && (data_.model==0 || data_.model==2)) {
        if(data_.scale_count<3 || data_.tiepoint_count<6)
            throw std::invalid_argument("GeoTIFF wrapping requires scale/tiepoint data");
        const auto a=(0-data_.tiepoints[0])*(-double(data_.pixel_scale[0]))+data_.tiepoints[3];
        const auto b=(width-data_.tiepoints[0])*(-double(data_.pixel_scale[0]))+data_.tiepoints[3];
        const auto low=std::min(a,b),high=std::max(a,b);
        if(x>high && std::abs(x-high)>std::abs(x-360-low)) x-=360;
        else if(x<low && std::abs(x-low)>std::abs(x+360-high)) x+=360;
    }
    if(x==std::numeric_limits<double>::infinity()) x=0;
    if(y==std::numeric_limits<double>::infinity()) y=0;
    if(!finite(x,y)) return false;
    if(!geographic_ && !projected_ && data_.scale_count==3 && data_.tiepoint_count==6) {
        const auto& d=data_;
        const auto nx=float((x-(d.tiepoints[3]-d.pixel_scale[0]*d.tiepoints[0]))/d.pixel_scale[0]/width);
        const auto ny=float((y-(d.pixel_scale[1]*d.tiepoints[1]+d.tiepoints[4]))/d.pixel_scale[1]/height+1);
        if(!finite(nx,ny)) return false;
        output={nx,ny,0};return true;
    }
    if(projected_) {
        const auto longitude=x*radians,latitude=y*radians;
        if(std::abs(latitude)-half_pi>1e-12 || std::abs(longitude)>10 ||
           std::abs(std::abs(latitude)-half_pi)<=1e-10) return false;
        x=k_*adjlon(longitude-lon0_);
        if(e_==0) y=k_*std::log(std::tan(latitude*.5+pi/4));
        else {
            const auto sine=std::sin(latitude)*e_;
            const auto ts=std::tan((half_pi-latitude)*.5)/std::pow((1-sine)/(1+sine),e_*.5);
            y=-k_*std::log(ts);
        }
        x=(a_*x+x0_)/to_meter_;y=(a_*y+y0_)/to_meter_;
    }
    if(!model_to_image(x,y)) return false;
    const auto nx=float(x/width),ny=float(1-y/height);
    if(!finite(nx,ny)) return false;
    output={nx,ny,0};return true;
}

bool GeoTiffProjection::from_normalized(int width,int height,NormalizedPoint point,
                                       GeographicPoint& output) const {
    output={};
    if(width<=0 || height<=0) return false;
    if(point.x==std::numeric_limits<float>::infinity()) point.x=0;
    if(point.y==std::numeric_limits<float>::infinity()) point.y=0;
    double x=double(width)*point.x,y=(1-double(point.y))*height;
    if(!image_to_model(x,y)) return false;
    if(!geographic_) {
        // rs2llzGTiff preserves a raw raster-to-model fallback in its outputs
        // even when projection arithmetic fails and its return value is false.
        // Some plugin branches consume coordinates separately from that flag.
        const auto failed_projection=[&](bool raster_ok=false) {
            const double rx=double(width)*point.x,ry=(1-double(point.y))*height;
            if(data_.scale_count==3 && data_.tiepoint_count==6) {
                output.longitude=rx*data_.pixel_scale[0]+data_.tiepoints[3]-data_.pixel_scale[0]*data_.tiepoints[0];
                output.latitude=data_.pixel_scale[1]*data_.tiepoints[1]+data_.tiepoints[4]-ry*data_.pixel_scale[1];
            } else if(data_.transform_count==16) {
                output.longitude=data_.transform[1]*ry+data_.transform[0]*rx+data_.transform[3];
                output.latitude=rx*data_.transform[4]+ry*data_.transform[5]+data_.transform[7];
            }
            return raster_ok;
        };
        if(!projected_) return failed_projection(true);
        x=(to_meter_*x-x0_)/a_;y=(to_meter_*y-y0_)/a_;
        const auto ts=std::exp(-y/k_);
        if(!std::isfinite(ts)) return failed_projection();
        double latitude=half_pi-2*std::atan(ts);
        if(e_!=0) {
            int remaining=15;
            do {
                const auto sine=std::sin(latitude)*e_;
                const auto next=half_pi-2*std::atan(ts*std::pow((1-sine)/(1+sine),e_*.5));
                const auto delta=next-latitude;latitude+=delta;
                if(std::abs(delta)<=1e-10) break;
            } while(--remaining);
            if(remaining==0) return failed_projection();
        }
        x=adjlon(x/k_+lon0_)*degrees;y=latitude*degrees;
        if(!finite(x,y)) return failed_projection();
    }
    if(!finite(x,y)) return false;
    output={x,y,0};return true;
}
} // namespace videlicet::georef

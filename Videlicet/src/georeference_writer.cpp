#include "videlicet/georeference_writer.hpp"
#include "videlicet/unprojected.hpp"
#include "peak_fields.hpp"
#include <stdexcept>
namespace videlicet::georef {
void save_georeference(peak::TagWriter& writer,const scene::Georeference& record) {
    using peak::detail::field;using peak::detail::bytes;
    if(record.type!=0 && record.type!=3 && record.type!=7)
        throw std::invalid_argument("georeference save type not reconstructed");
    writer.begin(0x2300);
    if(record.type==7) {
        const auto d=decode_unprojected(record);writer.begin(0x2a10);
        unsigned token=0x2a08;for(auto v:{d.west,d.east,d.south,d.north})writer.leaf(token++,bytes(v));
        writer.end(0x2a10);
    } else if(record.type==3) {
        const auto d=decode_geotiff(record);
        if(d.scale_count>0 || d.transform_count>0 || d.tiepoint_count>0) {
            writer.begin(0x2500);
            field(writer,0x2501,1.0f);field(writer,0x2502,std::int32_t(488));
            field(writer,0x2503,d.scale_count);field(writer,0x2504,d.transform_count);field(writer,0x2505,d.tiepoint_count);
            const auto array=[&](unsigned token,const auto& values,int count) {
                writer.begin(token);for(int i=0;i<count;++i)writer.data(bytes(values.at(i)));writer.end(token);
            };
            if(d.scale_count>0)array(0x2506,d.pixel_scale,d.scale_count);
            if(d.transform_count>0)array(0x2507,d.transform,d.transform_count);
            if(d.tiepoint_count>0)array(0x2508,d.tiepoints,d.tiepoint_count);
            field(writer,0x2509,d.definition_valid);
            if(d.definition_valid) {
                field(writer,0x250a,d.model);field(writer,0x250b,d.pcs);field(writer,0x250c,d.gcs);
                field(writer,0x250d,d.length_unit);field(writer,0x250e,d.meters_per_unit);
                field(writer,0x250f,d.angle_unit);field(writer,0x2510,d.degrees_per_unit);
                field(writer,0x2511,d.datum);field(writer,0x2512,d.prime_meridian);
                field(writer,0x2513,d.prime_meridian_longitude);field(writer,0x2514,d.ellipsoid);
                field(writer,0x2515,d.semi_major);field(writer,0x2516,d.semi_minor);
                field(writer,0x2517,d.projection_code);field(writer,0x2518,d.projection);
                field(writer,0x2519,d.ct_projection);field(writer,0x251a,d.parameter_count);
                array(0x251b,d.parameters,d.parameter_count);array(0x251c,d.parameter_ids,d.parameter_count);
                field(writer,0x251d,d.map_system);field(writer,0x251e,d.zone);
            }
            writer.end(0x2500);
        }
    }
    writer.end(0x2300);
}
}

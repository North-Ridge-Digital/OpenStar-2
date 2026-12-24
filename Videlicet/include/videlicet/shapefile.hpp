#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

// ESRI Shapefile (.shp) and dBASE (.dbf) readers for the map-overlay
// plugins' source data (3DBorderManager/3DRoadsManager SHPfile).
namespace videlicet::shapefile {
struct Record {
    int shape_type=0; // 0 = null shape (no parts).
    // Bounding box stored in the record header (shapelib SHPObject dfXMin..dfYMax,
    // which the label cutter uses instead of the vertices): xmin,ymin,xmax,ymax.
    std::array<double,4> bounds{};
    // PolyLine/Polygon parts as (x,y) = (longitude,latitude) for geographic .prj.
    std::vector<std::vector<std::array<double,2>>> parts;
};
struct File {
    int shape_type=0;
    std::array<double,4> bounds{}; // xmin,ymin,xmax,ymax
    std::vector<Record> records;
};
// Record offsets come from the .shx index when given: real corpus files
// (i2_coastlines_conus_ak_hi.shp) have unindexed gaps between records.
File parse_shp(const std::vector<std::uint8_t>& bytes,const std::vector<std::uint8_t>* shx=nullptr);
File read_shp(const std::filesystem::path& path); // uses the sibling .shx if present

struct Table {
    std::vector<std::string> fields;
    std::vector<std::vector<std::string>> rows; // values trimmed of pad spaces
};
Table parse_dbf(const std::vector<std::uint8_t>& bytes);
Table read_dbf(const std::filesystem::path& path);
}

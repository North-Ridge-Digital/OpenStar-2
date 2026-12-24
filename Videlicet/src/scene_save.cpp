#include "videlicet/scene_save.hpp"

#include "scene_save/codec.hpp"

#include <fstream>

namespace videlicet::scene_save {

namespace {
template <class T>
T parse(std::span<const std::uint8_t> payload) {
    detail::Io io(payload);
    T value;
    try {
        detail::sync(io, value);
        io.expect_eof();
    } catch (const ParseError& e) {
        throw ParseFailure(e.what(), e.offset, e.path);
    }
    return value;
}
template <class T>
std::vector<std::uint8_t> write(const T& value, const SaveOptions& options) {
    T copy = value;  // the codec functions are symmetric and take mutable references
    detail::Io io(options);
    try {
        detail::sync(io, copy);
    } catch (const ParseError& e) {
        throw ParseFailure(e.what(), e.offset, e.path);
    }
    return io.finish();
}
}  // namespace

doc::SceneDoc parse_scene(std::span<const std::uint8_t> payload) { return parse<doc::SceneDoc>(payload); }
std::vector<std::uint8_t> write_scene(const doc::SceneDoc& scene, const SaveOptions& options) { return write(scene, options); }
doc::GeometryDoc parse_geometry(std::span<const std::uint8_t> payload) { return parse<doc::GeometryDoc>(payload); }
std::vector<std::uint8_t> write_geometry(const doc::GeometryDoc& geometry, const SaveOptions& options) {
    return write(geometry, options);
}

doc::MaterialDoc parse_material(std::span<const std::uint8_t> payload) { return parse<doc::MaterialDoc>(payload); }
std::vector<std::uint8_t> write_material(const doc::MaterialDoc& material) { return write(material, SaveOptions{}); }

double animation_end(const doc::GeometryDoc& geometry, const SaveOptions& options) {
    return detail::animation_end(geometry, &options);
}

double animation_end(const doc::ContainerDoc& container, const SaveOptions& options) {
    return detail::animation_end(container, &options);
}

LoadedScene load_scene_file(std::span<const std::uint8_t> file_bytes) {
    auto file = peak::load(file_bytes);
    if (file.header.kind != "Peak_Scene") throw std::runtime_error("not a Peak_Scene file: " + file.header.kind);
    LoadedScene result;
    result.header = file.header;
    result.scene = parse_scene(file.payload);
    return result;
}

std::vector<std::uint8_t> write_scene_file(const doc::SceneDoc& scene, const peak::Header& header, const SaveOptions& options) {
    return peak::encode_file(header, write_scene(scene, options));
}

void save_scene_file(const std::filesystem::path& path, const doc::SceneDoc& scene, const peak::Header& header, const SaveOptions& options) {
    const auto bytes = write_scene_file(scene, header, options);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("failed to open file: " + path.string());
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    out.close();
    if (!out) throw std::runtime_error("failed to write file: " + path.string());
}

namespace {
peak::Header header_of(std::uint16_t type_id, const char* kind, unsigned compression_level, std::uint16_t reserved) {
    peak::Header h;
    h.type_id = type_id;
    h.kind = kind;
    h.version = "0";
    h.block_size = 102400;
    h.flags = 1u | (compression_level << 8) | (static_cast<std::uint32_t>(reserved) << 16);
    return h;
}
}  // namespace
peak::Header geometry_header(unsigned compression_level, std::uint16_t reserved) { return header_of(4, "Peak_Geom", compression_level, reserved); }
peak::Header material_header(unsigned compression_level, std::uint16_t reserved) { return header_of(6, "Peak_Material", compression_level, reserved); }

peak::Header scene_header(unsigned compression_level, std::uint16_t reserved) {
    peak::Header h;
    h.type_id = 7;
    h.kind = "Peak_Scene";
    h.version = "0";
    h.block_size = 102400;
    h.flags = 1u | (compression_level << 8) | (static_cast<std::uint32_t>(reserved) << 16);
    return h;
}

}  // namespace videlicet::scene_save

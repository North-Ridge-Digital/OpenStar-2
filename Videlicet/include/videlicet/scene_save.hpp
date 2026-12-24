#pragma once
// Scene save: SCENE::Save (006459D0 / 006403A0) reconstructed as a platform-free document codec.
//   parse_scene     payload (decompressed PEAK tag stream)  -> doc::SceneDoc, throws scene_save::ParseFailure
//   write_scene     doc::SceneDoc                           -> payload bytes in the engine's record order
//   load_scene_file / write_scene_file add the PEAK container (header + compression, peak::encode_file)
// No Win32, no OpenGL, no UI.
#include "videlicet/peak.hpp"
#include "videlicet/scene_doc.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace videlicet::scene_save {

// A grammar mismatch while reading: what(), the payload byte offset and the open-token path ("0300 0302 0301 ...").
struct ParseFailure : std::runtime_error {
    std::size_t offset;
    std::string path;
    ParseFailure(const std::string& what, std::size_t at, std::string stack)
        : std::runtime_error(what), offset(at), path(std::move(stack)) {}
};

// Inputs the native writer takes from live engine state rather than from the scene itself.
struct SaveOptions {
    // CONTAINER::Save writes its AN_CONTAINER block only when Get_animation_end != 0, and that end includes the animation of
    // the container's geometry. For a geometry stored as a pool reference (0309) the engine has the pooled geometry loaded;
    // this callback supplies SCENETREE::Get_animation_end of it (nullopt = unknown). Unknown references are treated as
    // animated, i.e. a stored AN_CONTAINER block is kept.
    std::function<std::optional<double>(const std::string& location)> geometry_animation_end;
};

doc::SceneDoc parse_scene(std::span<const std::uint8_t> payload);
std::vector<std::uint8_t> write_scene(const doc::SceneDoc& scene, const SaveOptions& options = {});

// SCENETREE::Get_animation_end of a geometry (AN_GEOMETRY::Get_animation_end 00445DC0): what SaveOptions::geometry_animation_end
// should return for a pooled group geometry.
double animation_end(const doc::GeometryDoc& geometry, const SaveOptions& options = {});
// AN_CONTAINER::Get_animation_end (00430670): what decides whether CONTAINER::Save writes its C07 block.
double animation_end(const doc::ContainerDoc& container, const SaveOptions& options = {});

// A pooled Peak_Geom object: its payload is one GEOMETRY::Save record (004AFC10).
doc::GeometryDoc parse_geometry(std::span<const std::uint8_t> payload);
std::vector<std::uint8_t> write_geometry(const doc::GeometryDoc& geometry, const SaveOptions& options = {});

// A pooled Peak_Material object: its payload is one Material::Save record (005B1970, the `500` block). No native Peak_Material file exists in the mounted pools (the material
// pools are empty); the type id 6 and the name come from the engine's file type table (`Peak_Material`), the record from the scene codec.
doc::MaterialDoc parse_material(std::span<const std::uint8_t> payload);
std::vector<std::uint8_t> write_material(const doc::MaterialDoc& material);
// Headers of the pool files WriteHeader (006BB580) produces: type ids 4 (Peak_Geom, compression Geometries) and 6 (Peak_Material, Materials); the flags word is
// 1 | compression << 8 with the two reserved bytes taken from `reserved` (stack residue in the engine, 0 here).
peak::Header geometry_header(unsigned compression_level, std::uint16_t reserved = 0);
peak::Header material_header(unsigned compression_level, std::uint16_t reserved = 0);

struct LoadedScene {
    peak::Header header;
    doc::SceneDoc scene;
};
// Loads a Peak_Scene file (decompresses with peak::load, then parse_scene).
LoadedScene load_scene_file(std::span<const std::uint8_t> file_bytes);
// Serializes with write_scene and wraps with peak::encode_file. The header carries identity, version and the flags word
// (compression level in byte 1, format 1 in byte 0; the two reserved bytes are uninitialised memory in the engine and are
// kept as given).
std::vector<std::uint8_t> write_scene_file(const doc::SceneDoc& scene, const peak::Header& header, const SaveOptions& options = {});

// SCENE::Save(OTC_String name) 006403A0: creates (or truncates) `path` and writes the scene file. Throws std::runtime_error when
// the file cannot be opened (the native code sets error_code 13, "failed to open file"). The caller chooses the path: nothing
// here knows pool layouts, icons or sidecar files (see docs/SCENE_SAVE_EVIDENCE.md).
void save_scene_file(const std::filesystem::path& path, const doc::SceneDoc& scene, const peak::Header& header,
                     const SaveOptions& options = {});

// Header the engine's WriteHeader (006BB580) produces for Peak_Scene: type id 7, "Peak_Scene", version "0", block 102400,
// flags = 1 | compression << 8; `reserved` stands for the two uninitialised flag bytes.
peak::Header scene_header(unsigned compression_level, std::uint16_t reserved = 0);

}  // namespace videlicet::scene_save

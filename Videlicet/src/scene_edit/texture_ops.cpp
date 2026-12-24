// TEXTURE::command 00669C60: the mapping, environment, quality and image settings of a texture.
// A saved texture holds only the values (docs/SCENE_SAVE_EVIDENCE.md), so commands that act on the loaded PICTURE object (image size, compression lock,
// video sources) are not modelled; they would need the image pool.
#include "videlicet/scene_edit.hpp"

#include "ops.hpp"

#include <algorithm>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

struct NameValue {
    const char* name;
    std::uint32_t value;
};

// SET <NAME> / GET -> NAME for an enumeration stored as an unsigned member
void add_enum(Table<TextureDoc>& t, const std::string& path, std::uint32_t addr, const std::string& usage, std::vector<NameValue> names,
              std::function<std::uint32_t(const TextureDoc&)> get, std::function<void(TextureDoc&, std::uint32_t)> set) {
    t.add(path, "GET", addr, "", "answers the name of the value", [names, get, path](SceneEditor::Impl&, TextureDoc& o, const Record&) -> std::string {
        for (const auto& n : names)
            if (n.value == get(o)) return n.name;
        throw CommandError("error in " + path);
    });
    auto& op = t.add(path, "SET", addr, usage, "sets the member from the name", [names, set, usage](SceneEditor::Impl&, TextureDoc& o, const Record& a) {
        for (const auto& n : names)
            if (a[0] == n.name) {
                set(o, n.value);
                return std::string();
            }
        throw CommandError("Location " + usage + " as parameter");
    });
    op.emit = [names, get](const TextureDoc& o) -> std::optional<std::string> {
        for (const auto& n : names)
            if (n.value == get(o)) return std::string(n.name);
        return std::nullopt;
    };
}

void add_xyz(Table<TextureDoc>& t, const std::string& group, std::uint32_t addr, std::vector<std::pair<std::string, std::function<float&(TextureDoc&)>>> axes) {
    for (const auto& [axis, ref] : axes) {
        auto get = [ref](const TextureDoc& o) { return ref(const_cast<TextureDoc&>(o)); };
        add_real<TextureDoc>(t, group + "*" + axis, addr, "the " + group + " " + axis, get, [ref](TextureDoc& o, double v) { ref(o) = static_cast<float>(v); });
    }
}

Table<TextureDoc> build() {
    using T = TextureDoc;
    Table<T> t("TEXTURE", 0x00669C60);
    add_enum(t, "ENVIRONMENT", 0x00669C60, "ENVIRONMENT needs BLEND, DECAL, MODULATE, ADD or REPLACE",
             {{"BLEND", 3042}, {"DECAL", 8449}, {"MODULATE", 8448}, {"ADD", 260}, {"REPLACE", 7681}}, [](const T& o) { return o.environment; },
             [](T& o, std::uint32_t v) { o.environment = v; });
    add_enum(t, "MAPPING", 0x00669C60, "MAPPING need VERTEX, LINEAR or SPHERE", {{"LINEAR", 1}, {"VERTEX", 2}, {"SPHERE", 3}}, [](const T& o) { return o.vector_type; },
             [](T& o, std::uint32_t v) { o.vector_type = v; });
    add_enum(t, "WRAP", 0x00669C60, "WRAP need CLAMP or REPEAT", {{"CLAMP", 10496}, {"REPEAT", 10497}}, [](const T& o) { return o.wrap; },
             [](T& o, std::uint32_t v) { o.wrap = v; });
    // QUALITY: TEXTURE::set_quality 004813F0 (the picture's quality follows when the texture affects it); the command dereferences the image, so a
    // texture without an image has no QUALITY SET in the engine (it would fault); here that is an error
    add_enum(t, "QUALITY", 0x00669C60, "QUALITY need PIXEL, LINEAR, MIPMAP  SHARPEN or CUBEMAP", {{"PIXEL", 1}, {"LINEAR", 2}, {"MIPMAP", 3}, {"SHARPEN", 4}, {"CUBEMAP", 6}},
             [](const T& o) { return o.quality; }, [](T& o, std::uint32_t v) {
                 if (std::holds_alternative<std::monostate>(o.image)) throw CommandError("TEXTURE holds no IMAGE reference (QUALITY SET acts on the image)");
                 o.quality = v;
             });
    add_enum(t, "OPTIMIZE", 0x00669C60, "OPTIMIZE need QUALITY or MEMORY as parameter", {{"MEMORY", 0}, {"QUALITY", 1}}, [](const T& o) { return o.optimize; },
             [](T& o, std::uint32_t v) { o.optimize = v; });
    add_enum(t, "COMPRESSION", 0x00669C60, "COMPRESSION needs NONE, DXT1, DXT3 or DXT5", {{"NONE", 0}, {"DXT1", 1}, {"DXT3", 2}, {"DXT5", 3}}, [](const T& o) { return o.compression; },
             [](T& o, std::uint32_t v) { o.compression = v; });
    add_enum(t, "COLOR_QUALITY", 0x00669C60, "COLOR_QUALITY need 32 or 16", {{"32", 1}, {"16", 2}}, [](const T& o) { return o.color_quality; },
             [](T& o, std::uint32_t v) { o.color_quality = v; });
    add_enum(t, "EFFECT_TYPE", 0x00669C60, "EFFECT_TYPE need MOSAIC or BLUR", {{"BLUR", 0}, {"MOSAIC", 1}}, [](const T& o) { return o.resolution_type; },
             [](T& o, std::uint32_t v) { o.resolution_type = v; });
    add_enum(t, "COMBINE", 0x00669C60, "COMBINE needs ALPHA or BLEND", {{"ALPHA", 0}, {"BLEND", 1}}, [](const T& o) { return o.image2 ? o.image2->combine : 0u; },
             [](T& o, std::uint32_t v) {
                 if (!o.image2) throw CommandError("TEXTURE holds no IMAGE2 reference");
                 o.image2->combine = v;
             });
    // percent values: stored / 100
    for (const auto& [path, member] : std::vector<std::pair<std::string, std::function<float&(T&)>>>{
             {"EFFECT_VALUE", [](T& o) -> float& { return o.resolution_value; }}, {"SHARPEN_VALUE", [](T& o) -> float& { return o.sharpen_value; }}}) {
        t.add(path, "GET", 0x00669C60, "", "answers the value * 100", [member](SceneEditor::Impl&, T& o, const Record&) { return f6(static_cast<double>(member(o)) * 100.0); });
        auto& op = t.add(path, "SET", 0x00669C60, "<percent>", "member = atof / 100", [member](SceneEditor::Impl&, T& o, const Record& a) {
            member(o) = static_cast<float>(c_atof(a.whole) / 100.0);
            return std::string();
        });
        op.emit = [member](const T& o) -> std::optional<std::string> { return exact_double(static_cast<double>(member(const_cast<T&>(o))) * 100.0); };
    }
    // mapping transform members (POSITION X/Y, ROTATION X/Y/Z, SCALING X/Y, CENTER X/Y); a rotation Z write also sets the duplicate that TEXTURE::Save writes as A0A
    add_xyz(t, "POSITION", 0x00669C60, {{"X", [](T& o) -> float& { return o.map_pos_x; }}, {"Y", [](T& o) -> float& { return o.map_pos_y; }}});
    add_xyz(t, "SCALING", 0x00669C60, {{"X", [](T& o) -> float& { return o.map_scale_x; }}, {"Y", [](T& o) -> float& { return o.map_scale_y; }}});
    add_xyz(t, "CENTER", 0x00669C60, {{"X", [](T& o) -> float& { return o.map_center_x; }}, {"Y", [](T& o) -> float& { return o.map_center_y; }}});
    add_real<T>(t, "ROTATION*X", 0x00669C60, "the mapping rotation x (TEXTURE::set_map_rot_x 00464DF0)", [](const T& o) { return o.map_rot_x; },
                [](T& o, double v) { o.map_rot_x = static_cast<float>(v); });
    add_real<T>(t, "ROTATION*Y", 0x00669C60, "the mapping rotation y (TEXTURE::set_map_rot_y 00464E50)", [](const T& o) { return o.map_rot_y; },
                [](T& o, double v) { o.map_rot_y = static_cast<float>(v); });
    add_real<T>(t, "ROTATION*Z", 0x00669C60, "the mapping rotation z (written twice: A03 and A0A)", [](const T& o) { return o.map_rot_z; },
                [](T& o, double v) { o.map_rot_z = o.map_rot_z2 = static_cast<float>(v); });
    // The composite members: POSITION / SCALING / CENTER take exactly two fields, ROTATION three (TEXTURE::command 00669C60); GET answers them as "%f %f" / "%f %f %f". A
    // rotation Z write also sets the duplicate that TEXTURE::Save writes as A0A.
    const auto pair_op = [&t](const std::string& path, const std::string& error, std::function<float&(T&)> x, std::function<float&(T&)> y) {
        t.add(path, "GET", 0x00669C60, "", "answers \"%f %f\"", [x, y](SceneEditor::Impl&, T& o, const Record&) { return f6(x(o)) + " " + f6(y(o)); });
        t.add(path, "SET", 0x00669C60, "<x> <y>", "sets both members", [x, y, error](SceneEditor::Impl&, T& o, const Record& a) {
            if (a.num_fields() != 2) throw CommandError(error);
            x(o) = static_cast<float>(c_atof(a[1]));
            y(o) = static_cast<float>(c_atof(a[2]));
            return std::string();
        });  // no `emit`: the script generator keeps writing the per axis commands
    };
    pair_op("POSITION", "POSITION SET needs X and Y as parameters", [](T& o) -> float& { return o.map_pos_x; }, [](T& o) -> float& { return o.map_pos_y; });
    pair_op("SCALING", "SCALING SET needs X and Y as parameters", [](T& o) -> float& { return o.map_scale_x; }, [](T& o) -> float& { return o.map_scale_y; });
    pair_op("CENTER", "CENTER SET needs X and Y as parameters", [](T& o) -> float& { return o.map_center_x; }, [](T& o) -> float& { return o.map_center_y; });
    t.add("ROTATION", "GET", 0x00669C60, "", "answers \"%f %f %f\"", [](SceneEditor::Impl&, T& o, const Record&) { return f6(o.map_rot_x) + " " + f6(o.map_rot_y) + " " + f6(o.map_rot_z); });
    t.add("ROTATION", "SET", 0x00669C60, "<x> <y> <z>", "sets the three mapping rotations", [](SceneEditor::Impl&, T& o, const Record& a) {
        if (a.num_fields() == 0) throw CommandError("ROTATION SET needs ROTATION as parameter");
        if (a.num_fields() < 3) throw Unreconstructed("TEXTURE ROTATION SET with fewer than three fields (the engine reads past the arguments)");
        o.map_rot_x = static_cast<float>(c_atof(a[1]));
        o.map_rot_y = static_cast<float>(c_atof(a[2]));
        o.map_rot_z = o.map_rot_z2 = static_cast<float>(c_atof(a[3]));
        return std::string();
    });
    // BLEND_VALUE: blend_factor * 100. The factor is saved only with a second image (A0E); a texture without one holds the constructor's 1.0 (TEXTURE::TEXTURE 00668710)
    t.add("BLEND_VALUE", "GET", 0x00669C60, "", "answers blend_factor * 100", [](SceneEditor::Impl&, T& o, const Record&) { return f6((o.image2 ? static_cast<double>(o.image2->blend_factor) : 1.0) * 100.0); });
    t.add("BLEND_VALUE", "SET", 0x00669C60, "<percent>", "blend_factor = atof / 100", [](SceneEditor::Impl&, T& o, const Record& a) {
        if (!o.image2) throw Unreconstructed("TEXTURE BLEND_VALUE SET without a second image (the factor is a run time member, saved only with IMAGE2)");
        o.image2->blend_factor = static_cast<float>(c_atof(a[0]) / 100.0);
        return std::string();
    });
    // DATA GET (TEXTURE::command 00669C60): the texture editor's whole state in one answer, 28 blank separated items: position x y, rotation x y z, scaling x y, centre x y,
    // effect value * 100, effect type (BLUR / MOSAIC), use_alpha (the run time member, false), blend_factor * 100, mapping, environment, quality, wrap, the image ("IMAGE*<location>"
    // and its name, the last part of the pool location, or "{} {}"), the second image the same way, combine, optimize, compression, the dynamic image flags ("{} {}" or "DYNAMIC YES|NO")
    // twice. A picture that is stored inside the texture (a dynamic image) has no pool location here: not reconstructed.
    t.add("DATA", "GET", 0x00669C60, "", "the texture editor's values", [](SceneEditor::Impl& m, T& o, const Record&) -> std::string {
        std::string s = f6(o.map_pos_x) + " " + f6(o.map_pos_y) + " " + f6(o.map_rot_x) + " " + f6(o.map_rot_y) + " " + f6(o.map_rot_z) + " " + f6(o.map_scale_x) + " " + f6(o.map_scale_y) + " " +
                        f6(o.map_center_x) + " " + f6(o.map_center_y) + " " + f6(static_cast<double>(o.resolution_value) * 100.0) + " ";
        s += o.resolution_type != 0 ? "MOSAIC " : "BLUR ";
        s += "0 " + f6((o.image2 ? static_cast<double>(o.image2->blend_factor) : 1.0) * 100.0) + " ";  // use_alpha, blend
        const auto word = [](std::uint32_t v, std::initializer_list<std::pair<std::uint32_t, const char*>> names, const char* error) -> std::string {
            for (const auto& n : names)
                if (n.first == v) return std::string(n.second) + " ";
            throw CommandError(error);
        };
        s += word(o.vector_type, {{1, "LINEAR"}, {2, "VERTEX"}, {3, "SPHERE"}, {4, "CUBEMAP"}}, "error in MAPPING");
        s += word(o.environment, {{7681, "REPLACE"}, {260, "ADD"}, {3042, "BLEND"}, {8448, "MODULATE"}, {8449, "DECAL"}}, "error in ENVIRONMENT");
        s += word(o.quality, {{1, "PIXEL"}, {2, "LINEAR"}, {3, "MIPMAP"}, {4, "SHARPEN"}, {6, "CUBEMAP"}}, "error in QUALITY");
        s += word(o.wrap, {{10496, "CLAMP"}, {10497, "REPEAT"}}, "error in WRAP");
        const auto image_text = [](const std::string* location) -> std::string {
            if (!location || location->empty()) return "{} {}";
            const std::string full = location->rfind("IMAGE*", 0) == 0 ? *location : "IMAGE*" + *location;
            const auto slash = full.rfind('/');  // Pool::Load 00612xxx: the element name is what follows the last '/' of the location
            const std::string name = slash == std::string::npos ? full.substr(6) : full.substr(slash + 1);
            return full + (name.empty() ? " {}" : " " + name);
        };
        if (std::holds_alternative<PictureDoc>(o.image)) throw Unreconstructed("TEXTURE DATA GET of a picture stored inside the texture (dynamic image: no pool location)");
        s += image_text(std::get_if<std::string>(&o.image)) + " ";
        s += image_text(o.image2 ? &o.image2->name : nullptr) + " ";
        s += (o.image2 && o.image2->combine != 0) ? "BLEND " : "ALPHA ";
        s += o.optimize == 1 ? "QUALITY " : "MEMORY ";
        s += word(o.compression, {{0, "NONE"}, {1, "DXT1"}, {2, "DXT3"}, {3, "DXT5"}}, "error in COMPRESSION");
        // per picture "DYNAMIC YES" (is_db: a pool picture) when m_eDynamicImage != none, else "{} {}" (SceneConfig::pool_image_dynamic says which pool pictures are dynamic)
        const auto dynamic = [&](const std::string* location) -> std::string {
            if (!location || location->empty() || !m.config.pool_image_dynamic) return "{} {} ";
            const auto type = m.config.pool_image_dynamic(*location);
            return type && *type != 0 ? "DYNAMIC YES " : "{} {} ";
        };
        s += dynamic(std::get_if<std::string>(&o.image));
        s += dynamic(o.image2 ? &o.image2->name : nullptr);
        return s;
    });
    // INVALID_BUTTONS GET: the quality / optimize buttons the editor must disable. Without an image "ALL"; with one: nothing, plus, when a second image exists, " PIXEL MIPMAP
    // SHARPEN" for the BLEND combine and "MEMORY QUALITY " with optimize forced to MEMORY (TEXTURE::set_optimize 005E59E0: this GET changes the texture)
    t.add("INVALID_BUTTONS", "GET", 0x00669C60, "", "ALL, or the disabled buttons", [](SceneEditor::Impl&, T& o, const Record&) -> std::string {
        if (std::holds_alternative<std::monostate>(o.image)) return "ALL";
        std::string s;
        if (o.image2 && o.image2->combine == 1) s += " PIXEL MIPMAP SHARPEN";
        if (o.image2) {
            o.optimize = 0;
            s += "MEMORY QUALITY ";
        }
        return s;
    });
    // COMPRESSION_LOCK GET: "NO" without an image, else "YES" when the picture does not allow a change of compression (PICTURE::m_bChangeCompression, a property of the loaded
    // picture file: false once the file stored a compression mode other than 4, 5BB440). The loaded picture comes from the engine's probe (SceneConfig::picture_probe).
    t.add("COMPRESSION_LOCK", "GET", 0x00669C60, "", "NO without an image", [](SceneEditor::Impl& impl, T& o, const Record&) -> std::string {
        if (std::holds_alternative<std::monostate>(o.image)) return "NO";
        const auto* name = std::get_if<std::string>(&o.image);
        if (!name || !impl.config.picture_probe) throw Unreconstructed("TEXTURE COMPRESSION_LOCK GET of a picture (PICTURE::m_bChangeCompression is set when the picture file is loaded)");
        const auto picture = impl.config.picture_probe(*name);
        if (!picture) throw Unreconstructed("TEXTURE COMPRESSION_LOCK GET: the picture <" + *name + "> is not in the pool");
        return picture->compression_locked ? "YES" : "NO";
    });
    // INFO GET: "0 0 0" without an image, else "<width> <height> <memory>" of the loaded picture: PICTURE::get_width / get_height and Texturemanager::get_memory_usage_for_image
    // 00670F50, the size the manager recorded when it defined the picture's texture (0 for a picture without a texture handle). The memory is only known to an engine that drew the picture.
    // Traced for a later port (2026-12-18): TEXTURE::draw 00668B20 -> Texturemanager::Define_Texture 00671560 (the result picture, the texture's get_quality /
    // get_color_quality) -> Texhandle::calculate_size 0066ED10. Uncompressed (or no capability 10): _calculate_size 0066EC20 of the texture size, each side at least 64,
    // bytes per format (RGB 3, RGBA 4, LUMINANCE 1, LUMINANCE_ALPHA 2; color quality 2: RGB / RGBA as 2; others 0), then always rounded to (n / 16384 + 1) * 16384 (its
    // gr_type test is true for every value); quality 3 / 4 add the mip levels (the long side halved while >= 32, the short side halved down to 1). The texture size is
    // PICTURE::get_texture_width / height 005B43B0 / 005B4470: m_iCurrentOptimize 2 (PICTURE::set_optimize 005B4EC0 with capability 11, non power of two textures) the
    // original size, 1 the next power of two; Define_Texture halves both above gp_SYSTEM->max_texture_size. Compressed with capability 10: the driver's
    // GL_TEXTURE_COMPRESSED_IMAGE_SIZE of each level. The capabilities, max_texture_size and the moment the texture is defined depend on the unit's graphics board.
    t.add("INFO", "GET", 0x00669C60, "", "0 0 0 without an image", [](SceneEditor::Impl& impl, T& o, const Record&) -> std::string {
        if (std::holds_alternative<std::monostate>(o.image)) return "0 0 0";
        const auto* name = std::get_if<std::string>(&o.image);
        if (!name || !impl.config.picture_probe) throw Unreconstructed("TEXTURE INFO GET of a picture (width / height / Texturemanager::get_memory_usage_for_image need the loaded picture)");
        const auto picture = impl.config.picture_probe(*name);
        if (!picture) throw Unreconstructed("TEXTURE INFO GET: the picture <" + *name + "> is not in the pool");
        if (!picture->texture_bytes) throw Unreconstructed("TEXTURE INFO GET of a picture (Texturemanager::get_memory_usage_for_image 00670F50 answers the size of the picture's texture, which only the live engine's frame defines)");
        return std::to_string(picture->width) + " " + std::to_string(picture->height) + " " + std::to_string(*picture->texture_bytes);
    });
    // IMAGE2: GET answers "IMAGE*<location>" or an empty answer, SET takes a pool image (a texture whose image is a video source takes none; the image must exist in the pool, not
    // checked here, like IMAGE SET), RESET removes it. combine and the blend factor of a second image that is set again start from the constructor's values.
    t.add("IMAGE2", "GET", 0x00669C60, "", "answers IMAGE*<location> of the second image, empty without one", [](SceneEditor::Impl&, T& o, const Record&) -> std::string {
        return o.image2 ? (o.image2->name.rfind("IMAGE*", 0) == 0 ? o.image2->name : "IMAGE*" + o.image2->name) : std::string();
    });
    t.add("IMAGE2", "SET", 0x00669C60, "IMAGE*<pool location>", "image2 = the pool image at the location", [](SceneEditor::Impl& impl, T& o, const Record& a) {
        if (a.num_fields() == 0) throw CommandError("IMAGE2 SET needs the IMAGE as parameter");
        if (std::holds_alternative<std::monostate>(o.image)) throw CommandError("TEXTURE holds no IMAGE reference");
        if (const auto* name = std::get_if<std::string>(&o.image); name && name->rfind("BUILT_IN*IMAGE*", 0) == 0) return std::string();  // video_string set: the engine returns silently
        if (impl.config.pool_object) impl.config.pool_object(a[0]);  // root_get_object_for_location (00669C60 path at IMAGE2): loads the image into the pool
        if (!o.image2) o.image2 = TextureDoc::Second{a[0], 0, 1.0f};
        else o.image2->name = a[0];
        return std::string();
    });
    t.add("IMAGE2", "RESET", 0x00669C60, "", "removes the second image", [](SceneEditor::Impl&, T& o, const Record&) {
        o.image2.reset();
        return std::string();
    });
    // IMAGE: SET stores the pool location of the image (TEXTURE::set_image 00669930 swaps the PICTURE reference; the quality, optimize, colour quality and
    // compression the texture had are re-applied to the new image, so the texture's own values do not change)
    t.add("IMAGE", "GET", 0x00669C60, "", "answers IMAGE*<location> of the image", [](SceneEditor::Impl&, T& o, const Record&) -> std::string {
        if (std::holds_alternative<std::string>(o.image)) return std::get<std::string>(o.image);
        return " ";
    });
    {
        auto& op = t.add("IMAGE", "SET", 0x00669C60, "IMAGE*<pool location>", "image = the pool image at the location (stored as the location text, the document keeps references)",
                         [](SceneEditor::Impl& impl, T& o, const Record& a) {
                             if (a[0].empty()) throw CommandError("IMAGE SET needs the IMAGE as parameter");
                             // root_get_object_for_location (TEXTURE::command 00669C60): the pool image is found and loaded into the pool. Its fallbacks
                             // (Imagepool::Search_for_image_file 005D1470, "image location invalid") are not reconstructed: an unknown location is stored as before.
                             if (impl.config.pool_object) impl.config.pool_object(a[0]);
                             o.image = a[0];
                             return std::string();
                         });
        op.emit = [](const T& o) -> std::optional<std::string> {
            if (std::holds_alternative<std::string>(o.image)) return std::get<std::string>(o.image);
            return std::nullopt;
        };
    }
    t.add("IMAGE", "RESET", 0x00669C60, "", "removes the image", [](SceneEditor::Impl&, T& o, const Record&) {
        o.image = std::monostate{};
        return std::string();
    });
    return t;
}

}  // namespace

const Table<TextureDoc>& texture_table() {
    static const Table<TextureDoc> table = build();
    return table;
}

// TEXTURE::command 00669C60 compares the location word with its own words in turn; any other word ends in "invalid command" (the Texture editor's ANISOTROPY SET
// is one: the command has no such word)
std::string run_texture_command(SceneEditor::Impl& m, TextureDoc& t, const Record& location, std::size_t at, const std::string& verb, const Record& args) {
    static const char* const words[] = {"OBJECT_TYPE", "DATA", "COMPRESSION_LOCK", "ANIMATION", "IMAGE", "IMAGE2", "COMBINE", "BLEND_VALUE", "EFFECT_VALUE",
                                        "SHARPEN_VALUE", "EFFECT_TYPE", "USE_ALPHA", "ENVIRONMENT", "MAPPING", "QUALITY", "OPTIMIZE", "COMPRESSION", "COLOR_QUALITY",
                                        "WRAP", "POSITION", "ROTATION", "SCALING", "CENTER", "INVALID_BUTTONS", "INFO", "REFERENCE"};
    if (at < location.fields.size() && std::find(std::begin(words), std::end(words), location.fields[at]) == std::end(words)) throw CommandError("invalid command");
    if (at < location.fields.size() && location.fields[at] == "REFERENCE") {
        // TEXTURE::command 00669C60 REFERENCE (the dynamic texture editor, dyna_texture_editor.itk 879 / 1421): only for a dynamic image (m_eDynamicImage != none).
        // GET answers YES for a pool image, NO for one held in the scene; SET NO copies a pool image into a new scene image named "Dynamic" (Pool::Create)
        const auto* picture = std::get_if<PictureDoc>(&t.image);
        if (const auto* pooled = std::get_if<std::string>(&t.image)) {
            const auto type = m.config.pool_image_dynamic ? m.config.pool_image_dynamic(*pooled) : std::nullopt;
            if (!type) throw Unreconstructed("TEXTURE REFERENCE of a pool image whose picture the pool cannot read is not reconstructed");
            if (*type == 0) throw CommandError("No image or image is not dynmaic");
            if (verb == "SET" && args.num_fields() > 0 && args[0] == "NO")
                throw Unreconstructed("TEXTURE REFERENCE SET NO of a pool picture (a copy named \"Dynamic\" held in the scene: Pool::Create, PICTURE::operator=) is not reconstructed");
            if (verb == "GET") return "YES";  // is_db: the texture's picture is the pool's
            throw CommandError("Location REFERENCE needs command SET or GET");
        }
        // dynamic_type 0 is taken as dynamicImageNone (INFERRED from the enum's first value)
        if (!picture || !picture->dynamic_type || *picture->dynamic_type == 0) throw CommandError("No image or image is not dynmaic");
        if (verb == "SET" && !args.fields.empty() && args[0] == "NO") throw CommandError("Image is not in data base ");
        if (verb == "GET") return "NO";
        throw CommandError("Location REFERENCE needs command SET or GET");
    }
    return texture_table().run(m, t, location, at, verb, args);
}

}  // namespace videlicet::scene_edit

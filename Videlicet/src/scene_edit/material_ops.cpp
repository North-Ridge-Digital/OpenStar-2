// Material::command 005B1C40 and Color::command 005B1250: the colour members of a material.
#include "videlicet/scene_edit.hpp"

#include "ops.hpp"

#include <algorithm>

namespace videlicet::scene_edit {

using namespace doc;

namespace {

// Material::update_color 005B1820: color = max(diffuse, emission, ambient * 0.2) per channel (doubles, stored as float)
void update_color(MaterialDoc& m) {
    const auto pick = [](float diffuse, float emission, float ambient) {
        double v = std::fmax(static_cast<double>(diffuse), static_cast<double>(emission));
        return static_cast<float>(std::fmax(static_cast<double>(ambient) * 0.2000000029802322, v));
    };
    m.color = {pick(m.diffuse.x, m.emission.x, m.ambient.x), pick(m.diffuse.y, m.emission.y, m.ambient.y), pick(m.diffuse.z, m.emission.z, m.ambient.z)};
}

// Material::update_material 005B1640: ambient = min(color * 0.2, 1), diffuse = min(color * 0.8, 1), specular = emission = 0
void update_material(MaterialDoc& m) {
    const auto lim = [](double v) { return static_cast<float>(v <= 1.0 ? v : 1.0); };
    m.ambient = {lim(m.color.x * 0.2000000029802322), lim(m.color.y * 0.2000000029802322), lim(m.color.z * 0.2000000029802322)};
    m.diffuse = {lim(m.color.x * 0.800000011920929), lim(m.color.y * 0.800000011920929), lim(m.color.z * 0.800000011920929)};
    m.specular = {0, 0, 0};
    m.emission = {0, 0, 0};
}

std::string color_answer(const Vec3& c, float alpha = 1.0f) { return f6(c.x) + " " + f6(c.y) + " " + f6(c.z) + " " + f6(alpha); }

// Color::command: SET / SET_RGB need at least three fields (a fourth is the alpha, which a saved material does not keep)
void add_color(Table<MaterialDoc>& t, const std::string& path, std::function<Vec3&(MaterialDoc&)> member, std::function<const Vec3&(const MaterialDoc&)> get,
               std::function<void(MaterialDoc&)> after) {
    t.add(path, "GET", 0x005B1250, "", "answers \"r g b a\"", [get](SceneEditor::Impl&, MaterialDoc& m, const Record&) { return color_answer(get(m)); });
    t.add(path, "GET_RGB", 0x005B1250, "", "answers \"r g b a\"", [get](SceneEditor::Impl&, MaterialDoc& m, const Record&) { return color_answer(get(m)); });
    for (const char* verb : {"SET", "SET_RGB"}) {
        auto& op = t.add(path, verb, 0x005B1250, "<r> <g> <b> [<a>]", "sets the colour, then Material::update_color / update_material",
                         [member, after](SceneEditor::Impl&, MaterialDoc& m, const Record& a) {
                             if (a.num_fields() < 3) throw CommandError("SET/SET_RGB needs three floats");
                             member(m) = {static_cast<float>(c_atof(a[1])), static_cast<float>(c_atof(a[2])), static_cast<float>(c_atof(a[3]))};
                             after(m);
                             return std::string();
                         });
        if (std::string(verb) == "SET")
            op.emit = [get](const MaterialDoc& m) -> std::optional<std::string> {
                const Vec3& c = get(m);
                return exact_float(c.x) + " " + exact_float(c.y) + " " + exact_float(c.z);
            };
    }
}

Table<MaterialDoc> build() {
    Table<MaterialDoc> t("MATERIAL", 0x005B1C40);
    add_color(t, "COLOR", [](MaterialDoc& m) -> Vec3& { return m.color; }, [](const MaterialDoc& m) -> const Vec3& { return m.color; }, [](MaterialDoc& m) { update_material(m); });
    add_color(t, "AMBIENT", [](MaterialDoc& m) -> Vec3& { return m.ambient; }, [](const MaterialDoc& m) -> const Vec3& { return m.ambient; }, [](MaterialDoc& m) { update_color(m); });
    add_color(t, "DIFFUSE", [](MaterialDoc& m) -> Vec3& { return m.diffuse; }, [](const MaterialDoc& m) -> const Vec3& { return m.diffuse; }, [](MaterialDoc& m) { update_color(m); });
    add_color(t, "SPECULAR", [](MaterialDoc& m) -> Vec3& { return m.specular; }, [](const MaterialDoc& m) -> const Vec3& { return m.specular; }, [](MaterialDoc& m) { update_color(m); });
    add_color(t, "EMISSION", [](MaterialDoc& m) -> Vec3& { return m.emission; }, [](const MaterialDoc& m) -> const Vec3& { return m.emission; }, [](MaterialDoc& m) { update_color(m); });
    // DATA GET (Material::command 005B1C40, location DATA): "%f" x 12 (ambient, diffuse, specular, emission rgb), shininess / 1.28 and alpha * 100 as "%f", enlighted as "%d";
    // the material editor reads its widgets from it
    t.add("DATA", "GET", 0x005B1C40, "", "ambient, diffuse, specular, emission (rgb each), shininess / 1.28, alpha * 100, enlighted", [](SceneEditor::Impl&, MaterialDoc& m, const Record&) {
        std::string s;
        for (const Vec3* c : {&m.ambient, &m.diffuse, &m.specular, &m.emission}) s += f6(c->x) + " " + f6(c->y) + " " + f6(c->z) + " ";
        return s + f6(static_cast<double>(m.shininess) / 1.28) + " " + f6(static_cast<double>(m.alpha) * 100.0) + " " + std::to_string(m.enlighted ? 1 : 0);
    });
    // SHININESS: stored * 1.28, answered / 1.28; ALPHA: percent. Both need exactly one field.
    t.add("SHININESS", "GET", 0x005B1C40, "", "answers shininess / 1.28", [](SceneEditor::Impl&, MaterialDoc& m, const Record&) { return f6(static_cast<double>(m.shininess) / 1.28); });
    {
        auto& op = t.add("SHININESS", "SET", 0x005B1C40, "<float>", "m_shininess = atof * 1.28", [](SceneEditor::Impl&, MaterialDoc& m, const Record& a) {
            if (a.num_fields() != 1) throw CommandError("SHININESS SET needs one float");
            m.shininess = static_cast<float>(c_atof(a[1]) * 1.28);
            return std::string();
        });
        op.emit = [](const MaterialDoc& m) -> std::optional<std::string> { return exact_double(static_cast<double>(m.shininess) / 1.28); };
    }
    t.add("ALPHA", "GET", 0x005B1C40, "", "answers alpha * 100", [](SceneEditor::Impl&, MaterialDoc& m, const Record&) { return f6(static_cast<double>(m.alpha) * 100.0); });
    {
        auto& op = t.add("ALPHA", "SET", 0x005B1C40, "<percent>", "m_alpha = atof / 100", [](SceneEditor::Impl&, MaterialDoc& m, const Record& a) {
            if (a.num_fields() != 1) throw CommandError("ALPHA SET needs one float");
            m.alpha = static_cast<float>(c_atof(a[1]) / 100.0);
            return std::string();
        });
        op.emit = [](const MaterialDoc& m) -> std::optional<std::string> { return exact_double(static_cast<double>(m.alpha) * 100.0); };
    }
    t.add("ENLIGHTED", "GET", 0x005B1C40, "", "1 or 0", [](SceneEditor::Impl&, MaterialDoc& m, const Record&) { return std::string(m.enlighted ? "1" : "0"); });
    {
        auto& op = t.add("ENLIGHTED", "SET", 0x005B1C40, "0|1", "m_enlighted = atoi != 0, then update_color", [](SceneEditor::Impl&, MaterialDoc& m, const Record& a) {
            m.enlighted = Flag(c_atoi(a[0]) != 0);
            update_color(m);
            return std::string();
        });
        op.emit = [](const MaterialDoc& m) -> std::optional<std::string> { return std::string(m.enlighted ? "1" : "0"); };
    }
    // Material::command 005B1C40: OBJECT_TYPE, DATA, AMBIENT, DIFFUSE, SPECULAR, EMISSION, COLOR, SHININESS, ALPHA, ENLIGHTED, ANIMATION; anything else is "invalid command"
    t.native_words({"OBJECT_TYPE", "DATA", "AMBIENT", "DIFFUSE", "SPECULAR", "EMISSION", "COLOR", "SHININESS", "ALPHA", "ENLIGHTED", "ANIMATION"},
                   [](const std::string&) { return std::string("invalid command"); });
    return t;
}

}  // namespace

const Table<MaterialDoc>& material_table() {
    static const Table<MaterialDoc> table = build();
    return table;
}

}  // namespace videlicet::scene_edit

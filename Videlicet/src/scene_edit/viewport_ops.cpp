// What the render window's mouse handlers (SCENE_EDITOR::OnXButtonDown 0064CD70, OnMouseMove 0064C150, select_container 0064D990, move_container 0064DEC0,
// Rendercamera::set_em_* 0061E0C0 ... 00624570) read from and write to the scene directly. docs/ARTIST_VIEWPORT.md.
#include "videlicet/scene_edit.hpp"

#include "model.hpp"

namespace videlicet::scene_edit {

namespace {
void walk(const std::vector<EditNode>& nodes, int parent, const std::string& prefix, bool parent_locked, bool parent_shown, std::vector<SceneEditor::ViewportContainer>& out) {
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const auto& node = nodes[i];
        const auto& container = view(node);
        SceneEditor::ViewportContainer row;
        row.number = node.id;
        row.parent = parent;
        row.path = prefix + (prefix.empty() ? "" : "/") + std::to_string(i + 1);
        row.name = container.name;
        row.position = container.transformation.position.pos;
        row.rotation = container.transformation.rotation.rot;
        row.scaling = container.transformation.scaling.scale;
        row.center = container.transformation.center;
        row.reverse_rotation_order = container.rotation_order != 0;  // CONTAINER 34E, read by the render model as reverse_rotation_order
        row.locked = parent_locked || container.locked != 0;
        row.position_animated = container.transformation.position.animation.has_value();
        row.has_geometry = container.geometry.has_value() && container.geometry->active != 0;
        row.shown = parent_shown && container.active != 0;
        row.has_children = !node.children.empty();
        const int index = static_cast<int>(out.size());
        const std::string path = row.path;
        const bool locked = row.locked, shown = row.shown;
        out.push_back(std::move(row));
        walk(node.children, index, path, locked, shown, out);
    }
}
}  // namespace

std::vector<SceneEditor::ViewportContainer> SceneEditor::viewport_containers() const {
    std::vector<ViewportContainer> out;
    walk(impl_->state.roots, -1, "", false, true, out);
    return out;
}

std::optional<SceneEditor::ContainerGeometry> SceneEditor::container_geometry(std::uint32_t number) const {
    const EditNode* node = impl_->find_by_id(number);
    if (!node) return std::nullopt;
    const auto& slot = view(*node).geometry;
    if (!slot) return std::nullopt;
    ContainerGeometry out;
    if (std::holds_alternative<std::string>(slot->object)) {
        // the scene files hold the whole location ("GEOM*domestic/icons/x/y"); the pool location is what follows the prefix
        const std::string& stored = std::get<std::string>(slot->object);
        out.pool_location = stored.rfind("GEOM*", 0) == 0 ? stored.substr(5) : stored;
    }
    else out.inline_geometry = std::get<doc::GeometryDoc>(slot->object);
    return out;
}

std::optional<SceneEditor::ViewportCamera> SceneEditor::viewport_camera(std::size_t index) const {
    if (index >= impl_->state.scene.cameras.size()) return std::nullopt;
    const auto& cam = impl_->state.scene.cameras[index];
    ViewportCamera out;
    out.position = cam.pos.pos;
    out.direction = cam.direction.pos;
    out.tilt = cam.tilt;
    out.pan = cam.pan;
    out.twist = cam.twist;
    out.fovy = cam.fovy;
    out.locked = static_cast<bool>(cam.locked);
    return out;
}

bool SceneEditor::set_viewport_camera(std::size_t index, const ViewportCamera& camera) {
    if (index >= impl_->state.scene.cameras.size()) return false;
    auto& cam = impl_->state.scene.cameras[index];
    cam.pos.pos = camera.position;
    cam.direction.pos = camera.direction;
    cam.tilt = camera.tilt;
    cam.pan = camera.pan;
    cam.twist = camera.twist;
    cam.fovy = camera.fovy;
    return true;
}

}  // namespace videlicet::scene_edit

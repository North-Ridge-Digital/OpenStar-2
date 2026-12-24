// Distribution of the `clock_loop` byte of every text geometry of a unit (GEOM_TEXT::GEOM_TEXT leaves the bool uninitialised; `CLOCK*LOOP SET` stores atoi != 0, so only
// the values 0 and 1 are reachable by a command). Read-only. Usage: scene_clockloop_census <scene-root>
#include "videlicet/scene_save.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

namespace fs = std::filesystem;
using namespace videlicet;

namespace {
std::map<int, int> values;
void walk(const std::vector<doc::ContainerNode>& nodes) {
    for (const auto& n : nodes) {
        const auto& g = n.container.geometry;
        if (g && std::holds_alternative<doc::GeometryDoc>(g->object)) {
            const auto& geo = std::get<doc::GeometryDoc>(g->object);
            if (std::holds_alternative<doc::GeomText>(geo.data)) ++values[std::get<doc::GeomText>(geo.data).clock_loop.byte];
        }
        walk(n.children);
    }
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    for (const auto& e : fs::recursive_directory_iterator(argv[1])) {
        if (!e.is_regular_file() || e.path().extension() != ".peak") continue;
        std::ifstream in(e.path(), std::ios::binary);
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        try {
            walk(scene_save::load_scene_file(bytes).scene.tree.roots);
        } catch (const std::exception&) {
        }
    }
    int total = 0;
    for (const auto& [v, n] : values) total += n;
    std::cout << total << " text geometries\n";
    for (const auto& [v, n] : values) std::cout << "  0x" << std::hex << v << std::dec << ": " << n << "\n";
    return 0;
}

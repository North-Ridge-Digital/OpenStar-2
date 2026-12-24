// A5b corpus proof of the live pose: an engine-saved scene is opened as an editing session, the stage is shown at a time T (every director, the editors' render model),
// the pose is written into the document the way Engine::editor_playback does (write_editor_live_pose), and the document is compared with the file as the engine saved it.
// For the T that fits best the difference list is empty when the engine saved the scene after the same SHOW.
//
//   live_pose_replay <scene.peak> <viz_cfg.txt> [--max-seconds S] [--list N]
//
// Prints: members changed at T = 0, the best T (a multiple of the field period 1001/60000 s), the number of differing fields there, and the first differences.
#include "editor_live_pose.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/runtime.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace videlicet;

namespace {
std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), {});
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    double max_seconds = 12.0;
    std::size_t list = 6;
    for (int i = 3; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--max-seconds") max_seconds = std::stod(argv[i + 1]);
        if (std::string(argv[i]) == "--list") list = std::stoul(argv[i + 1]);
    }
    bool timing = false;
    for (int i = 3; i < argc; ++i) if (std::string(argv[i]) == "--time") timing = true;
    const auto bytes_text = read_file(argv[1]);
    const std::vector<std::uint8_t> bytes(bytes_text.begin(), bytes_text.end());
    const auto loaded = scene_save::load_scene_file(bytes);
    const auto config = scene_edit::SceneConfig::from_viz_cfg(read_file(argv[2]));
    // engine-fidelity: the engine's field period is the float VID_refresh_rate of Set_Output 005661C0 (0.016683349f for the 59.94 systems), not 1001/60000; --period 0.016683349 uses it
    double field = 1001.0 / 60000.0;
    for (int i = 3; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--period") field = static_cast<double>(std::stof(argv[i + 1]));
    if (timing) {  // cost of the bridge per call (what every engine field tick and every STAGE command of the editors pays): 60 calls on a posed view
        auto session = scene_edit::SceneEditor::from_document(loaded.scene, config, "t/replay");
        peak::File file;
        file.header = scene_edit::scene_file_header(1, 0);
        file.payload = session.payload();
        runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
        view.configure_playback(1001.0 / 60000.0);
        for (std::size_t d = 0; d < view.directors().size(); ++d) view.show_director(d, 1.0);
        write_editor_live_pose(session, view);
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 60; ++i) write_editor_live_pose(session, view);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 60;
        std::cout << argv[1] << ": " << ms << " ms per write_editor_live_pose\n";
        return 0;
    }    std::size_t best_count = ~std::size_t(0), zero_count = 0;
    double best_t = 0;
    std::vector<std::string> best_diff;
    for (double t = 0; t <= max_seconds; t += field) {
        auto session = scene_edit::SceneEditor::from_document(loaded.scene, config, "t/replay");
        peak::File file;
        file.header = scene_edit::scene_file_header(1, 0);
        file.payload = session.payload();
        runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
        view.configure_playback(field);
        for (std::size_t d = 0; d < view.directors().size(); ++d) view.show_director(d, t);
        write_editor_live_pose(session, view);
        const auto diff = scene_edit::diff_documents(loaded.scene, session.document(), 2000);
        if (t == 0) zero_count = diff.size();
        if (diff.size() < best_count) {
            best_count = diff.size();
            best_t = t;
            best_diff = diff;
        }
        if (best_count == 0) break;
    }
    // directors beyond the first (a looping director has its own clock): the first one stays at the best time, the others are searched separately
    std::size_t directors = 0;
    {
        auto session = scene_edit::SceneEditor::from_document(loaded.scene, config, "t/replay");
        peak::File file;
        file.header = scene_edit::scene_file_header(1, 0);
        file.payload = session.payload();
        directors = runtime::Instance(scene::read(file, peak::parse_tags(file.payload))).directors().size();
    }
    std::size_t second_count = best_count;
    double second_t = best_t;
    if (directors > 1 && best_count > 0) {
        for (double t2 = 0; t2 <= max_seconds && second_count > 0; t2 += field) {
            auto session = scene_edit::SceneEditor::from_document(loaded.scene, config, "t/replay");
            peak::File file;
            file.header = scene_edit::scene_file_header(1, 0);
            file.payload = session.payload();
            runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
            view.configure_playback(field);
            view.show_director(0, best_t);
            for (std::size_t d = 1; d < view.directors().size(); ++d) view.show_director(d, t2);
            write_editor_live_pose(session, view);
            const auto diff = scene_edit::diff_documents(loaded.scene, session.document(), 2000);
            if (diff.size() < second_count) {
                second_count = diff.size();
                second_t = t2;
            }
        }
        std::cout << "  " << directors << " directors: the first at " << best_t << " s, the others at " << second_t << " s: " << second_count << " differing fields\n";
    }
    // engine-fidelity: every director has its own clock (a SHOW runs per director; a looping director is started later or paused on its own), so the fields of a director only depend on
    // that director's time. Search each director's time on its own with the others held at their best time, twice around.
    if (directors > 1 && best_count > 0) {
        std::vector<double> times(directors, best_t);
        const auto trial = [&](const std::vector<double>& ts) {
            auto session = scene_edit::SceneEditor::from_document(loaded.scene, config, "t/replay");
            peak::File file;
            file.header = scene_edit::scene_file_header(1, 0);
            file.payload = session.payload();
            runtime::Instance view(scene::read(file, peak::parse_tags(file.payload)));
            view.configure_playback(field);
            for (std::size_t d = 0; d < view.directors().size(); ++d) view.show_director(d, ts[d]);
            write_editor_live_pose(session, view);
            return scene_edit::diff_documents(loaded.scene, session.document(), 2000);
        };
        std::size_t count = trial(times).size();
        std::vector<std::string> final_diff;
        for (int round = 0; round < 2; ++round)
            for (std::size_t d = 0; d < directors && count > 0; ++d) {
                double d_best = times[d];
                for (double t = 0; t <= max_seconds && count > 0; t += field) {
                    auto ts = times;
                    ts[d] = t;
                    const auto diff = trial(ts);
                    if (diff.size() < count) {
                        count = diff.size();
                        d_best = t;
                        final_diff = diff;
                    }
                }
                times[d] = d_best;
            }
        std::cout << "  independent director clocks:";
        for (std::size_t d = 0; d < directors; ++d) std::cout << " [" << d << "] " << times[d] << " s (" << static_cast<long>(times[d] / field + 0.5) << " fields)";
        std::cout << ": " << count << " differing fields\n";
        for (std::size_t i = 0; i < final_diff.size() && i < list; ++i) std::cout << "    " << final_diff[i] << "\n";
    }
    std::cout << argv[1] << ": differing fields at T=0: " << zero_count << "; best T = " << best_t << " s (" << static_cast<long>(best_t / field + 0.5) << " fields): " << best_count << "\n";
    for (std::size_t i = 0; i < best_diff.size() && i < list; ++i) std::cout << "  " << best_diff[i] << "\n";
    return 0;
}

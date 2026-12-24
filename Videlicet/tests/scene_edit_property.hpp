#pragma once
// Random edit / undo / redo sequences over a SceneEditor, shared by tests/scene_edit_tests.cpp (synthetic and proof scenes) and tests/recon/scene_edit_property.cpp (corpus
// scenes). `S` is the scene prefix of the commands, `SCENE*<location>`. Every position of the undo ring must give back the payload recorded when it was reached; undo-all
// restores the starting bytes exactly and redo-all the last state. Failures name the seed.
#include "videlicet/scene_edit.hpp"

#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace scene_edit_property {

using namespace videlicet;
using namespace videlicet::scene_edit;
using Bytes = std::vector<std::uint8_t>;
struct Rng {
    std::mt19937 g;
    explicit Rng(unsigned seed) : g(seed) {}
    int below(int n) { return static_cast<int>(g() % static_cast<unsigned>(n)); }
    double real(double lo, double hi) { return lo + (hi - lo) * (static_cast<double>(g() % 100000) / 100000.0); }
};

void collect_paths(const std::vector<doc::ContainerNode>& nodes, const std::string& parent, std::vector<std::string>& out) {
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const std::string p = parent.empty() ? std::to_string(i + 1) : parent + "/" + std::to_string(i + 1);
        out.push_back(p);
        collect_paths(nodes[i].children, p, out);
    }
}

// one random command line for the current document (valid and invalid ones)
std::string random_command(Rng& r, SceneEditor& ed, const std::string& S) {
    std::vector<std::string> paths;
    collect_paths(ed.document().tree.roots, "", paths);
    const auto pick = [&]() { return paths[static_cast<std::size_t>(r.below(static_cast<int>(paths.size())))]; };
    if (paths.empty()) return r.below(5) == 0 ? "bogus" : S + "*TREE ADD";
    const std::string c = S + "*TREE*" + pick();
    static const char* const where[] = {"RIGHT", "BOTTOM", "TOP"};
    switch (r.below(28)) {
        case 0: return c + " ADD " + where[r.below(3)];
        case 1: return c + "*NAME SET n" + std::to_string(r.below(1000));
        case 2: return c + "*TRANSFORMATION*POSITION SET " + std::to_string(r.real(-50, 50)) + " " + std::to_string(r.real(-50, 50)) + " " + std::to_string(r.real(-50, 50));
        case 3: return c + "*TRANSFORMATION*SCALING SET " + std::to_string(r.real(0.1, 4)) + " 1 1";
        case 4: return c + "*TRANSFORMATION*ROTATION SET 0 0 " + std::to_string(r.real(0, 90));
        case 5: return c + "*ALPHA SET";
        case 6: return c + "*ALPHA*ALPHA SET " + std::to_string(r.real(0, 100));
        case 7: return c + "*ALPHA DELETE";
        case 8: return c + "*MATERIAL SET";
        case 9: return c + "*MATERIAL*COLOR SET " + std::to_string(r.real(0, 1)) + " 0.5 0.5";
        case 10: return c + "*WINDOW_MASK SET";
        case 11: return c + "*EXPERT SET";
        case 12: return c + "*EXPERT*BACKSIDE SET " + std::to_string(r.below(2));
        case 13: return c + "*ACTIVE SET " + std::to_string(r.below(3));  // 2 is rejected
        case 14: return c + "*OPEN SET " + std::to_string(r.below(2));
        case 15: return c + " COPY " + pick() + " " + where[r.below(3)];
        case 16: return c + " MOVE " + pick() + " " + where[r.below(3)];
        case 17: return paths.size() > 1 ? c + " DELETE" : c + "*NAME SET kept";
        case 18: return c + "*IMAGE SET IMAGE*pool/p" + std::to_string(r.below(4));
        case 19: return c + "*ANIMATION CREATE";
        case 20: return S + "*STAGE ADD d" + std::to_string(r.below(6));
        case 21: return S + "*STAGE*DIRECTOR*Default*ADD " + std::to_string(r.real(0, 10)) + " PAUSE";
        case 22: return S + "*STAGE*DIRECTOR*Default*OFFSET SET " + std::to_string(r.real(-1, 5));  // negative values are rejected
        case 23: return c + "*ANIMATION*WINDOW_MASK*XPOS ADD " + std::to_string(r.real(0, 5));
        case 24: return c + "*GEOM SET BUILT_IN*GEOM*TEXT";
        case 25: return c + "*GEOM*TEXT SET t" + std::to_string(r.below(100));
        case 26: return S + "*CAMERA" + std::to_string(1 + r.below(4)) + "*POSITION SET 0 0 1";  // not reconstructed: always rejected
        default: return "TREE*" + pick() + "*NAME SET unscoped";                               // wrong pool: always rejected
    }
}

// Runs `count` random transactions with undo / redo walks in between. At every position the payload must be the one recorded when the position was reached.
struct Stats {
    int transactions = 0, changed = 0, rejected = 0;  // changed: the payload differs from the previous position; rejected: the command was refused
};

Stats run_property(unsigned seed, int count, SceneEditor ed, const std::string& S) {
    Stats stats;
    Rng r(seed);
    std::vector<Bytes> history{ed.payload()};  // history[i] = payload at undo position i
    int position = 0;
    const auto fail = [&](const std::string& what) { throw std::runtime_error("seed " + std::to_string(seed) + ": " + what); };
    int done = 0;
    while (done < count) {
        const int action = r.below(10);
        if (action < 6 || position == 0) {
            const std::string line = random_command(r, ed, S);
            ed.begin_transaction("random");
            try {
                ed.execute(line);
            } catch (const CommandError&) {
                ++stats.rejected;
            }
            ed.end_transaction();
            history.resize(static_cast<std::size_t>(position) + 1);  // a new step drops the redo steps
            history.push_back(ed.payload());
            ++stats.transactions;
            if (history.back() != history[history.size() - 2]) ++stats.changed;
            ++position;
            ++done;
            if (ed.undo_state().redo_steps != 0) fail("redo steps survive a new transaction");
        } else if (action < 8) {
            if (!ed.undo()) fail("undo refused at position " + std::to_string(position));
            --position;
            if (ed.payload() != history[static_cast<std::size_t>(position)]) fail("payload differs after undo to position " + std::to_string(position));
        } else {
            if (position < static_cast<int>(history.size()) - 1) {
                if (!ed.redo()) fail("redo refused");
                ++position;
                if (ed.payload() != history[static_cast<std::size_t>(position)]) fail("payload differs after redo to position " + std::to_string(position));
            } else if (ed.redo()) {
                fail("redo succeeded with nothing to redo");
            }
        }
    }
    const Bytes top = history[static_cast<std::size_t>(position)];
    // undo all: the starting bytes come back exactly (the ring holds 100 steps: sequences are shorter than that at every point)
    while (position > 0) {
        if (!ed.undo()) fail("undo-all stopped early");
        --position;
    }
    if (ed.payload() != history[0]) fail("undo-all did not restore the starting bytes");
    // redo all: the last state comes back
    while (position < static_cast<int>(history.size()) - 1) {
        if (!ed.redo()) fail("redo-all stopped early");
        ++position;
    }
    if (ed.payload() != history.back()) fail("redo-all did not restore the last state");
    (void)top;
    return stats;
}


}  // namespace scene_edit_property

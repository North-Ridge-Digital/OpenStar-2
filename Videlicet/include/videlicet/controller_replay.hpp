#pragma once
#include <cstdint>
#include <istream>
#include <string>
#include <vector>
namespace videlicet::presentation {
// Versioned diagnostic transport for recovered controller commands, not Viz wire syntax.
struct ReplayTarget {unsigned window=0;std::string scene;std::uint32_t delay=0;std::vector<std::string> data;};
enum class ReplayOperation {bind,show,resume,goto_trio,active};
struct ReplayCommand {
    std::uint32_t frame=0;std::size_t target=0;ReplayOperation operation;
    std::string address,value;
};
struct ControllerReplay {std::vector<ReplayTarget> targets;std::vector<ReplayCommand> commands;};
ControllerReplay read_controller_replay(std::istream& input);
}

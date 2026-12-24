#pragma once
#include "videlicet/controller_replay.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/system_time.hpp"

namespace videlicet::presentation {
// Diagnostic per-scene controller replay, not a Viz wire-protocol server.
// Instance must outlive this session. Do not seek/reconfigure it during replay.
// DATA is loaded first; commands precede the tick at their presentation frame.
class ReplayScene {
public:
    ReplayScene(runtime::Instance& instance,datapool::Schemas schemas,
                const ControllerReplay& replay,std::size_t target,double period,bool diagnostic_partial=false,std::shared_ptr<runtime::ConvertCaseContext> case_context={},datapool::PoolSelection pools={});
    ReplayScene(const ReplayScene&)=delete;
    ReplayScene& operator=(const ReplayScene&)=delete;
    ReplayScene(ReplayScene&&)=delete; // bound callbacks refer to this scene context
    ReplayScene& operator=(ReplayScene&&)=delete;
    void advance(std::uint32_t frame,bool defer_data_frame=false);
    // Diagnostic recorder may map Default's pose before invoking callbacks.
    void evaluate_data_frame(runtime::WallTime now=std::chrono::system_clock::now());
    const auto& clock_diagnostics() const {return clock_diagnostics_;}
    const auto& director_command_diagnostics() const {return director_commands_.diagnostics();}
    std::size_t director_commands_applied() const {return director_commands_.applied();}
    bool started() const {return next_frame_>delay_;}
    std::size_t commands_applied() const {return command_;}
    std::size_t scalar_writes() const {return scalar_writes_;}
    const datapool::LocalDataSession& data_session() const {return data_;}
private:
    struct Command {
        ReplayCommand source;
        std::size_t resolved=0;
        double seconds=0;
        std::string from,to;
    };
    runtime::Instance& instance_;
    runtime::DirectorCommandContext director_commands_;
    datapool::LocalDataSession data_;
    std::vector<Command> commands_;
    std::uint32_t delay_=0;
    std::uint64_t next_frame_=0;
    std::size_t command_=0,scalar_writes_=0;
    std::vector<std::string> clock_diagnostics_;
    void dispatch(const Command& command);
};
}

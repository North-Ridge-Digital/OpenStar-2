#include "videlicet/replay_scene.hpp"
#include "videlicet/container_reference.hpp"
#include "videlicet/datapool_data.hpp"
#include "videlicet/event_section.hpp"
#include <charconv>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace videlicet::presentation {
namespace {
runtime::Instance& prepare_playback(runtime::Instance& instance,double period) {
    // A plugin callback can arrive while data handlers are being constructed.
    // Establish the diagnostic scene clock before registering those handlers.
    instance.configure_playback(period);
    for(std::size_t d=0;d<instance.directors().size();++d) instance.show_director(d,0);
    return instance;
}
}
ReplayScene::ReplayScene(runtime::Instance& instance,datapool::Schemas schemas,
                         const ControllerReplay& replay,std::size_t target,double period,bool diagnostic_partial,std::shared_ptr<runtime::ConvertCaseContext> case_context,datapool::PoolSelection pools)
    :instance_(instance),director_commands_(prepare_playback(instance,period)),
     data_(instance,std::move(schemas),period,diagnostic_partial,
           [this](const auto& request){director_commands_.dispatch(request);},std::move(case_context),std::move(pools)) {
    if(target>=replay.targets.size()) throw std::invalid_argument("invalid replay target index");
    delay_=replay.targets[target].delay;
    const auto& scene=instance.source();
    for(const auto& record:replay.commands) {
        if(record.target>=replay.targets.size()) throw std::invalid_argument("invalid replay command target");
        if(record.target!=target) continue;
        if(record.frame==delay_ && record.operation!=ReplayOperation::bind)
            throw std::invalid_argument("replay startup-frame command ordering unsupported except load inputs");
        if(!commands_.empty() && record.frame<commands_.back().source.frame)
            throw std::invalid_argument("replay commands out of order");
        Command command;command.source=record;
        if(record.operation==ReplayOperation::bind || record.operation==ReplayOperation::active) {
            const auto container=scene::numeric_container_reference(scene,record.address);
            if(!container) throw std::invalid_argument("unresolved replay container: "+record.address);
            command.resolved=*container;
            if(record.operation==ReplayOperation::active) {
                if(record.value!="0" && record.value!="1") throw std::invalid_argument("invalid replay ACTIVE value");
            } else {
                std::optional<std::size_t> plugin;
                for(std::size_t p=0;p<scene.function_plugins.size();++p)
                    if(scene.function_plugins[p].container==container && scene.function_plugins[p].name=="ControlDPObject") {
                        if(plugin) throw std::invalid_argument("ambiguous replay ControlDPObject");
                        plugin=p;
                    }
                if(!plugin) throw std::invalid_argument("missing replay ControlDPObject");
                command.resolved=*plugin;
            }
        } else {
            std::optional<std::size_t> director;
            for(std::size_t d=0;d<instance.directors().size();++d) if(instance.directors()[d].name==record.address) {
                if(director) throw std::invalid_argument("ambiguous replay director");
                director=d;
            }
            if(!director) throw std::invalid_argument("unresolved replay director: "+record.address);
            command.resolved=*director;
            if(record.operation==ReplayOperation::show) {
                const auto& text=record.value;
                const auto parsed=std::from_chars(text.data(),text.data()+text.size(),command.seconds);
                if(text.empty() || parsed.ec!=std::errc{} || parsed.ptr!=text.data()+text.size() ||
                   !std::isfinite(command.seconds) || command.seconds<0)
                    throw std::invalid_argument("invalid replay SHOW seconds");
            } else if(record.operation==ReplayOperation::goto_trio) {
                std::istringstream selectors(record.value);std::string extra;
                if(!(selectors>>command.from>>command.to) || selectors>>extra ||
                   command.from.size()<2 || command.to.size()<2 || command.from[0]!='$' || command.to[0]!='$')
                    throw std::invalid_argument("replay GOTO_TRIO requires two named selectors");
                command.from.erase(0,1);command.to.erase(0,1);
                const auto section=runtime::named_event_section(instance.directors()[*director].events,command.from,command.to);
                if(!section) throw std::invalid_argument("replay GOTO_TRIO section not found");
            } else if(record.operation!=ReplayOperation::resume || !record.value.empty()) {
                throw std::invalid_argument("unsupported replay director operation");
            }
        }
        commands_.push_back(std::move(command));
    }
    for(const auto& text:replay.targets[target].data) scalar_writes_+=datapool::execute_data(data_.pool(),text);
}
void ReplayScene::dispatch(const Command& command) {
    const auto& source=command.source;
    switch(source.operation) {
    case ReplayOperation::bind:
        if(!data_.control_input(command.resolved,source.value)) throw std::runtime_error("replay ControlDPObject input failed");
        break;
    case ReplayOperation::show:instance_.show_director(command.resolved,command.seconds);break;
    case ReplayOperation::resume:instance_.continue_director(command.resolved,source.frame);break;
    case ReplayOperation::goto_trio:instance_.goto_director_section(command.resolved,command.from,command.to,source.frame);break;
    case ReplayOperation::active:instance_.set_visible(command.resolved,source.value=="1");break;
    }
}
void ReplayScene::advance(std::uint32_t frame,bool defer_data_frame) {
    if(next_frame_ && std::uint64_t(frame)+1<next_frame_) throw std::invalid_argument("replay cannot run backwards");
    // Visit every retrace: jumping directly across a pause would discard its hold.
    while(next_frame_<=frame) {
        const auto current=static_cast<std::uint32_t>(next_frame_);
        director_commands_.set_retrace(current);
        // Initial ControlDPObject inputs are controller load commands, before
        // SHOW/START. Other startup-frame operations are rejected above.
        while(command_<commands_.size() && commands_[command_].source.frame==current) {
            dispatch(commands_[command_]);++command_;
        }
        if(current==delay_) {
            // Mounted controller SHOW 0 / STAGE START; 45D030 starts all directors.
            for(std::size_t d=0;d<instance_.directors().size();++d) instance_.show_director(d,0);
            for(std::size_t d=0;d<instance_.directors().size();++d) instance_.start_director(d,current);
        }
        instance_.tick(current);
        ++next_frame_;
        if(current>=delay_ && !defer_data_frame) evaluate_data_frame();
    }
}
void ReplayScene::evaluate_data_frame(runtime::WallTime now) {
    if(!started()) return;
    data_.per_frame(now);
    clock_diagnostics_=runtime::update_system_time(instance_,now);
}
}

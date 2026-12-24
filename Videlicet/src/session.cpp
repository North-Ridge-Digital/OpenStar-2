#include "videlicet/session.hpp"
#include "videlicet/object_registry.hpp"
#include "videlicet/image_pool.hpp"

#include <charconv>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace videlicet {
namespace {
std::vector<std::string> tokens(std::string_view line) {
    std::vector<std::string> result;
    std::size_t i = 0;
    while (i < line.size()) {
        if (line[i] == ' ' || line[i] == '\t' || line[i] == '\r') { ++i; continue; }
        if (line[i] == '"') {
            const auto start = ++i;
            while (i < line.size() && line[i] != '"') ++i;
            if (i == line.size()) throw std::invalid_argument("unterminated quote");
            result.emplace_back(line.substr(start, i-start));
            ++i;
            if (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r')
                throw std::invalid_argument("expected space after quote");
        } else {
            const auto start = i;
            while (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
                if (line[i] == '"') throw std::invalid_argument("quote must start a token");
                ++i;
            }
            result.emplace_back(line.substr(start, i-start));
        }
    }
    return result;
}

double time_value(const std::string& value) {
    std::size_t used = 0;
    const auto time = std::stod(value, &used);
    if (used != value.size() || !std::isfinite(time)) throw std::invalid_argument("invalid time");
    return time;
}

std::size_t index_value(const std::string& value) {
    std::size_t result = 0;
    const auto [end, error] = std::from_chars(value.data(), value.data()+value.size(), result);
    if (error != std::errc{} || end != value.data()+value.size())
        throw std::invalid_argument("invalid container index");
    return result;
}
std::uint32_t counter_value(const std::string& value) {
    const auto result = index_value(value);
    if (result > std::numeric_limits<std::uint32_t>::max())
        throw std::invalid_argument("retrace counter out of range");
    return static_cast<std::uint32_t>(result);
}
} // namespace

Session::Session(std::shared_ptr<runtime::ObjectRegistry> objects,std::shared_ptr<runtime::ImagePool> image_pool)
    :objects_(objects?std::move(objects):image_pool?image_pool->objects():std::make_shared<runtime::ObjectRegistry>()),
     image_pool_(image_pool?std::move(image_pool):std::make_shared<runtime::ImagePool>(objects_)) {
    if(objects_!=image_pool_->objects())throw std::invalid_argument("session image pool belongs to a different registry");
}
void Session::replace(scene::Scene scene) {
    auto next = std::make_unique<runtime::Instance>(std::move(scene),objects_,image_pool_);
    instance_ = std::move(next); // Commit only after parsing/compilation succeeds.
    image_pool_->rethrow_pending_error();
}

std::string Session::execute(std::string_view line) {
    try {
        if (line.size() > 1048576) throw std::invalid_argument("command too long");
        const auto args = tokens(line);
        if (args.empty()) throw std::invalid_argument("empty command");
        if (args[0] == "LOAD" && args.size() == 2) {
            const auto file = peak::load(std::filesystem::path(args[1]));
            replace(scene::read(file, peak::parse_tags(file.payload)));
            return "OK";
        }
        if (!instance_) throw std::invalid_argument("no scene loaded");
        if (args[0] == "RATE" && args.size() == 2) {
            const auto hz = time_value(args[1]);
            if (hz <= 0) throw std::invalid_argument("rate must be positive");
            instance_->configure_playback(1/hz);
            return "OK";
        }
        if (args[0] == "SHOW" && args.size() == 3) {
            instance_->show_director(index_value(args[1]), time_value(args[2]));
            return "OK";
        }
        if (args[0] == "START" && args.size() == 3) {
            instance_->start_director(index_value(args[1]), counter_value(args[2]));
            return "OK";
        }
        if (args[0] == "CONTINUE" && args.size() == 3) {
            return "OK " + std::to_string(instance_->continue_director(index_value(args[1]), counter_value(args[2])));
        }
        if (args[0] == "STOP" && args.size() == 2) {
            instance_->stop_director(index_value(args[1]));
            return "OK";
        }
        if (args[0] == "TICK" && args.size() == 2) {
            instance_->tick(counter_value(args[1]));
            return "OK";
        }
        if (args[0] == "STATUS" && args.size() == 2) {
            const auto& clock = instance_->playback(index_value(args[1]));
            std::ostringstream out;
            out << std::setprecision(17) << "OK active=" << clock.active()
                << " frames=" << clock.frames() << " timeline=" << clock.timeline()
                << " pose_time=" << clock.pose_time() << " show_state=" << clock.show_state();
            return out.str();
        }
        if ((args[0] == "SEEK" || args[0] == "STAGE") && args.size() == 2) {
            const auto time = time_value(args[1]);
            if (args[0] == "STAGE") instance_->seek_stage(time);
            else instance_->seek(time);
            return "OK";
        }
        if (args[0] == "INFO" && args.size() == 1) {
            return "OK containers=" + std::to_string(instance_->pose().size()) +
                   " directors=" + std::to_string(instance_->directors().size());
        }
        if (args[0] == "GET" && args.size() == 3) {
            const auto index = index_value(args[1]);
            if (index >= instance_->pose().size()) throw std::invalid_argument("container index out of range");
            const auto& pose = instance_->pose()[index];
            std::optional<scene::Vec3> value;
            if (args[2] == "POSITION") value = pose.position;
            else if (args[2] == "ROTATION") value = pose.rotation;
            else if (args[2] == "SCALING") value = pose.scaling;
            else if (args[2] == "CENTER") value = pose.center;
            else throw std::invalid_argument("unsupported property");
            if (!value) return "OK UNSET";
            std::ostringstream out;
            out << std::setprecision(9) << "OK " << value->x << ' ' << value->y << ' ' << value->z;
            return out.str();
        }
        throw std::invalid_argument("unknown command or wrong argument count");
    } catch (const std::exception& error) {
        std::string message = error.what();
        for (auto& c : message) if (c == '\r' || c == '\n') c = ' ';
        return "ERR " + message;
    }
}
} // namespace videlicet

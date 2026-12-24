#include "videlicet/session.hpp"
#include "videlicet/controller_replay.hpp"
#include <sstream>
#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main() {
    try {
        {
            const std::string preamble="LOT8_REPLAY\t1\nSCENE\t7\ta/b.peak\t113\n";
            std::istringstream input(preamble+"DATA\t7\ta/b.peak\trows[x]={{value=Now;}};\n"
                "COMMAND\t120\t7\ta/b.peak\tBIND\t1/2\tx\n"
                "COMMAND\t120\t7\ta/b.peak\tSHOW\tTimeBar\t0\n"
                "COMMAND\t120\t7\ta/b.peak\tCONTINUE\tTimeBar\t\n"
                "COMMAND\t624\t7\ta/b.peak\tGOTO_TRIO\tTabs\t$Start $End\n");
            const auto replay=videlicet::presentation::read_controller_replay(input);
            require(replay.targets.size()==1 && replay.targets[0].delay==113 && replay.targets[0].data.size()==1 &&
                    replay.commands.size()==4,"replay data or command loss");
            require(replay.commands[0].operation==videlicet::presentation::ReplayOperation::bind &&
                    replay.commands[2].operation==videlicet::presentation::ReplayOperation::resume &&
                    replay.commands[3].value=="$Start $End","replay ordering or section selector changed");
            for(const auto& bad:std::vector<std::string>{"LOT8_REPLAY\t2\n",preamble+"SCENE\t7\ta/b.peak\t0\n",
                "LOT8_REPLAY\t1\nSCENE\t7\t../escape\t0\n",
                preamble+"COMMAND\t0\t7\ta/b.peak\tUNKNOWN\tX\t\n",
                preamble+"COMMAND\t2\t7\ta/b.peak\tCONTINUE\tX\t\nCOMMAND\t1\t7\ta/b.peak\tCONTINUE\tX\t\n"}) {
                bool rejected=false;try {std::istringstream invalid(bad);(void)videlicet::presentation::read_controller_replay(invalid);}
                catch(const std::invalid_argument&) {rejected=true;}
                require(rejected,"malformed controller replay accepted");
            }
        }
        videlicet::Session session;
        require(session.execute("GET 0 POSITION").starts_with("ERR"), "unloaded access accepted");
        videlicet::scene::Scene scene;
        scene.containers.resize(1);
        auto& container = scene.containers[0];
        container.director_name = "Default";
        container.transform.position = videlicet::scene::Vec3{77,0,0};
        videlicet::scene::Channel channel;
        channel.property = 1;
        videlicet::scene::Keyframe a, b;
        a.value = {0,0,0}; b.value = {10,0,0}; b.time = 1;
        channel.keys = {a,b}; container.channels = {channel};
        scene.timelines = {{"Default", 2, 1}};
        session.replace(scene);
        require(session.execute("GET 0 POSITION") == "OK 77 0 0", "load rest differs");
        require(session.execute("STAGE 2.5") == "OK", "stage command failed");
        require(session.execute("GET 0 POSITION") == "OK 5 0 0", "stage command pose differs");
        require(session.execute("SEEK 0.25") == "OK", "seek command failed");
        require(session.execute("GET 0 POSITION") == "OK 2.5 0 0", "seek command pose differs");
        for (const auto* bad : {"STAGE nan", "SEEK 2oops", "GET -1 POSITION", "GET 99 POSITION",
                                "SEEK 1 extra", "SEEK \"1", "SEEK \"1\"x", "BOGUS", ""})
            require(session.execute(bad).starts_with("ERR "), "invalid command accepted");
        require(session.execute("LOAD \"Z:\\missing folder\\missing.peak\"").starts_with("ERR "), "missing load succeeded");
        require(session.execute("GET 0 POSITION") == "OK 2.5 0 0", "failed command damaged scene");
        require(session.execute("INFO") == "OK containers=1 directors=1", "info differs");
        require(session.execute("GET 0 CENTER") == "OK UNSET", "absent property fabricated");
        require(session.execute("TICK 0").starts_with("ERR"), "unconfigured tick accepted");
        require(session.execute("RATE 50") == "OK", "clock configuration failed");
        require(session.execute("SHOW 0 2.5") == "OK", "show failed");
        require(session.execute("GET 0 POSITION") == "OK 5 0 0", "show pose differs");
        require(session.execute("START 0 100") == "OK", "start failed");
        require(session.execute("STATUS 0").find("active=1 frames=0") != std::string::npos, "start state differs");
        require(session.execute("TICK 125") == "OK", "tick failed");
        require(session.execute("STOP 0") == "OK", "stop failed");
        require(session.execute("CONTINUE 0 1000") == "OK 2", "continue differs");
        require(session.execute("TICK 1001") == "OK", "resumed tick failed");
        require(session.execute("STATUS 0").find("frames=26") != std::string::npos, "stopped time accumulated");
        for (const auto* bad : {"RATE 0", "RATE -1", "START 0 -1", "TICK 4294967296", "SHOW 0 -1", "START 99 0"})
            require(session.execute(bad).starts_with("ERR"), "invalid clock command accepted");
        require(session.execute("SEEK 0") == "OK", "diagnostic seek failed");
        require(session.execute("START 0 0").starts_with("ERR"), "seek did not invalidate clocks");
        std::cout << "Session tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; return 1;
    }
}

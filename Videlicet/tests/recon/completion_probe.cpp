// completion_probe: feeds command lines from stdin to the in-process Viz command dispatcher (videlicet::viz::Engine::execute,
// the same path `videlicet serve` and the Artist host use) and prints one tab separated line per command:
//   A<TAB>answer<TAB>log      the dispatcher answered (answer may be empty)
//   N<TAB><TAB>log            the dispatcher produced no answer (std::nullopt: the command was swallowed)
//   X<TAB>what<TAB>log        the dispatcher threw
// Tabs, newlines and NUL bytes inside the fields are escaped as \t \n \0 (and a backslash as \\).
// Driven by tests/recon/completion_metrics.py; measurement only, nothing of the engine's behaviour lives here.
//
// usage: completion_probe <pool directory (read only)> <save root (scratch)> [--catalog <plugin catalog>] [--config-dir <dir>]
//                         [--video <w> <h> <aspect>] [--maps <dir>]...
#include "videlicet/viz_engine.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {
std::string escape(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for(const char c:text) {
        switch(c) {
        case '\\': out+="\\\\";break;
        case '\t': out+="\\t";break;
        case '\n': out+="\\n";break;
        case '\r': out+="\\r";break;
        case '\0': out+="\\0";break;
        default: out+=c;
        }
    }
    return out;
}
}

int main(int argc,char** argv) {
    if(argc<3) {std::cerr<<"usage: completion_probe <pool> <save-root> [--gui] [--catalog <file>] [--config-dir <dir>] [--video w h aspect] [--maps <dir>]...\n";return 2;}
    videlicet::viz::EngineOptions options;
    options.pool=argv[1];
    options.save_root=argv[2];
    bool gui=false;
    std::uint64_t sequence=0;
    for(int i=3;i<argc;++i) {
        const std::string_view arg=argv[i];
        auto value=[&]{if(i+1>=argc) {std::cerr<<"missing value for "<<arg<<"\n";std::exit(2);}return std::string(argv[++i]);};
        if(arg=="--gui") gui=true;
        else if(arg=="--catalog") options.plugin_catalog=value();
        else if(arg=="--config-dir") options.config_directory=value();
        else if(arg=="--maps") options.map_directories.emplace_back(value());
        else if(arg=="--video") {
            const unsigned width=static_cast<unsigned>(std::stoul(value()));
            const unsigned height=static_cast<unsigned>(std::stoul(value()));
            const double aspect=std::stod(value());
            videlicet::render::VideoConfiguration video;
            video.width=width;video.height=height;video.aspect=aspect;video.default_key_mode=0;
            options.video=video;
        } else {std::cerr<<"unknown option "<<arg<<"\n";return 2;}
    }
    if(options.config_directory.empty()) options.config_directory=options.pool.parent_path();
    // Stand-in for the UI's native child windows (the Artist host creates GDI windows): handles are counted, nothing is drawn.
    static std::uintptr_t next_window=0x1000;
    options.editor_windows.open=[](std::uintptr_t,int,int) {return next_window++;};
    options.editor_windows.resize=[](std::uintptr_t,int,int) {};
    options.editor_windows.show=[](std::uintptr_t,bool) {};
    options.editor_windows.close=[](std::uintptr_t) {};
    options.editor_windows.visible=[](std::uintptr_t) {return true;};
    options.config_save_path=options.save_root/"config"/"VIZ.cfg";
    std::ios::sync_with_stdio(false);
    try {
        videlicet::viz::Engine engine(std::move(options));
        (void)engine.take_log();
        std::string line;
        std::uint32_t timecode=0;
        while(std::getline(std::cin,line)) {
            if(!line.empty() && line.back()=='\r') line.pop_back();
            if(line.empty()) continue;
            if(line=="#field") {engine.field(++timecode,timecode*1001/60);(void)engine.take_replies();(void)engine.take_datagrams();(void)engine.take_gui_messages();(void)engine.take_log();std::cout<<"F\t\t\n"<<std::flush;continue;}
            std::string tag,answer,log;
            try {
                if(gui) {
                    // The Artist UI's path: a numbered command on the GUI queue (Origin::gui, runs on the edit document), one per field;
                    // the answer comes back as "<n> <answer>" in the GUI messages.
                    const std::string number=std::to_string(++sequence);
                    engine.queue_gui(number+" "+line);
                    engine.field(++timecode,timecode*1001/60);
                    if(line.find(" LOAD")!=std::string::npos) engine.complete_background_loads();
                    tag="N";
                    for(auto& message:engine.take_gui_messages()) {
                        if(tag=="N" && message.size()>=number.size()+1 && message.compare(0,number.size(),number)==0 && message[number.size()]==' ') {
                            tag="A";answer=message.substr(number.size()+1);
                        } else {if(!log.empty()) log+=" | ";log+="msg: "+message;}
                    }
                } else {
                    const auto result=engine.execute(line,timecode);
                    if(line.find(" LOAD")!=std::string::npos) engine.complete_background_loads();
                    if(result) {tag="A";answer=*result;} else tag="N";
                }
            } catch(const std::exception& error) {tag="X";answer=error.what();}
            catch(...) {tag="X";answer="unknown exception";}
            for(const auto& entry:engine.take_log()) {if(!log.empty()) log+=" | ";log+=entry;}
            (void)engine.take_replies();(void)engine.take_datagrams();(void)engine.take_gui_messages();
            std::cout<<tag<<'\t'<<escape(answer)<<'\t'<<escape(log)<<'\n'<<std::flush;
        }
    } catch(const std::exception& error) {
        std::cerr<<"completion_probe: "<<error.what()<<"\n";
        return 1;
    }
    return 0;
}

#include "videlicet/local_data_session.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <algorithm>
// Construction audit only: no weather/controller inputs, ticks, or rendering.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc<3) throw std::runtime_error("data_corpus scenes-root schemas-dir [--director-context] [--font-code TOKEN]");
    bool with_commands=false;std::optional<std::string> font_code;
    for(int i=3;i<argc;++i) {
        const std::string_view option=argv[i];
        if(option=="--director-context") with_commands=true;
        else if(option=="--font-code" && i+1<argc) font_code=argv[++i];
        else throw std::runtime_error("unknown audit option");
    }
    std::shared_ptr<runtime::ConvertCaseContext> case_context;
    if(font_code) case_context=std::make_shared<runtime::ConvertCaseContext>([code=*font_code]{return code;});
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    std::vector<std::filesystem::path> paths;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1]))
        if(entry.path().extension()==".peak") paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    std::map<std::string,std::size_t> failures,unsupported,diagnostics;
    std::size_t loaded=0,constructed=0;
    std::cout<<"AUDIT\tconstruction only; no controller replay or visual parity\n";
    std::cout<<"DIRECTOR_CONTEXT\t"<<with_commands<<'\n';
    std::cout<<"FONT_CODE_CONTEXT\t"<<font_code.value_or("<absent>")<<'\n';
    for(const auto& path:paths) {
        const auto name=std::filesystem::relative(path,argv[1]).generic_string();
        try {
            const auto file=peak::load(path);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));++loaded;
            runtime::DirectorCommandContext commands(instance);
            runtime::DirectorTriggerDispatch dispatch;
            if(with_commands) {
                instance.configure_playback(1.0/30);
                dispatch=[&](const auto& request){commands.dispatch(request);};
            }
            datapool::LocalDataSession session(instance,schemas,1.0/30,true,std::move(dispatch),case_context);++constructed;
            for(const auto& message:commands.diagnostics()) std::cout<<"COMMAND_DIAGNOSTIC\t"<<name<<'\t'<<message<<'\n';
            std::cout<<"CONSTRUCTED\t"<<name<<"\tunsupported="<<session.unsupported_plugins().size()
                     <<"\tpending="<<session.pending_plugins().size()<<'\n';
            for(auto i:session.pending_plugins())
                std::cout<<"PENDING\t"<<name<<'\t'<<i<<'\t'<<instance.source().function_plugins.at(i).name<<'\n';
            for(auto i:session.unsupported_plugins()) {
                const auto& plugin=instance.source().function_plugins.at(i);++unsupported[plugin.name];
                std::cout<<"UNSUPPORTED\t"<<name<<'\t'<<i<<'\t'<<plugin.name<<'\n';
            }
            for(const auto& message:session.binding_diagnostics()) {
                std::cout<<"BINDING\t"<<name<<'\t'<<message<<'\n';
                const auto colon=message.find(": ");++diagnostics[colon==message.npos?message:message.substr(colon+2)];
            }
        } catch(const std::exception& e) {++failures[e.what()];std::cout<<"FAILED\t"<<name<<'\t'<<e.what()<<'\n';}
    }
    std::cout<<"TOTAL\tscenes="<<paths.size()<<"\tloaded="<<loaded<<"\tconstructed="<<constructed<<'\n';
    for(const auto& [reason,n]:failures) std::cout<<"FAILURE_COUNT\t"<<n<<'\t'<<reason<<'\n';
    for(const auto& [plugin,n]:unsupported) std::cout<<"UNSUPPORTED_COUNT\t"<<n<<'\t'<<plugin<<'\n';
    for(const auto& [reason,n]:diagnostics) std::cout<<"BINDING_COUNT\t"<<n<<'\t'<<reason<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}

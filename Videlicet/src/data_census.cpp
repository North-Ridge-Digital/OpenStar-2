#include "videlicet/data_census.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include "videlicet/director_trigger.hpp"
#include "videlicet/viz_config.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

namespace videlicet::datapool {
int data_census(const std::filesystem::path& root,const std::filesystem::path& pool,const std::filesystem::path& schema_directory) {
    if(!std::filesystem::is_directory(root)) throw std::invalid_argument("data-census path is not a directory");
    // Same schema source as `serve`: *.dp files beside the pool directory,
    // unless --datapool-config names another schema generation.
    Schemas schemas;
    std::error_code error;
    for(const auto& entry:std::filesystem::directory_iterator(schema_directory.empty()?pool.parent_path():schema_directory,error)) {
        if(!is_type_file(entry.path())) continue;
        std::ifstream in(entry.path(),std::ios::binary);std::ostringstream text;text<<in.rdbuf();  // readTypesTable 1000AB60: _open(_O_BINARY), CR kept
        schemas.load(text.str());
    }
    std::shared_ptr<runtime::ConvertCaseContext> case_context;
    if(const auto stored=runtime::viz_cfg_value(pool.parent_path(),"font_code"))
        if(const auto token=runtime::font_code_token(*stored))
            case_context=std::make_shared<runtime::ConvertCaseContext>([code=*token]{return code;});
    struct Count {std::size_t instances=0;std::set<std::string> scenes;};
    std::map<std::string,Count> unsupported;
    std::map<std::string,std::size_t> reasons;
    std::size_t scenes=0,failures=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(root)) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto rel=entry.path().lexically_relative(root).generic_string();
        try {
            const auto file=peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            ++scenes;
            runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
            auto registry=std::make_shared<PoolRegistry>(false,schemas);
            // Same contexts as `serve`: scene director commands and the
            // configured FONT_CODE for ConvertCase.
            runtime::DirectorCommandContext directors(instance);
            LocalDataSession session(instance,Schemas{},1.0/59.94,true,
                [&directors](const runtime::DirectorTriggerRequest& r) {directors.dispatch(r);},
                case_context,PoolSelection{registry,-1});
            for(const auto plugin:session.unsupported_plugins()) {
                auto& count=unsupported[instance.source().function_plugins[plugin].name];
                ++count.instances;count.scenes.insert(rel);
            }
            for(const auto& reason:session.binding_diagnostics()) {
                std::cout<<"DIAG "<<rel<<": "<<reason<<'\n';
                const auto hash=reason.find(" #"),colon=reason.find(": ");
                ++reasons[hash==reason.npos || colon==reason.npos?reason:reason.substr(0,hash)+reason.substr(colon)];
            }
        } catch(const std::exception& e) {
            ++failures;std::cout<<"FAIL "<<rel<<": "<<e.what()<<'\n';
        }
    }
    std::cout<<"scenes="<<scenes<<" failures="<<failures<<"\n\nunsupported (instances scenes name):\n";
    std::vector<std::pair<std::string,Count>> rows(unsupported.begin(),unsupported.end());
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b) {
        return a.second.scenes.size()!=b.second.scenes.size()?a.second.scenes.size()>b.second.scenes.size():a.second.instances>b.second.instances;
    });
    for(const auto& [name,count]:rows) std::cout<<count.instances<<'\t'<<count.scenes.size()<<'\t'<<name<<'\n';
    std::cout<<"\nbinding diagnostics (count reason):\n";
    for(const auto& [reason,count]:reasons) std::cout<<count<<'\t'<<reason<<'\n';
    return failures==0?0:1;
}
}

#include "videlicet/datatable.hpp"
#include "videlicet/datapool_data.hpp"
#include "videlicet/local_data_session.hpp"
#include "videlicet/container_reference.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

// Read-only input probe; the pool and test rows exist only in this process.
int main(int argc,char** argv) {
    try {
        const bool session_input=argc==4 && std::string_view(argv[3])=="--session";
        const bool data_input=session_input || (argc==4 && std::string_view(argv[3])=="--data");
        if(argc!=3 && !data_input) throw std::invalid_argument("usage: datatable_scene schema-directory scene.peak [--data|--session]");
        videlicet::datapool::Schemas schemas;
        for(const auto& entry:std::filesystem::directory_iterator(argv[1])) {
            if(entry.path().extension()!=".dp") continue;
            std::ifstream input(entry.path());
            if(!input) throw std::runtime_error("cannot read schema");
            std::ostringstream text;text<<input.rdbuf();schemas.load(text.str());
        }
        if(!schemas.diagnostics().empty()) throw std::runtime_error("schema diagnostics present");
        const auto file=videlicet::peak::load(argv[2]);
        const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        videlicet::datapool::Structure fallback_pool("scene");schemas.bind(fallback_pool);
        videlicet::runtime::Instance instance(scene);
        std::unique_ptr<videlicet::datapool::LocalDataSession> session;
        if(session_input) session=std::make_unique<videlicet::datapool::LocalDataSession>(instance,schemas,1.0/30);
        auto& pool=session?session->pool():fallback_pool;
        unsigned count=0;
        std::vector<videlicet::datapool::PluginHashTable*> tables;
        for(const auto& plugin:scene.function_plugins) {
            if(plugin.name!="DataTable") continue;
            videlicet::datapool::PluginHashTable* selected=nullptr;
            if(session) {
                for(const auto& p:plugin.parameters) if(p.name=="TableName")
                    selected=dynamic_cast<videlicet::datapool::PluginHashTable*>(pool.get_field(std::get<std::string>(p.value)));
            } else selected=&videlicet::datapool::initialize_data_table(pool,schemas,plugin);
            if(!selected) throw std::runtime_error("missing initialized table");
            auto& table=*selected;
            tables.push_back(&table);
            ++count;
            if(data_input) continue;
            const auto path=table.name()+"[__recon_probe]";
            auto row=pool.get_field(path);
            if(!row || table.key_count()!=1 || row!=pool.get_field(path))
                throw std::runtime_error("plugin hash lookup failed");
            std::cout<<table.name()<<'\t'<<table.type_name()<<'\t'<<row->name()<<'\n';
        }
        if(!count) throw std::runtime_error("scene has no DataTable plugins");
        std::cout<<"initialized="<<count<<'\n';
        if(data_input) {
            std::ostringstream text;std::vector<std::pair<std::string,std::string>> inputs;
            std::string line;
            while(std::getline(std::cin,line)) {
                if(!line.empty() && line.back()=='\r') line.pop_back();
                if(line.starts_with("@CONTROL\t")) {
                    if(!session) throw std::runtime_error("control records require --session");
                    const auto tab=line.find('\t',9);
                    if(tab==line.npos) throw std::runtime_error("malformed diagnostic control record");
                    inputs.emplace_back(line.substr(9,tab-9),line.substr(tab+1));
                } else text<<line<<'\n';
            }
            std::cout<<"scalar-writes="<<videlicet::datapool::execute_data(pool,text.str())<<'\n';
            for(const auto& [path,key]:inputs) {
                const auto container=videlicet::scene::numeric_container_reference(scene,path);
                if(!container) throw std::runtime_error("unresolved control container");
                bool found=false;
                for(std::size_t i=0;i<scene.function_plugins.size();++i) {
                    const auto& p=scene.function_plugins[i];
                    if(p.container==container && p.name=="ControlDPObject") {
                        if(!session->control_input(i,key)) throw std::runtime_error("control input failed");
                        found=true;break;
                    }
                }
                if(!found) throw std::runtime_error("control container has no ControlDPObject");
            }
            if(session) std::cout<<"control-inputs="<<inputs.size()<<'\n';
            for(auto table:tables) {
                std::cout<<table->name()<<" rows="<<table->key_count()<<'\n';
                // Backing-array order is diagnostic allocation order, not hash enumeration.
                for(std::size_t i=0;i<table->element_count();++i) {
                    auto row=table->element(static_cast<int>(i));
                    auto value=dynamic_cast<videlicet::datapool::Value*>(row->get_field("value"));
                    auto duration=dynamic_cast<videlicet::datapool::Value*>(row->get_field("duration"));
                    if(!value || !duration) throw std::runtime_error("expected playlist row schema");
                    std::cout<<i<<'\t'<<value->get()<<'\t'<<duration->get()<<'\n';
                }
            }
        }
        if(session) {
            std::cout<<"objects="<<session->object_count()<<" texts="<<session->text_count()<<" images="<<session->image_count()
                <<" switches="<<session->switch_count()<<" conditions="<<session->condition_count()
                <<" key-times="<<session->key_time_count()<<'\n';
            for(std::size_t i=0;i<scene.function_plugins.size();++i) {
                const auto& p=scene.function_plugins[i];
                if(p.name=="DataText") std::cout<<"text owner="<<*p.container<<" scope="<<session->scope(i).name()
                    <<" value="<<instance.text(*p.container)<<'\n';
                if(p.name=="DataImage") std::cout<<"image owner="<<*p.container<<" value="<<instance.texture_image(*p.container)<<'\n';
                if(p.name=="DataSwitch") std::cout<<"switch owner="<<*p.container<<" active="<<instance.visible(*p.container)<<'\n';
            }
            std::cout<<"unsupported-data-plugins="<<session->unsupported_plugins().size()<<'\n';
        }
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}

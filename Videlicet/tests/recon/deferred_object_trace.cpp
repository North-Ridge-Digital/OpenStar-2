#include "videlicet/local_data_session.hpp"
#include "videlicet/datapool_data.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
// Explicit test binding/data; not a claim of original scroller scheduling.
int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=3) return 2;
    const auto file=peak::load(argv[1]);runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
    datapool::Schemas schemas;
    for(const auto& entry:std::filesystem::directory_iterator(argv[2])) if(entry.path().extension()==".dp") {
        std::ifstream in(entry.path());std::ostringstream text;text<<in.rdbuf();schemas.load(text.str());
    }
    datapool::LocalDataSession session(instance,schemas,1.0/30,true);
    std::optional<std::size_t> object,text;
    for(auto i:session.pending_plugins()) {
        const auto& p=instance.source().function_plugins[i];
        if(p.name=="DataObject") {if(object) throw std::runtime_error("ambiguous pending objects");object=i;}
        if(p.name=="DataText") {if(text) throw std::runtime_error("ambiguous pending texts");text=i;}
    }
    if(!object || !text) throw std::runtime_error("expected pending object and text");
    const auto owner=*instance.source().function_plugins[*text].container;
    const auto authored=instance.text(owner);
    datapool::execute_data(session.pool(),"text=root_decoy;");
    if(instance.text(owner)!=authored) throw std::runtime_error("unbound text fell back to root pool");
    std::cout<<"pending_before="<<session.pending_plugins().size()<<" object="<<*object<<" text="<<*text<<'\n';
    session.bind_object(*object,"diagnostic_deferred");
    for(const auto& diagnostic:session.binding_diagnostics()) std::cout<<"UNSUPPORTED "<<diagnostic<<'\n';
    auto* value=dynamic_cast<datapool::Value*>(session.object(*object).get_field("text"));
    if(!value) throw std::runtime_error("missing text scalar");
    // Digits are neutral under the scenes' different authored case modes.
    value->set("1234567");
    std::cout<<"pending_after="<<session.pending_plugins().size()<<" observed="<<instance.text(owner)<<'\n';
    if(instance.text(owner)!="1234567" || !session.pending_plugins().empty())
        throw std::runtime_error("late registration failed");
    value->set("7654321");
    if(instance.text(owner)!="7654321") throw std::runtime_error("follow-up update failed");
    std::cout<<"pending_after="<<session.pending_plugins().size()<<" output="<<instance.text(owner)<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}

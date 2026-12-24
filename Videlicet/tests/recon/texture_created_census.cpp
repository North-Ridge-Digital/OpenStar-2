#include "videlicet/runtime.hpp"
#include "videlicet/still_picture.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=3) return 2;
    const std::filesystem::path root=argv[1],output=argv[2];
    if(std::filesystem::exists(output)) throw std::runtime_error("output must be new");
    std::ofstream out(output);
    std::vector<std::filesystem::path> paths;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(root))
        if(entry.is_regular_file() && entry.path().extension()==".peak") paths.push_back(entry.path());
    std::sort(paths.begin(),paths.end());
    unsigned scenes=0,affected=0,empty=0,old_ids=0;
    out<<"scene\tcontainer\tname\tsaved-reference\tgeometry\ttexture-active\n";
    for(const auto& path:paths) {
        const auto file=peak::load(path);if(file.header.kind!="Peak_Scene") continue;
        runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));++scenes;
        bool found=false;
        for(std::size_t i=0;i<instance.source().containers.size();++i) {
            const auto& picture=instance.texture_created_picture(i);if(!picture) continue;
            if(picture->original().has_data() || picture->original().width() || picture->original().height() || picture->is_db())
                throw std::runtime_error("created picture defaults differ");
            found=true;const auto& ref=instance.texture_image(i);if(ref.empty()) ++empty;else ++old_ids;
            const auto& c=instance.source().containers[i];
            out<<std::filesystem::relative(path,root).generic_string()<<'\t'<<i<<'\t'<<c.name<<'\t'<<ref<<'\t';
            for(const auto& plugin:c.plugin_names) out<<plugin<<',';
            out<<'\t'<<c.texture_active<<'\n';
        }
        affected+=found;
    }
    out<<"scenes="<<scenes<<" affected="<<affected<<" empty="<<empty<<" saved_ids="<<old_ids<<'\n';
    if(!out) throw std::runtime_error("census output failed");
    std::cout<<"scenes="<<scenes<<" affected="<<affected<<" empty="<<empty<<" saved_ids="<<old_ids<<'\n';
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}

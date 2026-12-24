#include "videlicet/image_clip.hpp"
#include "videlicet/runtime.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc,char** argv) {try {
    using namespace videlicet;
    if(argc!=4) return 2;
    const std::filesystem::path scenes=argv[1],lists=argv[2],output=argv[3];
    if(!std::filesystem::create_directory(output)) throw std::runtime_error("output directory must be new");
    std::ofstream parameters(output/"parameters.tsv"),results(output/"lists.tsv"),errors(output/"errors.tsv");
    parameters<<"scene\tplugin\ttime_mode\tfirst_image\tnumber_to_load\timage_file\n";
    results<<"scene\tplugin\tlist\tcount\tcapacity\tstart\tend\tfirst_name\tlast_name\n";
    std::vector<std::filesystem::path> scene_paths,list_paths;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(scenes))
        if(entry.is_regular_file() && entry.path().extension()==".peak") scene_paths.push_back(entry.path());
    for(const auto& entry:std::filesystem::directory_iterator(lists))
        if(entry.is_regular_file() && entry.path().extension()==".vln") list_paths.push_back(entry.path());
    std::sort(scene_paths.begin(),scene_paths.end());std::sort(list_paths.begin(),list_paths.end());
    unsigned plugins=0,attempts=0,failed=0;
    for(const auto& scene_path:scene_paths) {
        const auto file=peak::load(scene_path);if(file.header.kind!="Peak_Scene") continue;
        runtime::Instance instance(scene::read(file,peak::parse_tags(file.payload)));
        for(std::size_t p=0;p<instance.source().function_plugins.size();++p) {
            if(instance.source().function_plugins[p].name!="imageClip") continue;
            ++plugins;const auto options=runtime::image_clip::file_options(instance,p);
            const auto scene_name=std::filesystem::relative(scene_path,scenes).generic_string();
            parameters<<scene_name<<'\t'<<p<<'\t'<<options.time_mode<<'\t'<<options.first_image<<'\t'<<options.number_to_load
                      <<'\t'<<instance.function_string(p,"imageLoadFileName").value_or("")<<'\n';
            for(const auto& list_path:list_paths) {
                ++attempts;
                try {
                    std::ifstream in(list_path,std::ios::binary);if(!in) throw std::runtime_error("cannot open list");
                    const std::string text{std::istreambuf_iterator<char>(in),{}};
                    runtime::image_clip::FileList list;list.read(text,options);
                    results<<scene_name<<'\t'<<p<<'\t'<<list_path.filename().generic_string()<<'\t'<<list.entries().size()
                           <<'\t'<<list.capacity()<<'\t'<<list.start_time()<<'\t'<<list.end_time()<<'\t'
                           <<(list.entries().empty()?"":list.entries().front().name)<<'\t'
                           <<(list.entries().empty()?"":list.entries().back().name)<<'\n';
                } catch(const std::exception& e) {++failed;errors<<scene_name<<'\t'<<list_path.filename().generic_string()<<'\t'<<e.what()<<'\n';}
            }
        }
    }
    std::ofstream summary(output/"summary.txt");
    summary<<"plugins="<<plugins<<" lists="<<list_paths.size()<<" parses="<<attempts<<" failures="<<failed<<'\n'
           <<"Grammar cross-product only; not playlist associations, image imports or rendered output. Host CRT timezone.\n";
    if(!parameters || !results || !errors || !summary) throw std::runtime_error("report write failed");
    std::cout<<"plugins="<<plugins<<" lists="<<list_paths.size()<<" parses="<<attempts<<" failures="<<failed<<'\n';
    return failed?1:0;
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}}

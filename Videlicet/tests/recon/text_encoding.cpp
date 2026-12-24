#include "videlicet/scene.hpp"
#include <filesystem>
#include <iostream>
#include <map>
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    unsigned texts=0,extended=0,formatted=0;std::map<unsigned,unsigned> bytes;std::map<std::string,unsigned> fonts;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[1])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto file=videlicet::peak::load(entry.path());if(file.header.kind!="Peak_Scene") continue;
        const auto scene=videlicet::scene::read(file,videlicet::peak::parse_tags(file.payload));
        for(const auto& c:scene.containers) if(c.text_state) {
            ++texts;bool high=false;const auto& text=c.text_state->text;
            for(unsigned char value:text) if(value>=128) {++bytes[value];high=true;}
            extended+=high;
            if(high) ++fonts[c.text_state->font_reference];
            formatted+=text.size()>18 && text.starts_with("\xff\xff\xff");
        }
    }
    std::cout<<"texts="<<texts<<" extended="<<extended<<" formatted="<<formatted<<'\n';
    for(auto [value,count]:bytes) std::cout<<"byte="<<value<<" count="<<count<<'\n';
    for(const auto& [font,count]:fonts) std::cout<<"font="<<font<<" objects="<<count<<'\n';
}

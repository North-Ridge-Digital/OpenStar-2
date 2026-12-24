#include "videlicet/peak_writer.hpp"
#include <filesystem>
#include <iostream>
int main(int argc,char** argv) {
    std::size_t files=0,failures=0,bytes=0;
    for(int i=1;i<argc;++i) for(const auto& entry:std::filesystem::recursive_directory_iterator(argv[i])) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        try {
            const auto original=videlicet::peak::load(entry.path());
            const auto encoded=videlicet::peak::encode_file(original.header,original.payload);
            const auto reread=videlicet::peak::load(encoded);
            if(reread.payload!=original.payload || reread.header.type_id!=original.header.type_id ||
               reread.header.kind!=original.header.kind || reread.header.version!=original.header.version ||
               reread.header.flags!=original.header.flags || reread.header.block_size!=original.header.block_size)
                throw std::runtime_error("payload/header roundtrip mismatch");
            bytes+=original.payload.size();++files;
        } catch(const std::exception& e) {++failures;std::cerr<<entry.path()<<": "<<e.what()<<'\n';}
    }
    std::cout<<"files="<<files<<" payload_bytes="<<bytes<<" failures="<<failures<<'\n';
    return failures?1:0;
}

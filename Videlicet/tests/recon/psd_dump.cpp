// usage: psd_dump <file.psd> <out dir>: CVPhotoshopFileReader (src/psd_reader.cpp) over the file; writes <out>/<n>.raw (the record's pixels, rows bottom first) for every
// layer and, last, the combined image, and prints "n<TAB>name<TAB>width<TAB>height<TAB>bytes per pixel". tests/recon/psd_check.py compares them with independent decoders.
#include "videlicet/psd_reader.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char** argv){
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(in)),{});
    try{
        auto L=videlicet::runtime::psd::read_all(b);
        for(std::size_t i=0;i<L.size();++i){
            std::cout<<i<<"\t"<<L[i].name<<"\t"<<L[i].width()<<"\t"<<L[i].height()<<"\t"<<L[i].bytes_per_pixel<<"\n";
            std::ofstream o(std::string(argv[2])+"/"+std::to_string(i)+".raw",std::ios::binary);
            o.write((const char*)L[i].pixels.data(),L[i].pixels.size());
        }
    }catch(const std::exception&e){std::cout<<"ERROR "<<e.what()<<"\n";return 1;}
}

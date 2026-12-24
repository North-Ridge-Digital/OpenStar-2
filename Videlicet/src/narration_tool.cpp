// Stand-alone narration tool (same code as `videlicet narration ...`, without the renderer):
//   videlicet_narration plan|batch|inventory ...
#include <exception>
#include <iostream>
#include <vector>

namespace videlicet::narration {int narration_main(int argc,char** argv);}

int main(int argc,char** argv) {
    try {
        std::vector<char*> args;
        args.push_back(argv[0]);
        static char verb[]="narration";
        args.push_back(verb);
        for(int i=1;i<argc;++i) args.push_back(argv[i]);
        args.push_back(nullptr);
        return videlicet::narration::narration_main(int(args.size())-1,args.data());
    } catch(const std::exception& ex) {
        std::cerr<<"error: "<<ex.what()<<'\n';
        return 1;
    }
}

#include "videlicet/controller_replay.hpp"
#include <iostream>
int main() {
    try {
        const auto replay=videlicet::presentation::read_controller_replay(std::cin);
        std::size_t rows=0;for(const auto& target:replay.targets) rows+=target.data.size();
        std::cout<<"targets="<<replay.targets.size()<<" rows="<<rows<<" commands="<<replay.commands.size()<<'\n';
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}

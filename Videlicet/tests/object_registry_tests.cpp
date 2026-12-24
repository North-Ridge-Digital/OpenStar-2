#include "videlicet/object_registry.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/session.hpp"
#include "videlicet/image_pool.hpp"
#include <fstream>
#include <iostream>
#include <source_location>
#include <thread>
#include <set>
using namespace videlicet::runtime;
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value)throw std::runtime_error("object registry assertion at "+std::to_string(at.line()));
}
template<class F> void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}check(failed);}
int main(int argc,char** argv){try {
    ObjectRegistry native;check(native.state()==ObjectRegistry::State{500000,0,1,0,0});
    check(native.find(-1)==nullptr && native.find(0)==nullptr && native.find(500000)==nullptr);
    rejects([&]{native.insert(nullptr);});rejects([&]{native.reserve_free(-1);});
    std::ofstream fixture;if(argc>1){fixture.open(argv[1]);check(bool(fixture));}
    std::size_t samples=0;
    const auto insert=[&](ObjectRegistry& registry,void* pointer) {
        const auto before=registry.state();std::string occupied;
        if(fixture.is_open())for(int i=0;i<before.capacity;++i)occupied+=registry.find(i)?'1':'0';
        const auto id=registry.insert(pointer);const auto after=registry.state();
        if(fixture.is_open())fixture<<before.capacity<<'\t'<<before.maximum<<'\t'<<before.seek<<'\t'<<before.last_seek<<'\t'<<occupied
            <<'\t'<<id<<'\t'<<after.maximum<<'\t'<<after.seek<<'\t'<<after.last_seek<<'\n';
        ++samples;return id;
    };
    std::vector<int> objects(5000);ObjectRegistry small(8);
    for(int i=0;i<8;++i)check(insert(small,&objects[i])==i+1);
    check(small.state()==ObjectRegistry::State{13,9,9,9,8});
    check(!small.erase(2,&objects[4]) && small.find(2)==&objects[1]);
    check(small.erase(2,&objects[1]));
    for(int i=8;i<12;++i)check(insert(small,&objects[i])==i+1);
    check(insert(small,&objects[12])==2); // Vacant ID is reused after wrap.
    check(small.state().maximum==13 && small.state().seek==3);
    check(insert(small,&objects[13])==13 && small.state().capacity==21);
    const auto before_delete=small.state();check(small.erase(13,&objects[13]));check(small.state()==before_delete);
    ObjectRegistry remap(8);check(insert(remap,&objects[0])==1);check(insert(remap,&objects[1])==2);
    check(remap.adopt_saved_id(2,1,&objects[1])==2);
    check(remap.adopt_saved_id(2,40,&objects[1])==40);
    check(remap.state()==ObjectRegistry::State{61,41,2,3,2});
    check(remap.find(2)==nullptr && remap.find(40)==&objects[1]);
    remap.reserve_free(60);check(remap.state().capacity==63 && remap.state().allocated==41);
    check(remap.adopt_saved_id(40,0,&objects[1])==0 && remap.find(0)==&objects[1]);
    rejects([&]{remap.adopt_saved_id(1,-1,&objects[0]);});
    // The 500000-slot table is logical (touched prefix only): far-apart slots stay independent.
    ObjectRegistry wide;check(wide.insert(&objects[0])==1);
    check(wide.adopt_saved_id(1,499999,&objects[0])==499999);
    check(wide.find(499999)==&objects[0] && wide.find(1)==nullptr && wide.find(250000)==nullptr);
    check(wide.state().capacity==500000 && wide.state().allocated==500000);
    check(!wide.erase(250000,&objects[0]) && wide.erase(499999,&objects[0]) && wide.find(499999)==nullptr);
    check(wide.insert(&objects[1])==2);
    // Deliberately pathological native scan: a full table with last_seek == 1.
    ObjectRegistry cycle(3);insert(cycle,&objects[0]);insert(cycle,&objects[1]);
    cycle.erase(1,&objects[0]);check(insert(cycle,&objects[2])==1);
    const auto frozen=cycle.state();rejects([&]{cycle.insert(&objects[3]);});check(cycle.state()==frozen);
    // Sequence fixtures include vacant slots, wrapping, reserves and growth.
    ObjectRegistry sequence(8);std::vector<int> ids;std::uint32_t rng=812;
    for(int i=0;i<2500;++i) {
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        if(i%31==0)sequence.reserve_free(5);
        if(i%3==0 && !ids.empty()) {
            const auto pick=rng%ids.size();check(sequence.erase(ids[pick],sequence.find(ids[pick])));
            ids.erase(ids.begin()+pick);
        }
        ids.push_back(insert(sequence,&objects[i]));
    }
    // Shared identity domain across owners; registry never owns their lifetime.
    auto registry=std::make_shared<ObjectRegistry>();
    int external_object;const auto external_id=registry->insert(&external_object);
    auto first=StillPicture::create_api_image(4,4,0x1908,false,registry);
    auto second=StillPicture::create_api_image(4,4,0x1908,false,registry);
    check(first->system_number()!=second->system_number() && first->system_number()!=external_id);
    const auto id=first->system_number();check(registry->find(id)==first.get());
    auto retained=first;first.reset();check(registry->find(id)==retained.get());
    retained.reset();check(registry->find(id)==nullptr && registry->find(second->system_number())==second.get());
    second->adopt_saved_system_number(900);check(registry->find(900)==second.get() && second->system_number()==900);
    second.reset();check(registry->find(900)==nullptr);
    const auto previous=registry->state();
    rejects([&]{StillPicture::create_api_image(0xffffffffu,0xffffffffu,0x1908,false,registry);});
    check(registry->find(previous.seek)==nullptr); // Failed factory unregisters.
    // Concurrent registration uses one lock and cannot allocate duplicate IDs.
    std::vector<std::thread> threads;std::vector<std::vector<int>> allocated(4);
    for(int t=0;t<4;++t)threads.emplace_back([&,t]{for(int i=0;i<100;++i)allocated[t].push_back(registry->insert(&objects[t*100+i]));});
    for(auto& thread:threads)thread.join();std::set<int> unique;
    for(const auto& ids:allocated)for(auto value:ids)check(unique.insert(value).second);
    auto session_objects=std::make_shared<ObjectRegistry>(8);
    videlicet::scene::Scene scene;scene.containers.resize(1);scene.containers[0].texture_refs={"#8409"};
    {
        auto pool=std::make_shared<ImagePool>(session_objects);
        videlicet::Session a(session_objects,pool),b(session_objects,pool);
        a.replace(scene);const auto first_id=pool->ids().at(0);
        auto owner=pool->find(first_id);check(session_objects->find(first_id)==owner.get());
        b.replace(scene);const auto second_id=pool->ids().at(1);
        check(first_id!=second_id && session_objects->find(second_id));
        a.replace({});check(session_objects->find(first_id)==nullptr && session_objects->find(second_id)!=nullptr);
        b.replace(scene);check(session_objects->find(second_id)==nullptr && pool->ids().size()==1);
        b.replace({});check(pool->ids().empty());
    }
    if(fixture.is_open()){fixture.close();check(bool(fixture));}
    std::cout<<"Object registry tests passed; native allocation fixtures="<<samples<<'\n';
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

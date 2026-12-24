#include "videlicet/image_pool.hpp"
#include "videlicet/picture_reference.hpp"
#include "videlicet/session.hpp"
#include "videlicet/texture_manager_slots.hpp"
#include <iostream>
#include <source_location>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
using namespace videlicet::runtime;
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value)throw std::runtime_error("image pool assertion at "+std::to_string(at.line()));
}
template<class F> void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}check(failed);}
int main(){try {
    auto objects=std::make_shared<ObjectRegistry>();
#ifdef _WIN32
    // Each render pass creates a short-lived pool. Exercise recursive
    // cleanup -> close and ensure destruction releases its OS resources.
    const auto cycle=[&]{ImagePool pool(objects);pool.create();pool.cleanup();};
    cycle();
    DWORD before=0,after=0;
    check(GetProcessHandleCount(GetCurrentProcess(),&before));
    for(int i=0;i<1000;++i)cycle();
    check(GetProcessHandleCount(GetCurrentProcess(),&after));
    std::cout<<"1000 image pools: handles "<<before<<" -> "<<after<<"\n";
    check(after<=before+4);
#endif
    ImagePool pool(objects);
    check(pool.auto_free() && pool.which_element()==0 && objects->find(pool.system_number()));
    auto image=pool.create_api_image(4,4,0x1908);
    const auto id=image->system_number();
    check(image->name().empty() && image->location()=="#"+std::to_string(id));
    check(image->reference_count()==0 && image->change_state().value()==4);
    check(image->original().has_data());
    check(pool.change_state().value()==4 && pool.saved_change(0)==0);
    {PictureReference lease(image);check(image->reference_count()==1);}
    check(image->closed() && !pool.find(id) && !objects->find(id));
    check(!image->original().has_data());
    rejects([&]{PictureReference lease(image);});rejects([&]{image->save_tags();});
    pool.set_auto_free(false);
    image=pool.create();const auto retained_id=image->system_number();
    {PictureReference lease(image);}
    check(!image->closed() && pool.find(retained_id)==image);
    const auto change=pool.change_state().value();image->change_state().changed();
    check(pool.change_state().value()==change); // Zero references detach change parent.
    image.reset();pool.set_auto_free(true);
    check(bool(pool.find(retained_id))); // Enabling auto-free is not a sweep.
    check(pool.close(retained_id));
    image=pool.create();pool.set_background_loading(true);
    {PictureReference lease(image);}
    check(!image->closed());pool.set_background_loading(false);check(!image->closed());
    pool.set_background_loading(true);check(!pool.close(image->system_number()));
    check(pool.close(image->system_number(),true));pool.set_background_loading(false);
    auto a=pool.create(),b=pool.create(),c=pool.create();
    a->set_location("Case");b->set_location("case");c->set_location(std::string("Case\0suffix",11));
    check(pool.has_location("Case")==0 && pool.has_location("case")==1);
    check(pool.has_location("CASE")==-1 && pool.has_location(c.get())==2);
    check(pool.close(a->system_number()) && pool.has_location("Case")==0);
    check(pool.which_element()==2 && pool.ids().at(0)==c->system_number());
    check(!pool.find(pool.system_number()) && !pool.find(-1));
    std::vector<std::string> events;ImagePool* observed=nullptr;std::shared_ptr<StillPicture> watched;
    ImagePool ordered(objects,{
        [&](std::string_view message){check(observed->find(watched->system_number())==watched);check(objects->find(watched->system_number())==watched.get());events.emplace_back(message);},
        [&](StillPicture& retiring){check(!observed->find(retiring.system_number()));check(objects->find(retiring.system_number())==&retiring);events.push_back("retire");},
        [&]{check(watched->closed() && !objects->find(watched->system_number()));events.push_back("memory");}
    });observed=&ordered;watched=ordered.create();watched->set_location("sample");watched->set_has_icon(true);
    {PictureReference lease(watched);}
    check(events==std::vector<std::string>{"ICON_DELETE IMAGE*sample","retire","memory"});
    events.clear();watched=ordered.create();watched->set_is_db(true);watched->set_has_icon(true);
    {PictureReference lease(watched);}
    check(events==std::vector<std::string>{"retire","memory"});
    ImagePool failing(objects,{[](std::string_view){throw std::runtime_error("host callback failed");},{},{}});
    auto failure=failing.create();failure->set_has_icon(true);
    {PictureReference lease(failure);}
    check(!failure->closed() && failure->reference_count()==0);
    rejects([&]{failing.rethrow_pending_error();});failing.rethrow_pending_error();
    failure->set_has_icon(false);check(failing.close(failure->system_number()));
    auto gpu=pool.create();gpu->texture_handles().set_handle(0,123);
    {PictureReference lease(gpu);}
    check(!gpu->closed());rejects([&]{pool.rethrow_pending_error();});
    // Do not silently discard live GPU handles without a host retirement path.
    rejects([&]{pool.close(gpu->system_number());});
    auto negative=pool.create();check(negative->release_reference()==-1);
    check(!negative->closed());check(pool.close(negative->system_number()));
    auto forced=pool.create();PictureReference outstanding(forced);
    check(pool.close(forced->system_number()));outstanding.reset();check(forced->reference_count()==0);
    std::shared_ptr<StillPicture> pin;int retired_pool;
    {ImagePool temporary(objects);retired_pool=temporary.system_number();pin=temporary.create();}
    check(pin->closed() && !objects->find(pin->system_number()) && !objects->find(retired_pool));
    auto shared_pool=std::make_shared<ImagePool>(objects);shared_pool->set_auto_free(false);
    videlicet::scene::Scene source;source.containers.resize(1);source.containers[0].texture_refs={"#8409"};
    {videlicet::Session session(objects,shared_pool);session.replace(source);
     check(shared_pool->ids().size()==1);session.replace({});check(shared_pool->ids().size()==1);}
    check(shared_pool->find(shared_pool->ids().at(0))->reference_count()==0);
    check(shared_pool->close(shared_pool->ids().at(0)));
    rejects([&]{videlicet::Session mismatch(std::make_shared<ObjectRegistry>(),shared_pool);});
    TextureManagerSlots manager;std::vector<std::uint32_t> deleted;
    std::vector<std::string> destruction;
    ImagePool managed(objects,{{},
        [&](StillPicture& picture){
            check(!picture.original().has_data() && !picture.prepared().has_data());
            check(objects->find(picture.system_number())==&picture);
            destruction.push_back("retire");manager.retire_picture(picture.texture_handles());
        },[&]{destruction.push_back("memory");},
        [&](StillPicture& picture){check(picture.original().has_data());destruction.push_back("removeImageItem");}
    });
    auto textured=managed.create_api_image(4,4,0x1908);
    const auto destroy=[&](auto handle){deleted.push_back(handle);};
    const auto h1=manager.define(textured->texture_handles(),17,[](auto){return 64u;},destroy);
    const auto h2=manager.define(textured->texture_handles(),29,[](auto){return 32u;},destroy);
    {PictureReference lease(textured);}
    check(textured->closed() && textured->texture_handles().record_count()==0);
    check(destruction==std::vector<std::string>{"removeImageItem","retire","memory"});
    check(manager.used_bytes()==0 && manager.allocated_bytes()==96 && deleted.empty());
    check(manager.entry(h1).state==TextureManagerSlots::State::retired && manager.entry(h2).state==TextureManagerSlots::State::retired);
    manager.delete_pending(destroy);
    check(deleted==std::vector<std::uint32_t>{h1,h2} && manager.allocated_bytes()==0);
    PictureTextureHandles dispatch(false);std::vector<std::uint32_t> removed;
    dispatch.set_handle(1,7);dispatch.set_handle(2,7);dispatch.set_handle(3,0);
    dispatch.retire(true,[&](auto h){removed.push_back(h);});
    check(removed==std::vector<std::uint32_t>{7,7,0});
    dispatch.retire(true,{}); // Already empty: no callback required.
    dispatch.set_handle(1,7);dispatch.retire(false,{});check(dispatch.record_count()==0);
    PictureTextureHandles global(true);global.set_handle(1,8);global.set_handle(2,9);removed.clear();
    global.retire(true,[&](auto h){removed.push_back(h);});check(removed==std::vector<std::uint32_t>{9});
    dispatch.set_handle(1,7);rejects([&]{dispatch.retire(true,{});});check(dispatch.record_count()==1);
    std::vector<std::string> sweep_events;unsigned updates=0;
    ImagePool sweep_pool(objects,{[&](std::string_view text){sweep_events.emplace_back(text);},{},[&]{++updates;},{}});
    sweep_pool.set_auto_free(false);
    auto zero=sweep_pool.create(),live=sweep_pool.create(),tail=sweep_pool.create();
    zero->set_location("zero");tail->set_location("tail");
    PictureReference live_lease(live);
    sweep_pool.set_background_loading(true);
    check(!sweep_pool.cleanup(true) && sweep_pool.ids().size()==3 && updates==0);
    sweep_pool.set_background_loading(false);
    check(sweep_pool.cleanup(false));
    check(zero->closed() && tail->closed() && !live->closed() && updates==1);
    check(sweep_events==std::vector<std::string>{"ICON_DELETE IMAGE*zero","ICON_DELETE IMAGE*tail"});
    check(sweep_pool.which_element()==2 && sweep_pool.ids()==std::vector<std::int32_t>{live->system_number()});
    live->set_is_db(true);live_lease.reset();
    check(sweep_pool.cleanup(true) && live->closed() && updates==2 && sweep_events.size()==2);
    check(sweep_pool.cleanup() && updates==3); // Empty sweep still reports memory.
    auto below_zero=sweep_pool.create();below_zero->release_reference();
    check(sweep_pool.cleanup() && !below_zero->closed() && updates==4);
    ImagePool saving(objects);auto saved=saving.create_api_image(2,2,0x1908);
    std::vector<std::uint8_t> pixels(16,0xfe);saved->original().write(pixels);
    std::vector<std::string> save_events;std::vector<std::uint8_t> saved_bytes;
    ImagePool::SaveOperations storage;storage.directory="pool/IMAGE";storage.container_compression=6;
    storage.create_directory=[&](std::string_view path){save_events.push_back("directory:"+std::string(path));};
    storage.save_icon=[&](StillPicture& image,std::string_view location){
        check(&image==saved.get() && image.is_db() && image.location()==location);
        save_events.push_back("icon:"+std::string(location));
    };
    storage.write_image=[&](std::string_view path,std::span<const std::uint8_t> bytes){
        save_events.push_back("write:"+std::string(path));saved_bytes.assign(bytes.begin(),bytes.end());
    };
    check(!saving.save_api_image(saved->system_number(),std::nullopt,storage) && save_events.empty());
    check(!saving.save_to_database(-1,"bad",{}) && save_events.empty());
    const auto change_before_save=saved->change_state().value();
    check(saving.save_api_image(saved->system_number(),"radar/frame",storage));
    check(save_events==std::vector<std::string>{"directory:pool/IMAGE/radar","icon:radar/frame","write:pool/IMAGE/radar/frame.peak"});
    check(saved->name()=="radar/frame" && saved->change_state().value()==change_before_save);
    const auto file=videlicet::peak::load(saved_bytes);check(file.header.kind=="Peak_Image");
    bool found_pixels=false;for(const auto& node:videlicet::peak::parse_tags(file.payload).nodes)
        if(node.group==7 && node.subtype==6){check(node.raw==pixels);found_pixels=true;}
    check(found_pixels);
    saved->set_name("display-only");save_events.clear();storage.on_air=true;storage.save_icon={};
    check(saving.save_api_image(saved->system_number(),std::nullopt,storage));
    check(save_events==std::vector<std::string>{"directory:pool/IMAGE/radar","write:pool/IMAGE/radar/frame.peak"});
    check(ImagePool::filename("db/","/x.peak")=="db//x.peak.peak");
    check(ImagePool::filename("db","")=="db/.peak");
    check(ImagePool::filename("db","a\\b")=="db/a\\b.peak");
    storage.write_image=[](auto,auto){throw std::runtime_error("disk full");};
    rejects([&]{saving.save_api_image(saved->system_number(),"failed",storage);});
    check(saved->name()=="failed" && saved->location()=="failed" && saved->is_db());
    storage.on_air=false; // Missing icon backend is explicit, not a skipped effect.
    rejects([&]{saving.save_api_image(saved->system_number(),"",storage);});
    check(saved->name().empty() && saved->location().empty());
    std::cout<<"Image pool lifecycle tests passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

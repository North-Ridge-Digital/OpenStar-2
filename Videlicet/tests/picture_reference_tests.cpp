#include "videlicet/object_references.hpp"
#include "videlicet/still_texture.hpp"
#include "videlicet/runtime.hpp"
#include <fstream>
#include <iostream>
#include <source_location>
using namespace videlicet;
void check(bool value,const std::source_location at=std::source_location::current()) {
    if(!value)throw std::runtime_error("picture reference assertion at "+std::to_string(at.line()));
}
int main(int argc,char** argv){try{
    std::ofstream fixture;if(argc>1){fixture.open(argv[1]);check(bool(fixture));}
    runtime::ObjectReferences refs;
    for(unsigned i=0;i<65536;++i) {
        const auto before=refs.value();const auto warnings=refs.negative_releases();refs.create();
        const auto added=refs.value(),removed=refs.release();check(removed==before);
        check(refs.negative_releases()-warnings==unsigned(removed<0));
        if(fixture.is_open())fixture<<before<<'\t'<<added<<'\t'<<removed<<'\t'<<(removed<0)<<'\n';
        refs.create();
    }
    check(refs.value()==0);
    auto a=runtime::StillPicture::create_api_image(4,4,0x1908);
    auto b=runtime::StillPicture::create_api_image(4,4,0x1908);
    runtime::ObjectChange parent;a->change_state().set_parent(&parent);
    check(a->reference_count()==0);
    auto pin=a;check(a->reference_count()==0); // shared_ptr is not a Viz reference.
    {
        runtime::PictureReference first(a);check(a->reference_count()==1);
        auto copy=first;check(a->reference_count()==2);
        auto moved=std::move(copy);check(a->reference_count()==2 && !copy);
        moved=first;check(a->reference_count()==2);
        first.reset();check(a->reference_count()==1 && a->change_state().parent()==&parent);
    }
    check(a->reference_count()==0 && !a->change_state().parent());
    {
        runtime::PictureReference staged;staged.assign_unreferenced(a);check(a->reference_count()==0);
        staged=a;check(a->reference_count()==1);
    }
    {
        runtime::StillTexture first,second;
        first.set_image(a,false,[&]{check(a->reference_count()==0);},[&]{check(a->reference_count()==1);});
        second.set_image(a,false,[&]{check(a->reference_count()==1);},[&]{check(a->reference_count()==2);});
        first.set_image(a,false,[]{throw std::runtime_error("same-image callback");},[]{});
        check(a->reference_count()==2);
        first.set_image(b,false,[&]{check(a->reference_count()==1 && b->reference_count()==0);},[&]{check(b->reference_count()==1);});
        second.set_image({},false,[&]{check(a->reference_count()==0);},[]{});
        check(a->reference_count()==0 && b->reference_count()==1);
    }
    check(b->reference_count()==0);
    // Recover safely if a diagnostic rebuild callback throws before acquisition.
    {
        runtime::StillTexture interrupted;bool failed=false;
        try{interrupted.set_image(a,false,[]{throw std::runtime_error("interrupted rebuild");},[]{});}catch(const std::runtime_error&){failed=true;}
        check(failed && a->reference_count()==0);
    }
    check(a->reference_count()==0 && !a->negative_reference_releases());
    a->change_state().set_parent(&parent);check(a->release_reference()==-1);
    check(a->negative_reference_releases()==1 && a->change_state().parent()==&parent);
    a->create_reference();check(a->reference_count()==0 && a->change_state().parent()==&parent);
    scene::Scene scene;scene.containers.resize(1);scene.containers[0].texture_refs={"#84"};
    std::shared_ptr<runtime::StillPicture> saved;
    {
        runtime::Instance instance(scene);saved=instance.texture_created_picture(0);check(saved->reference_count()==1);
        {auto copied=instance;check(saved->reference_count()==2);copied.set_texture_image(0,"IMAGE*other");check(saved->reference_count()==1);}
        instance.seek_stage(0);check(saved->reference_count()==1);
    }
    check(saved->reference_count()==0);
    if(fixture.is_open()){fixture.close();check(bool(fixture));}
    std::cout<<"Picture reference tests passed; counter states=65536\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

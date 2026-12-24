#include "videlicet/render.hpp"
#include <iostream>
#include "../text_texture_fixture.hpp"
int main(int argc,char** argv) {
    using namespace videlicet;
    try {
        if(argc!=3) return 2;
        test_text_material_textures();
        const auto pool=std::filesystem::current_path()/"text-texture-test-pool";
        if(!std::filesystem::exists(pool/"FONT/probe-font.peak"))
        std::filesystem::copy_file(std::filesystem::path(argv[1])/"FONT/domesticSD/AkzidenzGroteskBE-BoldCn-Regular.peak",
                                   pool/"FONT/probe-font.peak",std::filesystem::copy_options::overwrite_existing);
        if(peak::load(pool/"FONT/probe-font.peak").payload!=peak::load(std::filesystem::path(argv[1])/
                "FONT/domesticSD/AkzidenzGroteskBE-BoldCn-Regular.peak").payload)
            throw std::runtime_error("cached probe font differs from source; use a fresh working directory");
        scene::Scene source;source.containers.resize(1);source.roots={0};
        auto& c=source.containers[0];c.geometry_kind=2;c.geometry_active=true;c.text_state.emplace();
        auto& t=*c.text_state;t.text="Viz Engine";t.orientation=3;t.font_reference="FONT*probe-font";
        c.color=std::array<float,4>{1,1,1,1};c.material_enabled=true;c.texture_active=true;
        c.texture_refs={"IMAGE*stripe"};c.texture_state.emplace();c.texture_state->type=1;c.texture_state->wrap=0x2900;
        c.texture_state->scale_x=0.15f;c.texture_state->scale_y=2;
        const auto draw=[&] {
            auto result=render::frame(runtime::Instance(source),pool,320,240);
            if(result.drawn!=1 || result.skipped) {
                for(const auto& warning:result.warnings) std::cerr<<warning<<'\n';
                throw std::runtime_error("real-font material probe skipped text");
            }
            return result.image;
        };
        const auto face=draw();
        t.drop_shadow=true;t.use_soft_shadow=true;t.soft_shadow_level=1;t.shadow_direction=315;t.shadow_distance=20;
        t.shadow_color=std::array<float,4>{0,1,0,1};
        const auto mixed=draw();unsigned material_pixels=0,shadow_pixels=0;
        render::save_png(argv[2],mixed);
        for(std::size_t i=0;i<face.rgba.size();i+=4) {
            if(face.rgba[i+1]<5 && (face.rgba[i]>30 || face.rgba[i+2]>30)) {
                ++material_pixels;
                if(!std::equal(face.rgba.begin()+i,face.rgba.begin()+i+3,mixed.rgba.begin()+i))
                {
                    std::cerr<<"pixel="<<i/4<<" base="<<unsigned(face.rgba[i])<<','<<unsigned(face.rgba[i+1])<<','<<unsigned(face.rgba[i+2])
                        <<" mixed="<<unsigned(mixed.rgba[i])<<','<<unsigned(mixed.rgba[i+1])<<','<<unsigned(mixed.rgba[i+2])<<'\n';
                    throw std::runtime_error("soft-shadow atlas contaminated polygon material face");
                }
            }
            shadow_pixels+=mixed.rgba[i+1]>30 && mixed.rgba[i+1]>mixed.rgba[i]+20 && mixed.rgba[i+1]>mixed.rgba[i+2]+20;
        }
        if(material_pixels<100 || shadow_pixels<20) throw std::runtime_error("mixed-pass probe lacked face/shadow coverage");
        render::save_png(argv[2],mixed);
        // Reverse mix: hard material shadow then atlas face.
        t.font_style=0;t.drop_shadow=false;const auto atlas=draw();
        t.drop_shadow=true;t.use_soft_shadow=false;t.shadow_color=std::array<float,4>{1,1,1,1};
        t.shadow_direction=270;t.shadow_distance=150; // separate shadow from antialiased face coverage
        const auto hard=draw();unsigned white=0,changed=0;
        for(std::size_t i=0;i<atlas.rgba.size();i+=4) {
            // With a nonoverlapping shadow, even partial face coverage must
            // retain its original background and atlas sampling.
            if(atlas.rgba[i]>80 && atlas.rgba[i+1]>80 && atlas.rgba[i+2]>80) {
                ++white;
                if(!std::equal(atlas.rgba.begin()+i,atlas.rgba.begin()+i+3,hard.rgba.begin()+i))
                    throw std::runtime_error("hard material shadow contaminated atlas face");
            }
            changed+=!std::equal(atlas.rgba.begin()+i,atlas.rgba.begin()+i+3,hard.rgba.begin()+i);
        }
        if(white<100 || changed<20) throw std::runtime_error("reverse mixed-pass probe lacked coverage");
        std::cout<<"material_pixels="<<material_pixels<<" soft_shadow_pixels="<<shadow_pixels<<" atlas_pixels="<<white<<" hard_shadow_changed="<<changed<<'\n';
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}

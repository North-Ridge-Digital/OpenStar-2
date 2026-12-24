#include "videlicet/render.hpp"
#include <iostream>
int main(int argc,char** argv) {
    try {
        if(argc<3 || argc>5) return 2;
        videlicet::scene::Scene source;
        source.containers.resize(1);source.roots={0};
        auto& c=source.containers[0];c.geometry_kind=2;c.geometry_active=true;
        c.text_state.emplace();auto& text=*c.text_state;
        text.text="Viz Engine 0123456789";text.orientation=3;
        text.stored_fields[0x5a]={46}; // original operator>>(evFile&, char&)
        if(argc>=4) text.font_style=std::stoi(argv[3]);
        const bool smooth=argc==5 && std::string(argv[4])=="smooth";
        const bool sharpen=argc==5 && std::string(argv[4])=="sharpen";
        if(sharpen) text.sharpen=80;
        if(smooth) text.text_quality=1;
        if(argc==5 && std::string(argv[4])=="box") {
            text.text="Viz Engine Viz Engine";
            text.box_active=true;text.box_width=180;text.box_height=300;
        }
        const bool soft=argc==5 && std::string(argv[4])=="soft";
        const bool shadow=soft || (argc==5 && std::string(argv[4])=="shadow");
        if(shadow) {
            text.drop_shadow=true;text.shadow_color=std::array<float,4>{0,1,0,1};
            text.shadow_distance=12;text.shadow_direction=315;
            text.use_soft_shadow=soft;text.soft_shadow_level=1;
        }
        if(argc==5) {
            text.has_character_properties=true;text.character_properties.resize(3);
            text.character_properties[0].use_alpha=1;text.character_properties[0].alpha=0;
            text.character_properties[1].use_color=1;text.character_properties[1].color={1,0,0};
            text.character_properties[2].kerning=10;
            if(std::string(argv[4])=="transforms") {
                text.character_properties[2].use_rotation=1;text.character_properties[2].rotation.z=30;
                text.character_properties[2].use_center=10;
                text.character_properties[2].use_scaling=1;text.character_properties[2].scaling={1.2f,1.2f,1};
            }
        }
        text.font_reference="FONT*domesticSD/AkzidenzGroteskBE-BoldCn-Regular";
        if(argc==5 && std::string(argv[4])=="bytes") {
            text.font_reference="FONT*domesticSD/HelveticaNeue-BoldCond";
            text.text="\xb0 \xba";text.has_character_properties=false;text.character_properties.clear();
            text.bounds_method=1;
        }
        c.transform.scaling=videlicet::scene::Vec3{0.5f,0.5f,0.5f};
        if(argc==5 && std::string(argv[4])=="bytes") c.transform.scaling=videlicet::scene::Vec3{2,2,2};
        if(argc==5 && std::string(argv[4])=="culling") {
            text.bounds_method=1;
            if(videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]).drawn!=1)
                throw std::runtime_error("visible text unexpectedly culled");
            c.transform.position=videlicet::scene::Vec3{1000,0,0};
            if(videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]).drawn!=0)
                throw std::runtime_error("offscreen text not culled");
            source.culling=false;
            if(videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]).drawn!=1)
                throw std::runtime_error("scene culling disable ignored for text");
            source.culling=true;
            text.character_properties[1].use_position=1;
            text.character_properties[1].position={-2000,0,0};
            const auto visible=videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);
            if(visible.drawn!=1) throw std::runtime_error("character transform omitted from text bounds");
            std::size_t red=0;
            for(std::size_t i=0;i<visible.image.rgba.size();i+=4)
                red+=visible.image.rgba[i]>80 && visible.image.rgba[i+1]<20;
            if(red<100) throw std::runtime_error("moved character not visibly drawn");
            videlicet::render::save_png(argv[2],visible.image);
            text.character_properties.clear();text.has_character_properties=false;
            text.drop_shadow=true;text.shadow_color=std::array<float,4>{0,1,0,1};
            text.shadow_direction=180;text.shadow_distance=2000;text.use_soft_shadow=true;
            const auto shadow_visible=videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);
            std::size_t green=0;
            for(std::size_t i=0;i<shadow_visible.image.rgba.size();i+=4)
                green+=shadow_visible.image.rgba[i]<20 && shadow_visible.image.rgba[i+1]>80;
            if(shadow_visible.drawn!=1 || green<100) throw std::runtime_error("visible shadow omitted from offscreen text bounds");
            text.drop_shadow=false;text.text="i";text.character_properties.resize(1);
            text.character_properties[0].use_position=1;text.character_properties[0].position={-2000,0,0};
            if(videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]).drawn!=1)
                throw std::runtime_error("single printable glyph lost terminal-newline bounds behavior");
            text.text="";
            if(videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]).drawn!=0)
                throw std::runtime_error("empty offscreen text bounds not zeroed");
            std::cout<<"text_culling_passed red_pixels="<<red<<'\n';return 0;
        }
        if(argc==5 && std::string(argv[4])=="atlas_override") {
            text.font_style=0;
            const auto frame=[&] {return videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);};
            const auto baseline=frame();
            c.texture_active=true;c.texture_refs={"IMAGE*domesticSDAds/720x486_Placeholder"};
            c.texture_state.emplace();c.texture_state->type=99; // must not configure overridden mapping
            const auto overridden=frame();
            if(overridden.drawn!=1 || overridden.skipped || baseline.image.rgba!=overridden.image.rgba)
                throw std::runtime_error("font atlas did not override material texture");
            text.drop_shadow=true;text.use_soft_shadow=true;text.soft_shadow_level=1;
            text.shadow_color=std::array<float,4>{0,1,0,1};text.shadow_distance=15;
            c.texture_active=false;const auto shadow_base=frame();
            c.texture_active=true;const auto shadow_override=frame();
            if(shadow_override.drawn!=1 || shadow_override.skipped || shadow_base.image.rgba!=shadow_override.image.rgba)
                throw std::runtime_error("soft shadow failed independent atlas override");
            videlicet::render::save_png(argv[2],shadow_override.image);
            text.use_soft_shadow=false;
            const auto hard=frame();
            if(hard.skipped!=1 || hard.drawn!=0 || hard.warnings.empty())
                throw std::runtime_error("hard shadow local texture was silently ignored");
            text.drop_shadow=false;text.font_style=-1;
            if(frame().skipped!=1) throw std::runtime_error("polygon local texture was silently ignored");
            text.font_style=0;
            auto inherited=source;inherited.containers.resize(2);inherited.roots={1};
            inherited.containers[1].children={0};inherited.containers[0].parent=1;
            inherited.containers[1].texture_active=true;
            inherited.containers[1].texture_refs=c.texture_refs;inherited.containers[1].texture_state=c.texture_state;
            inherited.containers[0].texture_active=false;
            const auto parent=videlicet::render::frame(videlicet::runtime::Instance(inherited),argv[1]);
            if(parent.skipped || parent.drawn!=1 || parent.image.rgba!=baseline.image.rgba)
                throw std::runtime_error("inherited material texture changed atlas face");
            std::cout<<"atlas_override_passed face, soft-shadow, inherited; invalid local mapping guarded\n";return 0;
        }
        const auto result=videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);
        if(result.drawn!=1 || result.skipped!=0) {
            for(const auto& warning:result.warnings) std::cerr<<warning<<"\n";
            return 1;
        }
        std::size_t white=0,red=0,green=0;
        for(std::size_t i=0;i<result.image.rgba.size();i+=4) {
            if(result.image.rgba[i]>(text.font_style>=0?80:240)) ++white;
            if(result.image.rgba[i]>80 && result.image.rgba[i+1]<20) ++red;
            if(result.image.rgba[i]<20 && result.image.rgba[i+1]>80 && result.image.rgba[i+2]<20) ++green;
        }
        videlicet::render::save_png(argv[2],result.image);
        if(white<100) throw std::runtime_error("scene text did not produce visible pixels");
        if(text.has_character_properties && red<100) throw std::runtime_error("per-character color did not produce red pixels");
        if(shadow && green<100) throw std::runtime_error("separate shadow material did not produce green pixels");
        if(sharpen) {
            c.transform.scaling=videlicet::scene::Vec3{0.04f,0.04f,0.04f};
            text.sharpen=0;
            const auto unsharpened=videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);
            text.sharpen=100;
            const auto sharpened=videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);
            if(unsharpened.drawn!=1 || sharpened.drawn!=1) throw std::runtime_error("minified sharpen probe did not draw");
            std::size_t changed=0;
            for(std::size_t i=0;i<sharpened.image.rgba.size();i+=4)
                if(sharpened.image.rgba[i]!=unsharpened.image.rgba[i]) ++changed;
            if(changed==0) throw std::runtime_error("font sharpening did not change minified atlas sampling");
            std::cout<<"sharpen_changed_pixels="<<changed<<"\n";
        }
        if(smooth) {
            text.text_quality=0;
            const auto baseline=videlicet::render::frame(videlicet::runtime::Instance(source),argv[1]);
            const auto coverage=[](const auto& image) {
                std::size_t partial=0;
                for(std::size_t i=0;i<image.rgba.size();i+=4)
                    if(image.rgba[i]>20 && image.rgba[i]<230 && image.rgba[i]==image.rgba[i+1]) ++partial;
                return partial;
            };
            const auto before=coverage(baseline.image),after=coverage(result.image);
            if(after<=before) throw std::runtime_error("quality 1 did not add antialiased edge coverage");
            std::cout<<"partial_edge_pixels="<<before<<" -> "<<after<<"\n";
        }
        std::cout<<"drawn="<<result.drawn<<" bright_pixels="<<white<<" shadow_pixels="<<green<<"\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}

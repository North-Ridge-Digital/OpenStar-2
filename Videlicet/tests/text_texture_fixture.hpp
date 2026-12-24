#pragma once
#include "videlicet/image_reference.hpp"
#include "videlicet/texture_memory.hpp"
#include "videlicet/datatext.hpp"
#include "videlicet/dataimage.hpp"
#include "videlicet/dataswitch.hpp"
#include <bit>
#include <fstream>

inline void test_text_material_textures() {
    using namespace videlicet;
    const auto check=[](bool ok,const char* message) {if(!ok) throw std::runtime_error(message);};
    using Bytes=std::vector<std::uint8_t>;
    const auto pool=std::filesystem::current_path()/"text-texture-test-pool";
    std::filesystem::create_directories(pool/"FONT");std::filesystem::create_directories(pool/"IMAGE");
    const auto put=[](Bytes& b,std::uint32_t value) {for(unsigned k=0;k<4;++k) b.push_back(std::uint8_t(value>>(8*k)));};
    const auto save=[&](const char* kind,const std::filesystem::path& path,const Bytes& payload) {
        Bytes bytes{7,0,0xce,7};const std::string name=kind;bytes.insert(bytes.end(),name.begin(),name.end());
        bytes.resize(22);bytes.push_back('0');bytes.resize(28);put(bytes,102400);put(bytes,0x00120101);
        put(bytes,payload.size());put(bytes,0xffffffff);bytes.insert(bytes.end(),payload.begin(),payload.end());
        std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        check(bool(out),"text texture fixture write failed");
    };
    Bytes payload;
    const auto token=[&](unsigned g,unsigned t) {payload.insert(payload.end(),{254,std::uint8_t(g),std::uint8_t(t)});};
    const auto raw=[&](std::uint32_t value,unsigned size=4) {
        for(unsigned k=0;k<size;++k) {const auto b=std::uint8_t(value>>(8*k));payload.push_back(b);if(b==254) payload.push_back(b);}
    };
    const auto field=[&](unsigned g,unsigned t,std::uint32_t value,unsigned size=4) {token(g,t);raw(value,size);token(255-g,255-t);};
    token(7,1);raw(2);raw(2);token(248,254);field(7,2,0x1907);
    token(7,6);for(auto b:{255,0,0,0,0,255,255,0,0,0,0,255}) raw(b,1);token(248,249);
    save("Peak_Image",pool/"IMAGE"/"stripe.peak",payload);
    payload.clear();token(7,1);raw(3);raw(5);token(248,254);field(7,2,0x1907);
    token(7,6);
    for(unsigned y=0;y<5;++y) for(unsigned x=0;x<3;++x) {
        raw(x==0?255:0,1);raw(x==1?255:0,1);raw(x==2?255:0,1);
    }
    token(248,249);field(7,0x62,1,1);field(7,0x6c,0);
    save("Peak_Image",pool/"IMAGE"/"npot.peak",payload);
    payload.clear();token(7,1);raw(64);raw(64);token(248,254);field(7,2,0x1907);
    token(7,6);for(unsigned i=0;i<64*64;++i) {raw(0,1);raw(255,1);raw(0,1);}token(248,249);
    field(7,0x62,1,1);field(7,0x6c,0);
    save("Peak_Image",pool/"IMAGE"/"quality.peak",payload);
    payload.clear();token(7,1);raw(4);raw(4);token(248,254);field(7,2,0x1908);
    token(7,6);for(unsigned i=0;i<16;++i) {raw(0,1);raw(0,1);raw(255,1);raw(255,1);}token(248,249);
    field(7,0x6c,1);field(7,0x62,1,1);field(7,0x6f,1);field(7,0x6d,8);
    token(7,0x6e);for(auto b:{0,248,0,0,0,0,0,0}) raw(b,1);token(248,0x91);
    save("Peak_Image",pool/"IMAGE"/"saved-red.peak",payload);
    field(7,0x6c,4); // Unlocked load policy, so texture attachment chooses compression.
    save("Peak_Image",pool/"IMAGE"/"saved-unlocked.peak",payload);
    {
        bool compression=false;
        {render::detail::Context context(4,4);compression=context.picture_capability10;}
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& c=s.containers[0];c.geometry_kind=3;c.geometry_active=c.texture_active=true;
        c.texture_refs={"IMAGE*saved-red"};c.texture_state.emplace();c.texture_state->quality=2;c.texture_state->type=2;
        const auto result=render::frame(runtime::Instance(s),pool,64,64);
        const auto center=(32*64+32)*4;
        check(result.drawn==1 && !result.skipped && result.released_picture_sources==1,
              "saved compressed pooled draw/release failed");
        check(result.image.rgba[center+(compression?0:2)]>240 && result.image.rgba[center+(compression?2:0)]<10,
              "pool saved-byte upload or compression-disabled fallback selected wrong pixels");
        c.texture_refs={"IMAGE*saved-unlocked"};
        for(int mode:{0,1,2}) {
            c.texture_state->compression=mode;
            const auto attached=render::frame(runtime::Instance(s),pool,64,64);
            const bool red=compression && mode==1;
            check(attached.drawn==1 && !attached.skipped && attached.image.rgba[center+(red?0:2)]>240 &&
                  attached.image.rgba[center+(red?2:0)]<10,
                  "texture attachment compression setting did not control pooled upload");
        }
        c.texture_state->compression=0;c.texture_state->color_quality=2;
        const auto reduced=render::frame(runtime::Instance(s),pool,64,64);
        check(reduced.drawn==1 && !reduced.skipped &&
              reduced.image_textures.used_bytes==runtime::texture_memory({4,4,GL_RGBA,2,2,0,compression}),
              "texture color quality did not reach definition accounting");
        scene::Scene shared;shared.containers={c,c};shared.roots={0,1};
        auto& red=shared.containers[0];auto& blue=shared.containers[1];
        red.texture_state->color_quality=blue.texture_state->color_quality=1;
        red.texture_state->compression=1;blue.texture_state->compression=0;
        red.texture_state->quality=2;blue.texture_state->quality=3;
        red.texture_load_order=20;blue.texture_load_order=10;
        for(bool reverse:{false,true}) {
            shared.roots=reverse?std::vector<std::size_t>{1,0}:std::vector<std::size_t>{0,1};
            const auto attached=render::frame(runtime::Instance(shared),pool,64,64);
            check(attached.drawn==2 && !attached.skipped && attached.image_textures.definitions==1 &&
                  attached.released_picture_sources==1 && attached.image.rgba[center+(compression?0:2)]>240 &&
                  attached.image.rgba[center+(compression?2:0)]<10,
                  "shared picture settings followed draw order or split by local quality");
        }
        red.geometry_active=false;red.texture_active=false;
        const auto inactive=render::frame(runtime::Instance(shared),pool,64,64);
        check(inactive.drawn==1 && inactive.image_textures.definitions==1 &&
              inactive.image.rgba[center+(compression?0:2)]>240 && inactive.image.rgba[center+(compression?2:0)]<10,
              "inactive texture did not participate in shared load-time settings");
        red.texture_load_order=5;
        const auto reordered=render::frame(runtime::Instance(shared),pool,64,64);
        check(reordered.drawn==1 && !reordered.skipped && reordered.image.rgba[center+2]>240 &&
              reordered.image.rgba[center]<10,
              "serialized attachment order did not change the shared picture policy");
    }
    {
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& c=s.containers[0];c.geometry_kind=3;c.geometry_active=c.texture_active=true;
        c.texture_refs={"IMAGE*npot"};c.texture_state.emplace();c.texture_state->quality=1;c.texture_state->type=2;
        const auto nearest=render::frame(runtime::Instance(s),pool,64,64);
        const auto center=(32*64+32)*4;
        check(nearest.drawn==1 && !nearest.skipped && nearest.image.rgba[center+1]>240 &&
              nearest.image.rgba[center]<10 && nearest.image.rgba[center+2]<10,
              "pooled NPOT allocation/coordinates did not preserve middle source column");
        c.texture_state->quality=3;
        const auto mipmapped=render::frame(runtime::Instance(s),pool,64,64);
        check(mipmapped.drawn==1 && !mipmapped.skipped && mipmapped.image_textures.definitions==1,
              "pooled NPOT mipmap definition failed");
        s.containers.push_back(s.containers[0]);s.roots={0,1};
        const auto shared=render::frame(runtime::Instance(s),pool,64,64);
        check(shared.drawn==2 && !shared.skipped && shared.image_textures.definitions==1 && shared.released_picture_sources==1,
              "loaded force-free policy released before upload or lost cached GPU reuse");
        auto quality_scene=s;
        for(auto& node:quality_scene.containers) node.texture_refs={"IMAGE*quality"};
        runtime::Instance private_quality(quality_scene);
        private_quality.set_texture_quality(1,2);
        private_quality.set_affect_image_quality(0,false);
        private_quality.set_texture_quality(0,3);
        const auto private_draw=render::frame(private_quality,pool,64,64);
        check(private_draw.drawn==2 && !private_draw.skipped && private_draw.image_textures.definitions==1 &&
              private_draw.released_picture_sources==1 && private_quality.texture_quality(1)==2,
              "private quality created another picture definition or overwrote its peer");
        private_quality.set_affect_image_quality(0,true);
        const auto shared_again=render::frame(private_quality,pool,64,64);
        check(shared_again.drawn==2 && !shared_again.skipped && shared_again.image_textures.definitions==1 &&
              shared_again.image_textures.used_bytes<private_draw.image_textures.used_bytes,
              "reenabling shared quality pushed private mipmapped quality into the picture");
    }
    {
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& c=s.containers[0];c.geometry_kind=3;c.geometry_active=c.texture_active=true;
        c.texture_refs={"IMAGE*stripe"};c.texture_state.emplace();c.texture_state->quality=2;
        scene::FunctionPlugin p;p.name="Temo";p.container=0;p.stored_flag=1;
        p.parameters={{"no_horizontal",2,std::uint32_t(2)},{"no_vertical",2,std::uint32_t(1)},{"show_tile",2,std::uint32_t(1)}};
        scene::Channel channel;scene::Keyframe a,b;a.time=0;a.value={1};b.time=1;b.value={2};channel.keys={a,b};
        p.parameter_channels.push_back({"show_tile",8,channel});s.function_plugins={p};c.director_name="Default";
        runtime::Instance instance(s),independent(s);render::TemoImageSession session(instance);
        instance.seek_stage(0);check(session.update(pool).empty(),"Temo first field failed");
        check(instance.image_size(0)==std::array<unsigned,2>{100,200},"Temo image quad not resized");
        check(instance.texture_mapping(0)->x==5 && instance.texture_mapping(0)->scale_y==2,"Temo first tile mapping differs");
        const auto first=render::frame(instance,pool,64,64);
        instance.seek_stage(1);check(session.update(pool).empty(),"Temo animated field failed");
        check(instance.texture_mapping(0)->x==-5,"Temo animated tile did not advance");
        const auto last=render::frame(instance,pool,64,64);
        check(first.drawn==1 && last.drawn==1 && !first.skipped && !last.skipped && first.image.rgba!=last.image.rgba,
              "Temo animated tiles did not change rendered pixels");
        check(!independent.image_size(0) && !independent.texture_mapping(0),"Temo changed another instance");
        instance.set_texture_quality(0,1);check(session.update(pool).empty() && instance.texture_quality(0)==1,
              "Temo mapping reset image quality");
        instance.set_function_integer(0,"no_horizontal",0);
        check(session.update(pool).size()==1 && instance.texture_mapping(0)->x==-5,"invalid Temo field silently mutated mapping");
        s.function_plugins[0].stored_flag=0;runtime::Instance disabled(s);render::TemoImageSession inactive(disabled);
        check(inactive.update(pool).empty() && !disabled.image_size(0),"disabled Temo executed");
    }
    {
        // Temo on plugin geometry: init's geom.local() is already valid, so the
        // owner keeps its parameters and size; only tile mapping is applied.
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& c=s.containers[0];c.geometry_kind=4;c.plugin_names={"Ring"};c.geometry_active=c.texture_active=true;
        c.geometry_parameters={{"corners",150},{"InnerRadius",0},{"OuterRadius",50},{"Rotation",0},{"Angle",360}};
        c.texture_refs={"IMAGE*stripe"};c.texture_state.emplace();c.texture_state->quality=2;
        scene::FunctionPlugin p;p.name="Temo";p.container=0;p.stored_flag=1;
        p.parameters={{"no_horizontal",2,std::uint32_t(2)},{"no_vertical",2,std::uint32_t(1)},{"show_tile",2,std::uint32_t(2)}};
        s.function_plugins={p};
        runtime::Instance ring(s);render::TemoImageSession session(ring);
        check(session.update(pool).empty(),"Temo plugin-geometry owner failed");
        check(!ring.image_size(0) && ring.geometry_parameters(0)==s.containers[0].geometry_parameters,
              "Temo resized or rewrote plugin owner geometry");
        check(ring.texture_mapping(0)->scale_x==2 && ring.texture_mapping(0)->x==-5,"Temo tile mapping not applied to plugin owner");
    }
    {
        // Image geometry with no texture: GEOM_IMAGE never gets a mesh, so the
        // container submits nothing (not a skip) and children still draw.
        scene::Scene s;s.containers.resize(2);s.roots={0};
        auto& top=s.containers[0];top.name="TopNode";top.geometry_kind=3;top.geometry_active=true;top.children={1};
        auto& child=s.containers[1];child.parent=0;child.geometry_kind=3;child.geometry_active=child.texture_active=true;
        child.texture_refs={"IMAGE*stripe"};child.texture_state.emplace();
        const auto result=render::frame(runtime::Instance(s),pool,64,64);
        check(result.drawn==1 && !result.skipped && result.warnings.empty(),"unbound image geometry was not an empty submission");
    }
    {
        // An explicit empty primary reference creates a PICTURE with no data (TEXTURE::Load 66D820). Make_geom
        // 49C1B0 gives a 0x0 picture aspect 1.0, so the quad is built and draws untextured (MoViz/video frames).
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& node=s.containers[0];node.geometry_kind=3;node.geometry_active=node.texture_active=true;
        node.texture_refs={""};node.texture_state.emplace();
        node.color=std::array<float,4>{1,1,1,1};node.material_enabled=true;
        const auto result=render::frame(runtime::Instance(s),pool,64,64);
        check(result.drawn==1 && !result.skipped,"image geometry with an empty created picture did not draw");
        const auto blank=render::frame(runtime::Instance(scene::Scene{}),pool,64,64);
        check(result.image.rgba!=blank.image.rgba,"image geometry with an empty created picture drew nothing");
    }
    {
        const auto warned=[](const render::Result& r,const char* text) {
            return std::any_of(r.warnings.begin(),r.warnings.end(),[&](const auto& w){return w.find(text)!=std::string::npos;});
        };
        // Missing IMAGE* pool file: TEXTURE keeps a null image, so image geometry
        // gets no mesh (Make_geom 49C1B0) and is neither drawn nor skipped.
        scene::Scene s;s.containers.resize(2);s.roots={0};
        auto& top=s.containers[0];top.name="icon";top.geometry_kind=3;top.geometry_active=top.texture_active=true;
        top.texture_refs={"IMAGE*not-in-pool"};top.texture_state.emplace();top.children={1};
        auto& child=s.containers[1];child.parent=0;child.geometry_kind=3;child.geometry_active=child.texture_active=true;
        child.texture_refs={"IMAGE*stripe"};child.texture_state.emplace();
        const auto missing=render::frame(runtime::Instance(s),pool,64,64);
        check(missing.drawn==1 && !missing.skipped && warned(missing,"Missing image in Texture"),
              "missing pooled image on image geometry was not an empty submission");
        // Other geometry keeps drawing: TEXTURE::draw 668B20 disables texturing.
        scene::Scene r;r.containers.resize(1);r.roots={0};
        auto& rect=r.containers[0];rect.geometry_kind=4;rect.plugin_names={"Rectangle"};rect.geometry_active=true;
        rect.color=std::array<float,4>{1,0,0,1};rect.material_enabled=true;
        const auto untextured=render::frame(runtime::Instance(r),pool,64,64);
        rect.texture_active=true;rect.texture_refs={"IMAGE*not-in-pool"};rect.texture_state.emplace();
        const auto missing_texture=render::frame(runtime::Instance(r),pool,64,64);
        check(missing_texture.drawn==1 && !missing_texture.skipped && missing_texture.image.rgba==untextured.image.rgba &&
              warned(missing_texture,"Missing image in Texture"),"missing pooled texture did not draw untextured");
        {
            // Absolute disk texture references (Imagepool::Search_for_image_file 5D1470: the literal path is
            // stat()ed, and a miss keeps a null image). The original install path aliases onto the pool.
            std::filesystem::create_directories(pool/"externalimage"/"a");
            const Bytes jpeg{255,216,255,224,0,16,74,70,73,70,0,1,1,0,0,1,0,1,0,0,255,219,0,67,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,255,219,0,67,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,255,192,0,17,8,0,8,0,8,3,1,17,0,2,17,1,3,17,1,255,196,0,31,0,0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,16,0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,125,1,2,3,0,4,17,5,18,33,49,65,6,19,81,97,7,34,113,20,50,129,145,161,8,35,66,177,193,21,82,209,240,36,51,98,114,130,9,10,22,23,24,25,26,37,38,39,40,41,42,52,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,225,226,227,228,229,230,231,232,233,234,241,242,243,244,245,246,247,248,249,250,255,196,0,31,1,0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,17,0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,119,0,1,2,3,17,4,5,33,49,6,18,65,81,7,97,113,19,34,50,129,8,20,66,145,161,177,193,9,35,51,82,240,21,98,114,209,10,22,36,52,225,37,241,23,24,25,26,38,39,40,41,42,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,130,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,226,227,228,229,230,231,232,233,234,242,243,244,245,246,247,248,249,250,255,218,0,12,3,1,0,2,17,3,17,0,63,0,254,104,255,0,225,170,191,234,67,255,0,203,163,255,0,193,218,255,0,84,63,226,217,127,250,205,143,252,246,239,255,0,47,103,251,81,255,0,23,12,255,0,214,33,255,0,231,126,255,0,242,40,127,255,217};
            {std::ofstream out(pool/"externalimage"/"a"/"holder.jpg",std::ios::binary);
             out.write(reinterpret_cast<const char*>(jpeg.data()),jpeg.size());check(bool(out),"jpeg fixture write failed");}
            // The scene stores the location quoted, as get_quoted_argument expects.
            const std::string aliased="\"c:\\program files\\vizrt\\viz\\data\\externalImage\\a\\holder.jpg\"";
            const auto decoded=render::decode_image_reference(pool,aliased);
            // Bottom row first: 8x8, red on top in the file, so the first stored row is blue and the last is red.
            check(decoded.width==8 && decoded.height==8 && decoded.source_format==0x1907 &&
                  decoded.rgba[2]>200 && decoded.rgba[0]<40 && decoded.rgba[(7*8)*4]>200 && decoded.rgba[(7*8)*4+2]<40,
                  "disk JPEG did not decode to bottom-first RGB");
            check(render::image_reference_path(pool,aliased)==pool/"externalImage"/"a"/"holder.jpg" ||
                  render::image_reference_path(pool,aliased)==pool/"externalimage"/"a"/"holder.jpg","install-path alias did not map into the pool");
            check(render::image_reference_path(pool,"\"C:\\Program Files (x86)\\Vizrt\\Viz\\Data\\externalimage\\a\\holder.jpg\"")==
                  pool/"externalimage"/"a"/"holder.jpg","x86 install-path alias did not map into the pool");
            bool rejected=false;
            try {(void)render::image_reference_path(pool,"\"c:\\program files\\vizrt\\viz\\data\\..\\..\\x.jpg\"");}
            catch(const std::exception&) {rejected=true;}
            check(rejected,"disk image alias accepted traversal");
            scene::Scene disk;disk.containers.resize(1);disk.roots={0};
            auto& logo=disk.containers[0];logo.name="SponsorLogo";logo.geometry_kind=4;logo.plugin_names={"Rectangle"};
            logo.geometry_active=logo.texture_active=true;logo.color=std::array<float,4>{1,1,1,1};logo.material_enabled=true;
            logo.texture_refs={aliased};logo.texture_state.emplace();
            const auto found=render::frame(runtime::Instance(disk),pool,64,64);
            check(found.drawn==1 && !found.skipped && !warned(found,"Missing image") && !warned(found,"unsupported texture reference"),
                  "aliased disk texture was not resolved");
            logo.texture_refs={"\"c:\\program files\\vizrt\\viz\\data\\externalImage\\a\\absent.jpg\""};
            const auto absent=render::frame(runtime::Instance(disk),pool,64,64);
            check(absent.drawn==1 && !absent.skipped && warned(absent,"not found on disk"),
                  "missing disk texture did not report a missing image");
            check(absent.image.rgba!=found.image.rgba,"missing and present disk textures rendered identically");
        }
        // Missing FONT*: GEOM_TEXT::font stays null and rebuild_object 49EC50
        // builds nothing; there is no default font.
        scene::Scene t;t.containers.resize(1);t.roots={0};
        auto& text=t.containers[0];text.name="Saturday";text.geometry_kind=2;text.geometry_active=true;
        text.text_state.emplace();text.text_state->orientation=1;text.text_state->text="Sat";
        text.text_state->font_reference="FONT*not-in-pool";
        const auto no_font=render::frame(runtime::Instance(t),pool,64,64);
        scene::Scene blank;
        check(!no_font.skipped && no_font.image.rgba==render::frame(runtime::Instance(blank),pool,64,64).image.rgba &&
              warned(no_font,"missing font FONT*not-in-pool"),"missing pooled font was not drawn as empty text");
        // GEOM_TEXT::Load 4A17C0: an empty font location resolves to nothing too, the same null font.
        text.text_state->font_reference="";
        const auto empty_font=render::frame(runtime::Instance(t),pool,64,64);
        check(!empty_font.skipped && empty_font.image.rgba==no_font.image.rgba && warned(empty_font,"no font set"),
              "empty font reference was not drawn as empty text");
    }
    {
        scene::Scene s;s.containers.resize(1);s.roots={0};
        auto& node=s.containers[0];node.geometry_kind=3;node.geometry_active=node.texture_active=true;
        node.texture_refs={"IMAGE*stripe"};node.texture_state.emplace();node.texture_state->quality=2;
        scene::FunctionPlugin p;p.name="DataImage";p.container=0;p.parameters={{"FieldName",8,std::string("value")}};
        s.function_plugins={p};runtime::Instance instance(s);
        datapool::Structure scope("scope");
        auto& value=static_cast<datapool::Value&>(scope.add(std::make_unique<datapool::Value>("value")));
        datapool::DataImageBinding binding(instance,0,scope);
        const auto before=render::frame(instance,pool,64,64);
        value.set("quality");const auto changed=render::frame(instance,pool,64,64);
        auto expected=s;expected.containers[0].texture_refs={"IMAGE*quality"};
        check(!changed.skipped && changed.image.rgba!=before.image.rgba &&
              changed.image.rgba==render::frame(runtime::Instance(expected),pool,64,64).image.rgba,
              "DataImage callback did not select the expected pooled pixels");
        value.set("");check(render::frame(instance,pool,64,64).image.rgba==changed.image.rgba,"empty DataImage cleared texture");
        auto switched=s;switched.function_plugins[0].name="DataSwitch";
        runtime::Instance switch_instance(switched);
        datapool::Structure switch_scope("scope");
        auto& enabled=static_cast<datapool::Value&>(switch_scope.add(std::make_unique<datapool::Value>("value")));
        datapool::DataSwitchBinding switch_binding(switch_instance,0,switch_scope);
        enabled.set("0");const auto hidden=render::frame(switch_instance,pool,64,64);
        auto hidden_reference=switched;hidden_reference.containers[0].visible=false;
        check(hidden.drawn==0 && hidden.image.rgba==render::frame(runtime::Instance(hidden_reference),pool,64,64).image.rgba,
              "DataSwitch did not suppress subtree drawing");
        enabled.set("-1");const auto restored=render::frame(switch_instance,pool,64,64);
        check(restored.drawn==1 && restored.image.rgba==before.image.rgba,"DataSwitch nonzero activation failed");
    }
    payload.clear();token(7,1);raw(2);raw(2);token(248,254);field(7,2,0x1907);
    token(7,6);for(auto b:{255,255,255,0,0,0,255,255,255,0,0,0}) raw(b,1);token(248,249);
    save("Peak_Image",pool/"IMAGE"/"gray-stripe.peak",payload);
    payload.clear();token(7,1);raw(16);raw(16);token(248,254);field(7,2,0x1907);
    token(7,6);
    for(unsigned y=0;y<16;++y) for(unsigned x=0;x<16;++x) {
        raw((x+y)%2?255:0,1);raw(0,1);raw((x+y)%2?0:255,1);
    }
    token(248,249);save("Peak_Image",pool/"IMAGE"/"checker.peak",payload);
    payload.clear();token(7,1);raw(4);raw(2);token(248,254);field(7,2,0x1908);
    token(7,6);for(unsigned i=0;i<8;++i) {raw(0,1);raw(255,1);raw(0,1);raw(128,1);}
    token(248,249);save("Peak_Image",pool/"IMAGE"/"wide-alpha.peak",payload);
    payload.clear();token(7,1);raw(2);raw(4);token(248,254);field(7,2,0x1907);
    token(7,6);for(unsigned i=0;i<8;++i) {raw(i<4?255:0,1);raw(0,1);raw(i<4?0:255,1);}
    token(248,249);save("Peak_Image",pool/"IMAGE"/"portrait-stripe.peak",payload);
    for(unsigned mode=0;mode<9;++mode) {
        payload.clear();field(11,0xc,65);
        token(2,0x30);token(2,2);field(2,0x10,0);token(2,0x31);
        const unsigned draw_mode=mode==8?1:mode<4?(mode?2:0):mode;
        field(2,0x32,draw_mode,1);field(2,0x33,2+4*(3+((draw_mode&2)?1:0)+((draw_mode&4)?1:0)+((draw_mode&1)?2:0)));
        token(2,0x34);raw(7);raw(4);
        const std::array<std::array<float,2>,4> positions{{{-50,-50},{50,-50},{50,50},{-50,50}}};
        for(unsigned i=0;i<4;++i) {
            if(draw_mode&2) {raw((mode==1 || mode>=4)?((i==1 || i==2)?32767:0):mode==3?32767:0,2);raw((mode==1 || mode>=4) && i>=2?32767:0,2);}
            if(draw_mode&4) raw(0x8000ff00);
            if(draw_mode&1) {raw(0,2);raw(0,2);raw(32767,2);raw(0,2);}
            raw(std::bit_cast<std::uint32_t>(positions[i][0]));raw(std::bit_cast<std::uint32_t>(positions[i][1]));raw(0);
        }
        token(253,203);token(253,206);token(253,253);token(253,207);
        save("Peak_Font",pool/"FONT"/(std::to_string(mode)+".peak"),payload);
    }
    // Separate fill and inset outline: selecting the wrong lane cannot pass
    // merely because its boundary happens to match the filled quad.
    payload.clear();field(11,0xc,65);token(2,0x30);
    for(unsigned lane:{2u,1u}) {
        token(2,lane);field(2,0x10,0);token(2,0x31);
        field(2,0x32,0,1);field(2,0x33,14);token(2,0x34);raw(lane==2?7:2);raw(4);
        const float size=lane==2?50:30;
        for(auto p:std::array<std::array<float,2>,4>{{{-size,-size},{size,-size},{size,size},{-size,size}}}) {
            raw(std::bit_cast<std::uint32_t>(p[0]));raw(std::bit_cast<std::uint32_t>(p[1]));raw(0);
        }
        token(253,203);token(253,206);
        if(lane==2) {
            field(2,0x10,6);token(2,0x31);field(2,0x32,3,1);field(2,0x33,26);
            token(2,0x34);raw(9);raw(4);
            const std::array<std::array<float,2>,4> points{{{-50,-50},{50,-50},{50,50},{-50,50}}};
            for(unsigned i=0;i<4;++i) {
                raw(i==1 || i==2?32767:0,2);raw(i>=2?32767:0,2);
                raw(0,2);raw(0,2);raw(32767,2);raw(0,2);
                raw(std::bit_cast<std::uint32_t>(points[i][0]));raw(std::bit_cast<std::uint32_t>(points[i][1]));raw(0);
            }
            token(253,203);token(253,206);
        }
        token(253,255-lane);
    }
    token(253,207);
    token(11,0x12);token(7,0);token(7,1);raw(2);raw(2);token(248,254);
    field(7,2,0x1906);token(7,6);raw(0xffffffff);token(248,249);
    token(248,255);token(244,237);
    save("Peak_Font",pool/"FONT"/"expert-outline.peak",payload);
    scene::Scene source;source.containers.resize(1);source.roots={0};source.culling=false;
    auto& c=source.containers[0];c.geometry_kind=2;c.geometry_active=true;c.text_state.emplace();c.text_state->orientation=1;
    c.text_state->text="A";c.text_state->font_reference="FONT*1";
    c.texture_active=true;c.texture_refs={"IMAGE*stripe"};c.texture_state.emplace();c.texture_state->type=2;
    c.texture_state->wrap=0x2900; // Authored CLAMP becomes edge clamp on supported backends.
    c.color=std::array<float,4>{1,1,1,1};c.material_enabled=true;
    const auto frame=[&] {auto result=render::frame(runtime::Instance(source),pool,64,64);
        if(result.skipped) for(const auto& message:result.warnings) std::cerr<<message<<'\n';
        check(result.drawn==source.containers.size() && !result.skipped,"text material fixture rejected");return result.image.rgba;};
    const auto mapped=frame();
    {
        bool edge_supported=false;
        {render::detail::Context context(8,8);edge_supported=context.supports_edge_clamp();}
        auto edge_scene=source;auto& node=edge_scene.containers[0];
        node.geometry_kind=4;node.plugin_names={"Rectangle"};node.text_state.reset();
        node.texture_state->x=100; // Entire face samples beyond the left edge.
        node.texture_state->y=0;
        render::FrameSelection config;config.line_antialias=false;
        const auto result=render::frame(runtime::Instance(edge_scene),pool,64,64,0,config);
        const auto center=(32*64+32)*4;
        check(result.drawn==1 && !result.skipped,"edge-clamp fixture failed to draw");
        const bool warned=std::any_of(result.warnings.begin(),result.warnings.end(),[](const auto& warning) {
            return warning.find("CLAMP_TO_EDGE unavailable")!=std::string::npos;
        });
        if(edge_supported) {
            check(result.image.rgba[center]>250 && result.image.rgba[center+2]<3 && !warned,
                  "authored CLAMP blended border instead of extending red edge texel");
        } else {
            check(warned,"software border-clamp approximation was not reported");
        }
    }
    {
        bool supported=false;
        {render::detail::Context context(8,8);supported=context.supports_separate_specular();}
        auto shiny=source;auto& node=shiny.containers[0];
        node.geometry_kind=4;node.plugin_names={"Rectangle"};node.text_state.reset();
        node.material_lit=true;node.material_state.emplace();
        auto& material=*node.material_state;
        material.ambient=material.diffuse=material.emission={0,0,0,1};
        material.specular={1,1,1,1};material.shininess=0;
        shiny.lights[0].direction={0,0,-1};shiny.lights[0].color={1,1,1};
        node.expert.emplace();node.expert->line_antialias=false;
        render::FrameSelection hard;hard.line_antialias=false;
        const auto sample=[&] {return render::frame(runtime::Instance(shiny),pool,64,64,0,hard);};
        const auto combined=sample();const auto center=(32*64+32)*4;
        check(combined.drawn==1 && !combined.skipped && combined.image.rgba[center+1]<10,
              "combined specular was not modulated by zero-green texture");
        node.expert->separate_specular=true;
        const auto separate=sample();
        if(!supported) {
            check(!separate.drawn && separate.skipped==1 && !separate.warnings.empty() &&
                  separate.warnings[0].find("separate specular color unsupported")!=std::string::npos,
                  "backend without separate specular silently substituted combined highlights");
        } else {
            check(separate.drawn==1 && !separate.skipped && separate.image.rgba[center+1]>240,
                  "separate specular was modulated by texture instead of added afterward");
            auto parent=node;parent.geometry_active=false;parent.children={0};
            node.parent=1;node.expert.reset();shiny.containers.push_back(parent);shiny.roots={1};
            check(sample().image.rgba==separate.image.rgba,"inherited separate specular ignored");
            shiny.containers[0].expert.emplace();shiny.containers[0].expert->line_antialias=false;
            check(sample().image.rgba==combined.image.rgba,"local expert did not replace separate specular");
            shiny.containers[0].expert.reset();shiny.containers[0].parent.reset();
            shiny.containers[1].children.clear();shiny.containers[1].geometry_active=true;
            shiny.containers[1].transform.position=scene::Vec3{1000,0,0};shiny.roots={1,0};
            check(sample().image.rgba==combined.image.rgba,"separate specular leaked into no-expert draw");
        }
    }
    {
        auto probe=source;auto& text=probe.containers[0];text.texture_active=false;
        text.text_state->font_reference="FONT*expert-outline";
        text.expert.emplace();text.expert->outline=true;text.expert->line_antialias=false;
        render::FrameSelection hard;hard.line_antialias=false;
        const auto draw=[&](const scene::Scene& s,const render::FrameSelection& config) {
            const auto result=render::frame(runtime::Instance(s),pool,64,64,0,config);
            check(result.drawn==1 && !result.skipped,"cached glyph outline fixture rejected");return result.image.rgba;
        };
        const auto outlined=draw(probe,hard);
        auto reference=probe;auto& rectangle=reference.containers[0];rectangle.geometry_kind=4;
        rectangle.text_state.reset();rectangle.plugin_names={"Rectangle"};
        rectangle.geometry_parameters={{"width",60},{"height",60}};
        check(outlined==draw(reference,hard),"glyph outline selected fill boundary instead of cached outline lane");
        text.expert->wireframe=true;
        check(draw(probe,hard)==outlined,"cached outline-only submitted glyph wire geometry");
        text.expert->outline=false;
        check(draw(probe,hard)!=outlined,"wire probe cannot distinguish cached fill from outline");
        text.expert->outline=true;text.text_state->text_quality=1;
        const auto forced=draw(probe,hard);
        check(forced==draw(probe,{}),"quality-1 polygon smoothing obeyed global disable instead of forcing AA");
        text.text_state->drop_shadow=true;text.text_state->shadow_color=std::array<float,4>{0,1,0,1};
        text.text_state->use_soft_shadow=false;
        const auto shadow=draw(probe,hard);
        check(shadow!=forced,"polygon outline shadow was not submitted");
        text.text_state->drop_shadow=false;text.text_state->font_style=0;
        const auto atlas=draw(probe,hard);
        check(atlas[(32*64+32)*4]>200 && atlas!=outlined,"atlas fixture did not draw a filled quad");
        text.expert->outline=false;text.expert->wireframe=false;
        check(draw(probe,hard)==atlas,"expert wire/outline changed the atlas face path");
        text.text_state->drop_shadow=true;text.text_state->use_soft_shadow=true;text.text_state->soft_shadow_level=0;
        const auto atlas_shadow=draw(probe,hard);
        const auto managed=render::frame(runtime::Instance(probe),pool,64,64,0,hard);
        const auto atlas_bytes=runtime::texture_memory({2,2,0x1906,0,3});
        check(managed.font_textures.definitions==1 && managed.font_textures.used_bytes==atlas_bytes &&
              managed.font_textures.allocated_bytes==atlas_bytes,
              "shared face/shadow atlas did not use one managed definition");
        check(managed.image_textures.definitions==0 && managed.image_textures.used_bytes==0,
              "font allocation leaked into ordinary-image accounting");
        text.expert->outline=true;text.expert->wireframe=true;
        check(draw(probe,hard)==atlas_shadow,"expert wire/outline changed the atlas shadow path");
        text.text_state->shadow_distance=0;
        for(float z:{-10.f,10.f}) {
            text.text_state->shadow_z=z;
            const auto overlapping=draw(probe,hard);
            const auto center=(32*64+32)*4;
            check(overlapping[center]==atlas[center] && overlapping[center+1]==atlas[center+1] &&
                  overlapping[center+2]==atlas[center+2],
                  "soft-shadow atlas wrote depth and occluded the subsequent face");
        }
    }
    {
        auto probe=source;auto& text=probe.containers[0];text.texture_active=false;
        text.text_state->font_reference="FONT*expert-outline";
        text.text_state->font_style=0;text.text_state->drop_shadow=true;
        text.text_state->shadow_color=std::array<float,4>{0,1,0,1};
        scene::FunctionPlugin effect;effect.name="TFxAlpha";effect.container=0;
        effect.parameters={{"direction",5,std::uint32_t(3)},{"progress",1,0.0f}};
        probe.function_plugins.push_back(effect);
        for(float progress:{0.0f,50.0f,100.0f}) {
            probe.function_plugins.back().parameters[1].value=progress;
            const auto actual=render::frame(runtime::Instance(probe),pool,64,64);
            auto expected=probe;expected.function_plugins.clear();
            auto& properties=expected.containers[0].text_state->character_properties;
            properties.resize(text.text_state->text.size()+1);
            for(auto& property:properties) {property.use_alpha=2;property.alpha=progress*0.01f;}
            const auto reference=render::frame(runtime::Instance(expected),pool,64,64);
            check(actual.drawn==1 && !actual.skipped && actual.image.rgba==reference.image.rgba,
                  "TFxAlpha glyph/shadow integration differs from character-property writes");
        }
        probe.function_plugins.back().parameters={{"direction",5,std::uint32_t(0)},
            {"progress",1,50.f},{"interpolate",5,std::uint32_t(0)}};
        runtime::Instance live(probe);live.set_text(0,"AA");
        const auto changed=render::frame(live,pool,64,64);
        auto expected=probe;expected.function_plugins.clear();expected.containers[0].text_state->text="AA";
        auto& properties=expected.containers[0].text_state->character_properties;properties.resize(3);
        properties[0].use_alpha=properties[1].use_alpha=properties[2].use_alpha=2;
        properties[0].alpha=0.5000005f;properties[1].alpha=0;properties[2].alpha=1;
        const auto reference=render::frame(runtime::Instance(expected),pool,64,64);
        check(changed.drawn==1 && !changed.skipped && changed.image.rgba==reference.image.rgba,
              "live TFxAlpha character count did not reach face/shadow rendering");
    }
    {
        // These synthetic glyphs have a quad fill and deliberately no outline.
        // Exercise all native attribute layouts without depending on local fonts.
        for(unsigned mode:{0u,1u,4u,5u,6u,7u,8u}) {
            auto probe=source;auto& text=probe.containers[0];text.texture_active=false;
            text.text_state->font_reference="FONT*"+std::to_string(mode);
            text.expert.emplace();text.expert->line_antialias=false;
            const auto fill=render::frame(runtime::Instance(probe),pool,64,64);
            text.expert->wireframe=true;
            const auto wire=render::frame(runtime::Instance(probe),pool,64,64);
            check(fill.drawn==1 && !fill.skipped && wire.drawn==1 && !wire.skipped &&
                  wire.image.rgba!=fill.image.rgba,"polygon text expert wire remained filled");
            text.expert->outline=true;
            const auto outline=render::frame(runtime::Instance(probe),pool,64,64);
            auto blank=probe;blank.containers[0].geometry_active=false;
            check(outline.drawn==1 && !outline.skipped &&
                  outline.image.rgba==render::frame(runtime::Instance(blank),pool,64,64).image.rgba,
                  "missing glyph outline fell back to filled/wire geometry");
        }
    }
    auto reference=source;reference.containers[0].geometry_kind=4;reference.containers[0].plugin_names={"Rectangle"};
    reference.containers[0].text_state.reset();
    // Compare fill UV mapping, not Rectangle's independently emitted AA contour.
    reference.containers[0].expert.emplace();reference.containers[0].expert->line_antialias=false;
    check(mapped==render::frame(runtime::Instance(reference),pool,64,64).image.rgba,"glyph packed UVs differ from Rectangle mapping");
    {
        auto embedded=reference;auto& node=embedded.containers[0];
        node.texture_refs.clear();node.embedded_image.emplace();
        auto& tree=*node.embedded_image;tree.nodes.emplace_back();
        tree.nodes.push_back({7,0,0,{},{}});tree.nodes[0].children={1};
        const auto add=[&](unsigned tag,unsigned value) {
            Bytes bytes;put(bytes,value);const auto index=tree.nodes.size();
            tree.nodes.push_back({7,std::uint8_t(tag),1,{},bytes});tree.nodes[1].children.push_back(index);return index;
        };
        add(0x12,2);const auto format_tag=add(0x15,0x1907);
        const auto width_tag=add(0x16,4),height_tag=add(0x17,4);
        const auto viewer=tree.nodes.size();tree.nodes.push_back({7,0x48,1,{},{}});tree.nodes[1].children.push_back(viewer);
        render::FrameResources resources;
        resources.embedded_images.emplace(0,render::decode_image(peak::load(pool/"IMAGE"/"stripe.peak")));
        const auto draw=[&] {return render::frame(runtime::Instance(embedded),pool,64,64,0,{},resources);};
        check(draw().image.rgba==mapped,"embedded material pixels differ from pooled material");
        {
            auto mapped_embedded=embedded,mapped_control=reference;
            // Isolate mapping from the separately unsupported software width-one mip tail.
            mapped_embedded.containers[0].texture_state->quality=2;
            mapped_control.containers[0].texture_state->quality=2;
            auto& mapped_tree=*mapped_embedded.containers[0].embedded_image;
            mapped_tree.nodes[width_tag].raw={9,0,0,0};mapped_tree.nodes[height_tag].raw={9,0,0,0};
            mapped_control.containers[0].texture_refs={"IMAGE*portrait-stripe"};
            auto mapped_resources=resources;mapped_resources.video_aspect=4.0/3;
            mapped_resources.embedded_images[0]=render::decode_image(peak::load(pool/"IMAGE"/"portrait-stripe.peak"));
            for(unsigned mapping:{1u,2u}) {
                mapped_embedded.containers[0].texture_state->type=mapping;
                mapped_control.containers[0].texture_state->type=mapping;
                const auto actual=render::frame(runtime::Instance(mapped_embedded),pool,64,64,0,{},mapped_resources);
                const auto expected=render::frame(runtime::Instance(mapped_control),pool,64,64);
                check(actual.drawn==1 && !actual.skipped && actual.image.rgba==expected.image.rgba,
                      "dynamic texture mapping substituted display aspect for pixel aspect");
            }
        }
        auto inherited=embedded;inherited.containers[0].geometry_active=false;
        inherited.containers[0].children={1};inherited.containers.push_back(reference.containers[0]);
        inherited.containers[1].parent=0;inherited.containers[1].texture_active=false;
        inherited.containers[1].texture_refs.clear();
        check(render::frame(runtime::Instance(inherited),pool,64,64,0,{},resources).image.rgba==mapped,
              "embedded texture inheritance lost owning container identity");
        auto distinct=embedded;distinct.containers.push_back(distinct.containers[0]);distinct.roots={0,1};
        distinct.containers[0].transform.position=scene::Vec3{-50,0,0};
        distinct.containers[1].transform.position=scene::Vec3{50,0,0};
        resources.embedded_images[1]=render::decode_image(peak::load(pool/"IMAGE"/"gray-stripe.peak"));
        auto distinct_control=distinct;
        for(auto& control:distinct_control.containers) control.embedded_image.reset();
        distinct_control.containers[0].texture_refs={"IMAGE*stripe"};
        distinct_control.containers[1].texture_refs={"IMAGE*gray-stripe"};
        check(render::frame(runtime::Instance(distinct),pool,64,64,0,{},resources).image.rgba==
              render::frame(runtime::Instance(distinct_control),pool,64,64).image.rgba,
              "distinct embedded owners collided in texture cache");
        resources.embedded_images.erase(1);
        node.geometry_kind=3;node.plugin_names.clear();
        check(draw().image.rgba==mapped,"fixed dynamic image did not use square geometry");
        tree.nodes[width_tag].raw={9,0,0,0};tree.nodes[height_tag].raw={9,0,0,0};
        check(draw().skipped==1,"video-sized dynamic geometry guessed missing display aspect");
        resources.video_aspect=2;
        auto aspect_control=reference;aspect_control.containers[0].geometry_parameters["height"]=50;
        check(draw().image.rgba==render::frame(runtime::Instance(aspect_control),pool,64,64).image.rgba,
              "video-sized image geometry used texture pixel aspect");
        runtime::Instance explicit_size(embedded);explicit_size.set_image_size(0,100,100);
        check(render::frame(explicit_size,pool,64,64,0,{},resources).image.rgba==mapped,
              "explicit image geometry dimensions failed to override dynamic aspect");
        resources.embedded_images[0]=render::decode_image(peak::load(pool/"IMAGE"/"wide-alpha.peak"));
        check(draw().skipped==1,"dynamic RGB allocation accepted RGBA pixels");
        tree.nodes[format_tag].raw={8,0x19,0,0};
        auto alpha_control=reference;alpha_control.containers[0].geometry_kind=3;
        alpha_control.containers[0].plugin_names.clear();alpha_control.containers[0].texture_refs={"IMAGE*wide-alpha"};
        check(draw().image.rgba==render::frame(runtime::Instance(alpha_control),pool,64,64).image.rgba,
              "embedded RGBA sorting/binding differs from pooled texture");
        resources.embedded_images[0].rgba.pop_back();
        check(draw().skipped==1,"truncated embedded pixel buffer submitted");
        resources.embedded_images.clear();check(draw().skipped==1,"missing embedded texture silently rendered");
        tree.nodes[format_tag].raw={7,0x19,0,0};
        const auto field_in_viewer=[&](unsigned subtype,unsigned value) {
            Bytes bytes;put(bytes,value);const auto index=tree.nodes.size();
            tree.nodes.push_back({7,std::uint8_t(subtype),viewer,{},bytes});tree.nodes[viewer].children.push_back(index);
        };
        field_in_viewer(0x4b,2);field_in_viewer(0x4f,2);
        const auto update_mode_tag=tree.nodes.size()-1;
        auto camera_scene=embedded;camera_scene.key_mode=0;camera_scene.background={0.125f,0.25f,0.5f,0};
        camera_scene.cameras.resize(2);camera_scene.cameras[1].position.x=2000;
        for(unsigned i=0;i<2;++i) {
            auto panel=reference.containers[0];panel.texture_active=false;panel.texture_refs.clear();
            panel.color=i?std::array<float,4>{0,0,1,1}:std::array<float,4>{1,0,0,1};
            panel.transform.position=scene::Vec3{2000,i?-60.0f:60.0f,0};
            camera_scene.roots.push_back(camera_scene.containers.size());camera_scene.containers.push_back(panel);
        }
        runtime::Instance camera_instance(camera_scene);
        auto configured_scene=camera_scene;configured_scene.key_mode.reset();
        runtime::Instance configured_instance(configured_scene);
        render::CameraTextureSession unspecified(configured_instance,{64,64,1,false,0});
        check(unspecified.render(pool,64,64).skipped==1 && unspecified.resources().embedded_images.empty(),
              "missing key configuration silently guessed");
        render::CameraTextureSession configured(configured_instance,{64,64,1,false,0,0});
        check(configured.render(pool,64,64).skipped==0 && configured.resources().embedded_images.size()==1,
              "explicit default key configuration did not enable capture");
        {
            // 62FB20: key mode 4 consults renderoption_preshaped_key. Preshaped clears
            // all channels to background-image presence (0 here), ignoring the material.
            auto k4_scene=camera_scene;k4_scene.key_mode=4;
            runtime::Instance k4_unknown(k4_scene);
            render::CameraTextureSession unknown(k4_unknown,{64,64,1,false,0});
            check(unknown.render(pool,64,64).skipped==1 && unknown.resources().embedded_images.empty(),
                  "key mode 4 capture guessed the preshaped configuration");
            render::VideoConfiguration preshaped{64,64,1,false,0};preshaped.preshaped_key=true;
            runtime::Instance k4_preshaped(k4_scene);
            render::CameraTextureSession shaped(k4_preshaped,preshaped);
            const auto shaped_frame=shaped.render(pool,64,64);
            check(shaped_frame.skipped==0,"preshaped key mode 4 capture rejected");
            // The main frame clears through the same 62FB20 rule (the engine's
            // ScenePreview grabs have exactly 0,0,0 under zero alpha).
            check(shaped_frame.image.rgba[0]==0 && shaped_frame.image.rgba[1]==0 && shaped_frame.image.rgba[2]==0,
                  "preshaped key mode 4 main frame did not clear to black");
            {
                // Engine preshaped key: the colour passes accumulate destination alpha and
                // the frame clears alpha to 0 (the ScenePreview grabs' empty pixels are
                // 0,0,0,0). Keeping it changes only the alpha channel of the readback.
                render::VideoConfiguration kept{64,64,1,false,0};kept.preshaped_key=true;kept.main_keep_alpha=true;
                runtime::Instance k4_kept(k4_scene);
                render::CameraTextureSession kept_session(k4_kept,kept);
                const auto kept_frame=kept_session.render(pool,64,64);
                check(kept_frame.skipped==0 && kept_frame.image.rgba.size()==shaped_frame.image.rgba.size(),
                      "keep-alpha preshaped main frame failed");
                bool rgb_same=true,content_has_alpha=true,flattened=true;
                for(std::size_t i=0;i<kept_frame.image.rgba.size();i+=4) {
                    for(unsigned c=0;c<3;++c) rgb_same=rgb_same && kept_frame.image.rgba[i+c]==shaped_frame.image.rgba[i+c];
                    const bool content=kept_frame.image.rgba[i]||kept_frame.image.rgba[i+1]||kept_frame.image.rgba[i+2];
                    content_has_alpha=content_has_alpha && (!content || kept_frame.image.rgba[i+3]>0);
                    flattened=flattened && shaped_frame.image.rgba[i+3]==255;
                }
                check(flattened,"default main frame no longer flattens alpha to 255");
                check(rgb_same,"keeping alpha changed the main frame's RGB");
                // The GDI software backend has no destination alpha plane (alpha reads 255).
                GLint main_alpha_bits=0;
                {render::detail::Context context(8,8);glGetIntegerv(GL_ALPHA_BITS,&main_alpha_bits);}
                if(main_alpha_bits>=8) {
                    check(kept_frame.image.rgba[3]==0,"kept-alpha preshaped clear did not use alpha 0");
                    check(content_has_alpha,"drawn content has no destination alpha in the kept-alpha main frame");
                }
            }
            const auto& black=shaped.resources().embedded_images.at(0);
            check(black.rgba[0]==0 && black.rgba[1]==0 && black.rgba[2]==0,"preshaped key mode 4 used the background material");
            auto animated=k4_scene;animated.background_animated=true;
            runtime::Instance k4_animated(animated);
            render::CameraTextureSession shaped_animated(k4_animated,preshaped);
            check(shaped_animated.render(pool,64,64).skipped==0,"preshaped clear consulted the unused animated material");
            auto active=k4_scene;active.background_image_block=true;active.background_image_active=true;
            runtime::Instance k4_active(active);
            render::CameraTextureSession shaped_active(k4_active,preshaped);
            check(shaped_active.render(pool,64,64).skipped==1,"active background image clear guessed");
            preshaped.preshaped_key=false;
            runtime::Instance k4_ordinary(k4_scene);
            render::CameraTextureSession ordinary(k4_ordinary,preshaped);
            const auto ordinary_frame=ordinary.render(pool,64,64);
            check(ordinary_frame.skipped==0,"non-preshaped key mode 4 capture rejected");
            check(ordinary_frame.image.rgba[0]>=31 && ordinary_frame.image.rgba[0]<=32 &&
                  ordinary_frame.image.rgba[1]>=63 && ordinary_frame.image.rgba[1]<=64 &&
                  ordinary_frame.image.rgba[2]>=127 && ordinary_frame.image.rgba[2]<=128,
                  "non-preshaped main frame did not clear to the background material");
            const auto& material=ordinary.resources().embedded_images.at(0);
            check(material.rgba[0]>=31 && material.rgba[0]<=32 && material.rgba[1]>=63 && material.rgba[1]<=64 &&
                  material.rgba[2]>=127 && material.rgba[2]<=128,"non-preshaped key mode 4 lost the background material");
        }
        render::CameraTextureSession session(camera_instance,{64,64,1,false,0});
        const auto produced=session.render(pool,64,64);
        check(produced.skipped==0 && session.resources().embedded_images.size()==1,"camera image producer did not supply owner texture");
        check(produced.visible_dynamic_images==std::vector<std::size_t>{0} && camera_instance.dynamic_image(0).visible(),
              "main projection did not report/restore dynamic visibility");
        const auto captured=session.resources().embedded_images.at(0);
        const auto expected_texture_bytes=runtime::texture_memory({captured.width,captured.height,captured.texture_format(),0,
            camera_instance.texture_quality(0)});
        check(produced.image_textures.definitions==1 && produced.image_textures.used_bytes==expected_texture_bytes &&
              produced.image_textures.allocated_bytes==expected_texture_bytes,
              "scene texture upload did not pass through reconstructed manager accounting");
        {
            render::detail::Context context(64,64);
            const auto handle=wglGetCurrentContext();
            render::FrameSelection mismatch;mismatch.samples=2;
            bool rejected=false;
            try {(void)render::detail::frame_in_context(camera_instance,pool,context,1,mismatch,session.resources());}
            catch(const std::invalid_argument&) {rejected=true;}
            check(rejected && wglGetCurrentContext()==handle,"caller-context sample mismatch was accepted or replaced the context");
            {
                render::detail::Context nested(8,8);
                rejected=false;
                try {(void)render::detail::frame_in_context(camera_instance,pool,context,1,{},session.resources());}
                catch(const std::invalid_argument&) {rejected=true;}
                check(rejected && nested.is_current(),"frame submitted to a different current context");
            }
            // The session's main frame clears to the scene background material
            // (62FB20, key mode 0): pass the same clear to the direct submission.
            render::FrameSelection background_clear;
            background_clear.clear_color=std::array<float,4>{0.125f,0.25f,0.5f,1};
            const auto in_context=render::detail::frame_in_context(camera_instance,pool,context,1,background_clear,session.resources());
            check(wglGetCurrentContext()==handle && context.is_current() &&
                  in_context.image.rgba==produced.image.rgba && in_context.drawn==produced.drawn &&
                  in_context.visible_dynamic_images==produced.visible_dynamic_images,
                  "caller-owned context rendering differs from ordinary frame submission");
        }
        check(captured.width==64 && captured.height==64 && captured.source_format==0x1907 &&
              captured.rgba[0]>=31 && captured.rgba[0]<=32 && captured.rgba[1]>=63 && captured.rgba[1]<=64 &&
              captured.rgba[2]>=127 && captured.rgba[2]<=128,
              "camera capture dimensions/native format/background differ");
        unsigned upper_red=0,lower_blue=0;
        for(unsigned y=0;y<64;++y) for(unsigned x=0;x<64;++x) {
            const auto at=(y*64+x)*4;
            upper_red+=y<32 && captured.rgba[at]>240 && captured.rgba[at+2]<10;
            lower_blue+=y>=32 && captured.rgba[at+2]>240 && captured.rgba[at]<10;
            for(unsigned channel=0;channel<3;++channel)
                check(captured.native_pixels[((63-y)*64+x)*3+channel]==captured.rgba[at+channel],
                      "camera framebuffer-to-texture row orientation differs");
        }
        check(upper_red>0 && lower_blue>0,"camera 2 capture did not exclude owner/select remote content");
        {
            auto self_scene=camera_scene;self_scene.culling=true;
            auto& tags=*self_scene.containers[0].embedded_image;
            tags.nodes[update_mode_tag-1].raw={1,0,0,0}; // main camera
            const auto self_tag=tags.nodes.size();tags.nodes.push_back({7,0x52,viewer,{},Bytes{1}});
            tags.nodes[viewer].children.push_back(self_tag);
            self_scene.containers[0].transform.scaling=scene::Vec3{0.6f,0.6f,1};
            self_scene.containers[1].transform.position=scene::Vec3{50,0,1};
            self_scene.containers[1].transform.scaling=scene::Vec3{0.25f,0.25f,1};
            self_scene.containers[2].geometry_active=false;
            runtime::Instance self_instance(self_scene);
            render::CameraTextureSession self_session(self_instance,{64,64,1,false,0});
            const auto uninitialized=self_session.render(pool,64,64);
            check(self_session.resources().embedded_images.empty() &&
                  std::any_of(uninitialized.warnings.begin(),uninitialized.warnings.end(),[](const auto& warning){
                      return warning.find("self image initial contents unresolved")!=std::string::npos;}),
                  "DRAW_ME guessed its initial feedback texture");
            self_instance.dynamic_image(0).set_mark_for_clear(true);
            check(!self_session.render(pool,64,64).skipped,"DRAW_ME seed clear failed");
            render::FrameSelection selection;selection.camera=0;selection.run_auto_key_pass=false;
            selection.clear_color=self_scene.background;(*selection.clear_color)[3]=1;
            auto previous=self_session.resources();
            const auto expected_first=render::frame(self_instance,pool,64,64,1,selection,previous);
            auto no_self=selection;no_self.excluded_subtree=0;
            const auto excluded=render::frame(self_instance,pool,64,64,1,no_self,previous);
            check(!self_session.render(pool,64,64).skipped &&
                  self_session.resources().embedded_images.at(0).rgba==expected_first.image.rgba &&
                  expected_first.image.rgba!=excluded.image.rgba,
                  "DRAW_ME capture still excluded its owner or did not sample retained pixels");
            previous=self_session.resources();
            const auto expected_second=render::frame(self_instance,pool,64,64,1,selection,previous);
            check(!self_session.render(pool,64,64).skipped &&
                  self_session.resources().embedded_images.at(0).rgba==expected_second.image.rgba &&
                  expected_second.image.rgba!=expected_first.image.rgba && self_instance.source().containers[0].visible,
                  "self feedback did not advance from the previous snapshot or mutated owner activation");
        }
        {
            auto multi=camera_scene;multi.culling=true;
            auto& first=multi.containers[0];first.transform.position=scene::Vec3{-40,0,0};
            first.transform.scaling=scene::Vec3{0.5f,0.5f,1};first.texture_load_order=20;
            first.embedded_image->nodes[update_mode_tag].raw={0,0,0,0};
            auto other=first;other.transform.position=scene::Vec3{40,0,0};other.texture_load_order=10;
            const auto second_owner=multi.containers.size();multi.roots.push_back(second_owner);multi.containers.push_back(other);
            // AUTO peers load with no-image-data: their first texture definition uploads ?ZERO_MEM_64MB
            // (PICTURE_DATA::rebuild_data 5BD1B0, Texhandle::_define_texture_STANDARDPC 670160), so even the
            // strict policy samples them as transparent black, without a warning.
            {
                runtime::Instance zero_instance(multi);
                render::VideoConfiguration strict_video{64,64,1,false,0};strict_video.strict_dynamic_peers=true;
                render::CameraTextureSession zero_session(zero_instance,strict_video);
                const auto zero_result=zero_session.render(pool,64,64);
                check(!zero_session.resources().embedded_images.empty() &&
                      std::none_of(zero_result.warnings.begin(),zero_result.warnings.end(),[](const auto& warning){
                          return warning.find("initial")!=std::string::npos;}),
                      "an AUTO peer's ZERO_MEM_64MB contents were not used or still reported as unresolved");
            }
            // GRAB peers keep a malloc'd buffer viz.exe never initializes: strict refuses, the default seeds and reports.
            {
                auto grab=multi;
                for(auto& c:grab.containers) if(c.embedded_image) c.embedded_image->nodes[update_mode_tag].raw={4,0,0,0};
                runtime::Instance unresolved(grab);
                for(const auto& image:unresolved.dynamic_images()) unresolved.dynamic_image(image.owner()).set_need_render(true);
                render::VideoConfiguration strict_video{64,64,1,false,0};strict_video.strict_dynamic_peers=true;
                render::CameraTextureSession unresolved_session(unresolved,strict_video);
                const auto missing=unresolved_session.render(pool,64,64);
                check(std::any_of(missing.warnings.begin(),missing.warnings.end(),[](const auto& warning){
                          return warning.find("peer initial image contents unresolved")!=std::string::npos;}),
                      "multi-resource GRAB capture guessed undefined peer pixels");
                runtime::Instance seeded_instance(grab);
                for(const auto& image:seeded_instance.dynamic_images()) seeded_instance.dynamic_image(image.owner()).set_need_render(true);
                render::CameraTextureSession seeded(seeded_instance,{64,64,1,false,0});
                const auto seeded_result=seeded.render(pool,64,64);
                check(std::any_of(seeded_result.warnings.begin(),seeded_result.warnings.end(),[](const auto& warning){
                          return warning.find("GRAB initial contents not yet captured")!=std::string::npos;}),
                      "default policy did not report seeding an uncaptured GRAB peer");
            }
            runtime::Instance live(multi);
            render::CameraTextureSession multi_session(live,{64,64,1,false,0});
            for(const auto& image:live.dynamic_images()) {
                live.dynamic_image(image.owner()).set_mark_for_clear(true);
                live.dynamic_image(image.owner()).set_visible(false);
            }
            check(!multi_session.render(pool,64,64).skipped && multi_session.resources().embedded_images.size()==2,
                  "multi-resource clear traversal failed to establish both images");
            for(const auto& [owner,image]:multi_session.resources().embedded_images)
                for(auto value:image.native_pixels) check(value==0,"marked peer clear did not retain black pixels");
            check(live.dynamic_image(0).visible() && live.dynamic_image(second_owner).visible(),
                  "main projection did not restore both AUTO resources");
            check(!multi_session.render(pool,64,64).skipped,"first multi-resource AUTO refresh failed");
            const auto first_selected=multi_session.resources().embedded_images.at(second_owner).rgba;
            for(auto value:multi_session.resources().embedded_images.at(0).native_pixels)
                check(value==0,"AUTO selected more than one unrequested resource per pass");
            check(std::any_of(multi_session.resources().embedded_images.at(second_owner).native_pixels.begin(),
                              multi_session.resources().embedded_images.at(second_owner).native_pixels.end(),
                              [](auto value){return value!=0;}),"AUTO ignored texture registration order");
            check(!multi_session.render(pool,64,64).skipped &&
                  multi_session.resources().embedded_images.at(0).rgba==first_selected,
                  "AUTO cursor did not advance to the other registered image");
            live.command_position(1,{2000,120,0});
            check(!multi_session.render(pool,64,64).skipped &&
                  multi_session.resources().embedded_images.at(second_owner).rgba!=first_selected &&
                  multi_session.resources().embedded_images.at(0).rgba==first_selected,
                  "AUTO wrap refreshed the wrong resource or overwrote an unselected snapshot");
            // Earlier capture projection makes an initially invisible, pending
            // COMMAND resource eligible later in this same registration pass.
            for(auto owner:{std::size_t(0),second_owner})
                multi.containers[owner].embedded_image->nodes[update_mode_tag].raw={3,0,0,0};
            multi.containers[second_owner].embedded_image->nodes[update_mode_tag-1].raw={1,0,0,0};
            runtime::Instance feedback(multi);
            render::CameraTextureSession feedback_session(feedback,{64,64,1,false,0});
            feedback.dynamic_image(0).set_mark_for_clear(true);
            feedback.dynamic_image(second_owner).set_mark_for_clear(true);
            check(!feedback_session.render(pool,64,64).skipped,"feedback fixture clear failed");
            feedback.dynamic_image(second_owner).command_render();
            feedback.dynamic_image(0).command_render();feedback.dynamic_image(0).set_visible(false);
            check(!feedback_session.render(pool,64,64).skipped && !feedback.dynamic_image(0).needs_render() &&
                  !feedback.dynamic_image(second_owner).needs_render(),
                  "captured-scene visibility did not unlock the later pending COMMAND resource");
            const auto& feedback_pixels=feedback_session.resources().embedded_images.at(0).native_pixels;
            check(std::any_of(feedback_pixels.begin(),feedback_pixels.end(),[](auto value){return value!=0;}),
                  "same-pass visible COMMAND resource retained its cleared image");
        }
        for(bool always_visible:{false,true}) {
            auto automatic=camera_scene;automatic.culling=true;
            auto& tags=*automatic.containers[0].embedded_image;
            tags.nodes[update_mode_tag].raw={0,0,0,0};
            const auto flag=tags.nodes.size();
            tags.nodes.push_back({7,0x50,viewer,{},Bytes{std::uint8_t(always_visible)}});
            tags.nodes[viewer].children.push_back(flag);
            runtime::Instance auto_instance(automatic);
            render::CameraTextureSession auto_session(auto_instance,{64,64,1,false,0});
            check(!auto_session.render(pool,64,64).skipped && auto_instance.dynamic_image(0).visible() &&
                  !auto_instance.dynamic_image(0).needs_render(),"AUTO initial request/capture failed");
            const auto initial=auto_session.resources().embedded_images.at(0).rgba;
            auto_instance.set_override(1,1,{2000,120,0});
            check(!auto_session.render(pool,64,64).skipped && auto_instance.scene_change_counter()==0 &&
                  auto_session.resources().embedded_images.at(0).rgba!=initial,
                  "AUTO failed to refresh visible content without a scene counter increment");
            auto_instance.command_position(0,{10000,0,0});
            (void)auto_session.render(pool,64,64);
            check(!auto_instance.dynamic_image(0).visible(),"AUTO failed to record offscreen visibility");
            const auto retained=auto_session.resources().embedded_images.at(0).rgba;
            const auto last_change=auto_instance.dynamic_image(0).last_scene_change();
            auto_instance.set_override(1,1,{2000,0,0});
            (void)auto_session.render(pool,64,64);
            check(auto_session.resources().embedded_images.at(0).rgba==retained &&
                  auto_instance.dynamic_image(0).last_scene_change()==last_change &&
                  !auto_instance.dynamic_image(0).visible(),
                  "invisible AUTO refreshed or ALWAYS_VISIBLE bypassed the recovered gate");
            auto_instance.command_position(0,camera_scene.containers[0].transform.position.value_or(scene::Vec3{}));
            (void)auto_session.render(pool,64,64);
            check(auto_instance.dynamic_image(0).visible() && auto_session.resources().embedded_images.at(0).rgba==retained,
                  "AUTO ignored prior-pass visibility when the owner returned onscreen");
            (void)auto_session.render(pool,64,64);
            check(auto_session.resources().embedded_images.at(0).rgba!=retained &&
                  auto_instance.dynamic_image(0).last_scene_change()==auto_instance.scene_change_counter(),
                  "AUTO did not refresh on the pass after projection restored visibility");
        }
        {
            // ON_CHANGE (update mode 1, RENDER_TEXTURE::getNeedUpdate 63BAF0): no render request is
            // needed; it refreshes only when the scene change counter has advanced since its last update.
            auto changing=camera_scene;changing.culling=true;
            changing.containers[0].embedded_image->nodes[update_mode_tag].raw={1,0,0,0};
            runtime::Instance change_instance(changing);
            render::CameraTextureSession change_session(change_instance,{64,64,1,false,0});
            const auto first_pass=change_session.render(pool,64,64);
            check(first_pass.skipped==0 && change_session.resources().embedded_images.contains(0),
                  "ON_CHANGE producer was refused or not captured on the first pass");
            const auto before=change_session.resources().embedded_images.at(0).rgba;
            const auto counter=change_instance.dynamic_image(0).last_scene_change();
            (void)change_session.render(pool,64,64);
            check(change_session.resources().embedded_images.at(0).rgba==before &&
                  change_instance.dynamic_image(0).last_scene_change()==counter,
                  "ON_CHANGE recaptured without a scene change");
            change_instance.command_position(1,{2000,120,0});
            (void)change_session.render(pool,64,64);
            check(change_session.resources().embedded_images.at(0).rgba!=before &&
                  change_instance.dynamic_image(0).last_scene_change()==change_instance.scene_change_counter(),
                  "ON_CHANGE did not recapture after a scene change");
        }
        {
            auto commanded=camera_scene;commanded.culling=true;
            commanded.containers[0].embedded_image->nodes[update_mode_tag].raw={3,0,0,0};
            runtime::Instance commanded_instance(commanded);
            auto& resource=commanded_instance.dynamic_image(0);
            render::CameraTextureSession commanded_session(commanded_instance,{64,64,1,false,0});
            check(commanded_session.render(pool,64,64).skipped==1 && commanded_session.resources().embedded_images.empty(),
                  "COMMAND allocated fabricated initial pixels without a refresh request");
            check(resource.command_render() && resource.visible(),"COMMAND RENDER did not request visible refresh");
            check(!commanded_session.render(pool,64,64).skipped && !resource.needs_render(),
                  "COMMAND initial request was not consumed/rendered");
            const auto first=commanded_session.resources().embedded_images.at(0).rgba;
            commanded_instance.command_position(1,{2000,120,0});
            (void)commanded_session.render(pool,64,64);
            check(commanded_session.resources().embedded_images.at(0).rgba==first && resource.last_scene_change()==0,
                  "COMMAND refreshed on scene change without a request");
            check(resource.command_render(),"repeat COMMAND RENDER rejected");
            (void)commanded_session.render(pool,64,64);
            const auto second=commanded_session.resources().embedded_images.at(0).rgba;
            check(second!=first && resource.last_scene_change()==1 && !resource.needs_render(),
                  "COMMAND refresh failed to replace retained pixels/consume request");
            commanded_instance.command_position(0,{10000,0,0});
            (void)commanded_session.render(pool,64,64);
            check(!resource.visible(),"COMMAND projection did not become invisible");
            commanded_instance.command_position(1,{2000,0,0});
            resource.command_render();resource.set_visible(false);
            (void)commanded_session.render(pool,64,64);
            check(resource.needs_render() && commanded_session.resources().embedded_images.at(0).rgba==second,
                  "invisible COMMAND consumed a pending request");
            commanded_instance.command_position(0,camera_scene.containers[0].transform.position.value_or(scene::Vec3{}));
            (void)commanded_session.render(pool,64,64);
            check(resource.visible() && resource.needs_render(),"COMMAND request did not survive visibility restoration");
            (void)commanded_session.render(pool,64,64);
            check(!resource.needs_render() && commanded_session.resources().embedded_images.at(0).rgba!=second,
                  "visible COMMAND did not execute its retained request");
            resource.command_render();resource.set_visible(false);resource.set_mark_for_clear(true);
            (void)commanded_session.render(pool,64,64);
            const auto cleared=commanded_session.resources().embedded_images.at(0);
            check(!resource.marked_for_clear() && resource.needs_render() &&
                  resource.last_scene_change()==-999 && resource.last_update()==-999,
                  "clear consumed a request or changed saved counters");
            for(auto byte:cleared.native_pixels) check(byte==0,"RGB clear retained captured scene pixels");
            (void)commanded_session.render(pool,64,64);
            check(!resource.needs_render() && commanded_session.resources().embedded_images.at(0).rgba!=cleared.rgba,
                  "request preserved by clear did not render on the next pass");
            const auto retained=commanded_session.resources().embedded_images.at(0).rgba;
            const auto update_counter=resource.last_update();
            resource.set_visible(false);resource.force_redraw_dynamic();
            (void)commanded_session.render(pool,64,64);
            check(resource.needs_render() && resource.visible() && resource.last_scene_change()==-2 &&
                  resource.last_update()==update_counter && commanded_session.resources().embedded_images.at(0).rgba==retained,
                  "forced dynamic redraw made invisible resource visible before main projection");
            (void)commanded_session.render(pool,64,64);
            check(!resource.needs_render() && resource.last_scene_change()==commanded_instance.scene_change_counter() &&
                  resource.last_update()==update_counter,"visible forced redraw did not consume its retained request");
        }
        for(unsigned format:{0x1907u,0x1908u}) {
            auto grab_scene=camera_scene;
            auto& tags=*grab_scene.containers[0].embedded_image;
            tags.nodes[format_tag].raw={std::uint8_t(format),std::uint8_t(format>>8),0,0};
            tags.nodes[update_mode_tag].raw={4,0,0,0};
            render::VideoConfiguration video{64,64,1,false,0};
            if(format==0x1908) {
                render::detail::Context context(8,8);GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);
                if(bits<8) continue; // Existing alpha-less rejection fixture remains below.
                video.capture_key_profile=render::FrameSelection::KeyOutput::separate_blend_and_constant_alpha;
                grab_scene.key_mode=1;grab_scene.background[3]=0.2f;
            }
            auto control_scene=grab_scene;
            control_scene.containers[0].embedded_image->nodes[update_mode_tag].raw={2,0,0,0};
            runtime::Instance control(control_scene),grab(grab_scene);
            render::CameraTextureSession control_session(control,video),grab_session(grab,video);
            (void)control_session.render(pool,64,64);
            const auto expected=control_session.resources().embedded_images.at(0).native_pixels;
            auto& resource=grab.dynamic_image(0);
            check(resource.original_image().has_data() && !resource.original_image().contents_known(),
                  "loaded GRAB buffer missing or initialized with invented pixels");
            (void)grab_session.render(pool,64,64);
            check(!resource.original_image().contents_known(),"unrequested GRAB wrote CPU pixels");
            resource.command_render();
            const auto first=grab_session.render(pool,64,64);
            const auto cpu_pixels=[&] {
                const auto pixels=resource.original_image().pixels();return Bytes(pixels.begin(),pixels.end());
            };
            check(cpu_pixels()==expected && !resource.needs_render() && first.skipped==1 &&
                  grab_session.resources().embedded_images.empty(),
                  "GRAB readback format/orientation differs or CPU readback fabricated GPU contents");
            resource.command_render();resource.set_mark_for_clear(true);
            const auto clear=grab_session.render(pool,64,64);
            const auto texture=grab_session.resources().embedded_images.at(0).native_pixels;
            check(!clear.skipped && cpu_pixels()==expected && resource.needs_render() &&
                  clear.defined_dynamic_images==std::vector<std::size_t>{0},
                  "GRAB texture clear overwrote CPU pixels or consumed pending request");
            (void)grab_session.render(pool,64,64);
            check(!resource.needs_render() && cpu_pixels()==expected &&
                  grab_session.resources().embedded_images.at(0).native_pixels==texture,
                  "CPU GRAB silently refreshed the sampled texture");
            grab.command_position(1,{2000,120,0});control.command_position(1,{2000,120,0});
            (void)grab_session.render(pool,64,64);(void)control_session.render(pool,64,64);
            check(cpu_pixels()==expected,"GRAB refreshed without a request after scene change");
            resource.command_render();(void)grab_session.render(pool,64,64);
            check(cpu_pixels()!=expected && cpu_pixels()==control_session.resources().embedded_images.at(0).native_pixels &&
                  grab_session.resources().embedded_images.at(0).native_pixels==texture,
                  "repeat GRAB did not isolate original CPU pixels from sampled GPU pixels");
            auto forced_scene=grab_scene;
            auto& forced_tags=*forced_scene.containers[0].embedded_image;
            const auto flag=forced_tags.nodes.size();
            forced_tags.nodes.push_back({7,0x62,1,{},Bytes{1}});forced_tags.nodes[1].children.push_back(flag);
            runtime::Instance forced(forced_scene);render::CameraTextureSession forced_session(forced,video);
            auto& forced_resource=forced.dynamic_image(0);forced_resource.set_mark_for_clear(true);
            (void)forced_session.render(pool,64,64);
            check(!forced_resource.original_image().has_data(),"force-free texture definition retained GRAB CPU storage");
            forced_resource.command_render();const auto fallback=forced_session.render(pool,64,64);
            check(!fallback.skipped && !forced_resource.original_image().has_data() &&
                  forced_session.resources().embedded_images.at(0).native_pixels==expected,
                  "GRAB null-data branch failed to fall back to texture copy");
            // Main camera cannot define this offscreen owner. The capture
            // camera can; force-free must run before choosing CPU vs GPU.
            forced_scene.culling=true;
            forced_scene.containers[0].transform.position=scene::Vec3{2000,0,0};
            auto& self_tags=*forced_scene.containers[0].embedded_image;
            const auto draw_me=self_tags.nodes.size();
            self_tags.nodes.push_back({7,0x52,viewer,{},Bytes{1}});self_tags.nodes[viewer].children.push_back(draw_me);
            runtime::Instance forced_self(forced_scene);
            render::CameraTextureSession self_session(forced_self,video);
            auto& self_resource=forced_self.dynamic_image(0);self_resource.set_mark_for_clear(true);
            const auto invisible_clear=self_session.render(pool,64,64);
            const auto before=self_session.resources().embedded_images.at(0).native_pixels;
            check(invisible_clear.defined_dynamic_images.empty() && self_resource.original_image().has_data(),
                  "offscreen GRAB clear invented a texture draw/force-free event");
            self_resource.command_render();(void)self_session.render(pool,64,64);
            check(!self_resource.original_image().has_data() &&
                  self_session.resources().embedded_images.at(0).native_pixels!=before,
                  "capture self-definition did not force-free before GRAB destination selection");
        }
        for(unsigned format:{0x1907u,0x1908u}) {
            auto clear_scene=camera_scene;clear_scene.key_mode.reset();clear_scene.background_animated=true;
            auto& tags=*clear_scene.containers[0].embedded_image;
            tags.nodes[format_tag].raw={std::uint8_t(format),std::uint8_t(format>>8),0,0};
            tags.nodes[update_mode_tag].raw={3,0,0,0};
            runtime::Instance clear_instance(clear_scene);
            auto& resource=clear_instance.dynamic_image(0);resource.set_mark_for_clear(true);resource.set_visible(false);
            render::CameraTextureSession clear_session(clear_instance,{64,64,1,false,0});
            const auto clear_result=clear_session.render(pool,64,64);
            check(!clear_result.skipped && clear_session.resources().embedded_images.size()==1 &&
                  !resource.marked_for_clear() && !resource.needs_render() && resource.last_scene_change()==-1,
                  "explicit clear incorrectly required scene/key configuration or a render request");
            GLint alpha_bits=0;
            {render::detail::Context context(8,8);glGetIntegerv(GL_ALPHA_BITS,&alpha_bits);}
            const auto& image=clear_session.resources().embedded_images.at(0);
            const auto expected_alpha=format==0x1907 || alpha_bits==0?255:0;
            check(image.source_format==format && image.native_pixels.size()==64*64*(format==0x1908?4:3),
                  "clear lost target texture format");
            for(std::size_t at=0;at<image.rgba.size();at+=4)
                check(image.rgba[at]==0 && image.rgba[at+1]==0 && image.rgba[at+2]==0 && image.rgba[at+3]==expected_alpha,
                      "clear alpha differs from actual framebuffer/target format");
        }
        {
            auto visibility_scene=camera_scene;visibility_scene.culling=true;
            visibility_scene.containers[0].key.emplace();visibility_scene.containers[0].key_active=true;
            visibility_scene.containers[0].key->draw_rgb=false;
            visibility_scene.containers[0].key->draw_key=false;
            runtime::Instance visibility_instance(visibility_scene);
            render::CameraTextureSession visibility_session(visibility_instance,{64,64,1,false,0});
            const auto suppressed=visibility_session.render(pool,64,64);
            check(suppressed.visible_dynamic_images==std::vector<std::size_t>{0} && visibility_instance.dynamic_image(0).visible(),
                  "draw suppression incorrectly suppressed projection visibility");
            visibility_instance.command_position(0,{10000,0,0});
            const auto outside=visibility_session.render(pool,64,64);
            check(outside.visible_dynamic_images.empty() && !visibility_instance.dynamic_image(0).visible(),
                  "offscreen dynamic visibility survived the post-capture reset");
            visibility_instance.command_position(0,camera_scene.containers[0].transform.position.value_or(scene::Vec3{}));
            check(visibility_session.render(pool,64,64).visible_dynamic_images==std::vector<std::size_t>{0} &&
                  visibility_instance.dynamic_image(0).visible(),"ALWAYS capture failed to recover after invisibility");
            visibility_scene.culling=false;visibility_scene.containers[0].transform.position=scene::Vec3{10000,0,0};
            runtime::Instance uncull(visibility_scene);
            check(render::frame(uncull,pool,64,64,1,{},session.resources()).visible_dynamic_images==std::vector<std::size_t>{0},
                  "disabled scene culling failed to retain dynamic visibility");
            visibility_scene=camera_scene;visibility_scene.containers[0].geometry_active=false;
            auto inheritor=reference.containers[0];inheritor.texture_active=false;inheritor.parent=0;
            visibility_scene.containers[0].children.push_back(visibility_scene.containers.size());
            visibility_scene.containers.push_back(inheritor);
            runtime::Instance inherited_visibility(visibility_scene);
            const auto inherited_result=render::frame(inherited_visibility,pool,64,64,1,{},session.resources());
            check(!inherited_result.skipped && inherited_result.visible_dynamic_images==std::vector<std::size_t>{0},
                  "inherited texture visibility was attributed to the drawing child instead of its resource owner");
            visibility_scene.containers.back().geometry_active=false;
            check(render::frame(runtime::Instance(visibility_scene),pool,64,64,1,{},session.resources()).visible_dynamic_images.empty(),
                  "geometry-inactive texture owner was marked visible without a projecting consumer");
        }
        camera_instance.command_position(1,{2000,120,0});
        const auto updated=session.render(pool,64,64);
        check(updated.skipped==0 && session.resources().embedded_images.at(0).rgba!=captured.rgba,
              "ALWAYS camera texture failed to refresh after pose change");
        check(camera_instance.scene_change_counter()==1 && camera_instance.position_change_counter(1)==1,
              "camera capture lost the command's scene change propagation");
        const auto previous_camera_image=session.resources().embedded_images.at(0).rgba;
        camera_instance.command_transform_vector(2,2,{0,0,30});
        camera_instance.command_transform_vector(2,3,{0.5f,1.25f,1});
        camera_instance.command_transform_vector(2,4,{15,5,0});
        const auto transformed=session.render(pool,64,64);
        auto transformed_control=camera_scene;
        transformed_control.containers[1].transform.position=scene::Vec3{2000,120,0};
        transformed_control.containers[2].transform.rotation=scene::Vec3{0,0,30};
        transformed_control.containers[2].transform.scaling=scene::Vec3{0.5f,1.25f,1};
        transformed_control.containers[2].transform.center=scene::Vec3{15,5,0};
        runtime::Instance control_instance(transformed_control);
        render::CameraTextureSession control_session(control_instance,{64,64,1,false,0});
        const auto control_result=control_session.render(pool,64,64);
        check(!transformed.skipped && !control_result.skipped &&
              session.resources().embedded_images.at(0).rgba!=previous_camera_image &&
              session.resources().embedded_images.at(0).rgba==control_session.resources().embedded_images.at(0).rgba &&
              transformed.image.rgba==control_result.image.rgba,
              "vector commands did not reach camera/main render with authored transform semantics");
        check(camera_instance.scene_change_counter()==4 && camera_instance.transform_change_counter(2)==3,
              "rendering changed or lost accumulated transform command counters");

        auto alpha_scene=camera_scene;alpha_scene.key_mode=1;alpha_scene.background[3]=0.2f;
        alpha_scene.containers[0].embedded_image->nodes[format_tag].raw={8,0x19,0,0};
        for(unsigned i=1;i<3;++i) {
            alpha_scene.containers[i].key.emplace();alpha_scene.containers[i].key_active=true;
            (*alpha_scene.containers[i].color)[3]=0.5f;
        }
        runtime::Instance alpha_instance(alpha_scene);
        render::VideoConfiguration alpha_video{64,64,1,false,0,1};
        render::CameraTextureSession no_profile(alpha_instance,alpha_video);
        check(no_profile.render(pool,64,64).skipped==1 && no_profile.resources().embedded_images.empty(),
              "RGBA camera producer guessed a key capability profile");
        alpha_video.capture_key_profile=render::FrameSelection::KeyOutput::separate_blend_and_constant_alpha;
        bool has_alpha=false;
        {render::detail::Context context(8,8);GLint bits=0;glGetIntegerv(GL_ALPHA_BITS,&bits);has_alpha=bits>=8;}
        render::CameraTextureSession alpha_session(alpha_instance,alpha_video);
        const auto alpha_produced=alpha_session.render(pool,64,64);
        if(!has_alpha) {
            check(alpha_produced.skipped==1 && alpha_session.resources().embedded_images.empty(),
                  "alpha-less backend fabricated an RGBA camera capture");
        } else {
            check(!alpha_produced.skipped && alpha_session.resources().embedded_images.size()==1,
                  "RGBA camera producer failed");
            const auto& alpha_image=alpha_session.resources().embedded_images.at(0);
            check(alpha_image.source_format==0x1908 && alpha_image.native_pixels.size()==64*64*4 && alpha_image.rgba[3]==51,
                  "RGBA capture format or background alpha differs");
            unsigned keyed=0;
            for(unsigned y=0;y<64;++y) for(unsigned x=0;x<64;++x) {
                const auto at=(y*64+x)*4;
                keyed+=alpha_image.rgba[at+3]>80 && alpha_image.rgba[at+3]<100;
                for(unsigned channel=0;channel<4;++channel)
                    check(alpha_image.native_pixels[((63-y)*64+x)*4+channel]==alpha_image.rgba[at+channel],
                          "RGBA framebuffer-to-texture row/channel preservation differs");
            }
            check(keyed>0,"RGBA camera capture discarded generated key alpha");
            auto flattened=alpha_session.resources();
            for(std::size_t at=3;at<flattened.embedded_images[0].native_pixels.size();at+=4)
                flattened.embedded_images[0].native_pixels[at]=255;
            const auto opaque_consumer=render::frame(alpha_instance,pool,64,64,1,{},flattened);
            check(opaque_consumer.image.rgba!=alpha_produced.image.rgba,
                  "main render did not sample captured key alpha");

            alpha_scene.key_mode=0;runtime::Instance mode_zero(alpha_scene);
            render::CameraTextureSession zero_session(mode_zero,alpha_video);
            check(!zero_session.render(pool,64,64).skipped && zero_session.resources().embedded_images.at(0).rgba[3]==255,
                  "mode-zero ordinary camera did not force opaque clear alpha");

            alpha_scene.key_mode=1;alpha_scene.use_auto_key=true;
            alpha_video.capture_key_profile=render::FrameSelection::KeyOutput::multipass_without_separate_blend;
            runtime::Instance auto_instance(alpha_scene);render::CameraTextureSession auto_session(auto_instance,alpha_video);
            check(!auto_session.render(pool,64,64).skipped,"auto-key camera producer failed");
            const auto& auto_image=auto_session.resources().embedded_images.at(0);
            for(std::size_t at=3;at<auto_image.rgba.size();at+=4)
                check(auto_image.rgba[at]==51,"texture caller incorrectly ran the editor's auto-key depth pass");

            // The producer never consumes the auto-key plane, including its
            // animation. Combined transparent writes still occur in draw_scene.
            alpha_scene.auto_key_position_animated=true;
            alpha_video.capture_key_profile=render::FrameSelection::KeyOutput::separate_blend_and_constant_alpha;
            runtime::Instance combined_auto(alpha_scene);
            render::CameraTextureSession combined_session(combined_auto,alpha_video);
            check(!combined_session.render(pool,64,64).skipped &&
                  combined_session.resources().embedded_images.at(0).rgba==alpha_image.rgba,
                  "camera auto-key gate suppressed combined writes or consumed the unused animated plane");

            // RGB and RGBA allocations use the same selected key profile while
            // drawing. Only the framebuffer-to-texture copy drops RGB's alpha.
            alpha_scene.containers[0].embedded_image->nodes[format_tag].raw={7,0x19,0,0};
            runtime::Instance rgb_keyed(alpha_scene);
            render::CameraTextureSession rgb_key_session(rgb_keyed,alpha_video);
            check(!rgb_key_session.render(pool,64,64).skipped,"explicit-profile RGB capture failed");
            const auto& rgb_key_image=rgb_key_session.resources().embedded_images.at(0);
            check(rgb_key_image.source_format==0x1907 && rgb_key_image.native_pixels.size()==64*64*3,
                  "explicit-profile RGB capture retained an RGBA allocation");
            for(std::size_t at=0;at<alpha_image.rgba.size();at+=4) {
                for(unsigned channel=0;channel<3;++channel)
                    check(rgb_key_image.rgba[at+channel]==alpha_image.rgba[at+channel],
                          "capture target format changed scene RGB drawing");
                check(rgb_key_image.rgba[at+3]==255,"RGB capture retained framebuffer key alpha");
            }
        }
    }
    {
        auto combined=reference;combined.containers[0].texture_state->secondary_image="IMAGE*gray-stripe";
        const auto result=render::frame(runtime::Instance(combined),pool,64,64);
        check(result.skipped==1 && result.drawn==0 && std::any_of(result.warnings.begin(),result.warnings.end(),
            [](const auto& warning){return warning.find("secondary-image")!=std::string::npos;}),
            "secondary image silently rendered as primary-only texture");
    }
    {
        auto sampling_scene=reference;
        const auto draw=[&] {
            const auto result=render::frame(runtime::Instance(sampling_scene),pool,64,64);
            check(result.drawn==1 && !result.skipped,"image sampling fixture rejected");
            return result.image.rgba;
        };
        sampling_scene.containers[0].texture_state->quality=1;const auto nearest=draw();
        sampling_scene.containers[0].texture_state->quality=2;const auto linear=draw();
        check(nearest!=linear,"authored nearest/linear image quality has no effect");
        auto other=sampling_scene.containers[0];other.geometry_active=false;other.texture_active=false;
        other.texture_state->quality=1;
        sampling_scene.containers.push_back(other);sampling_scene.roots={1,0};
        check(draw()==nearest,"inactive later texture did not update shared image quality before rendering");
        sampling_scene.containers[0].texture_load_order=20;
        sampling_scene.containers[1].texture_load_order=10;
        check(draw()==linear,"shared image quality followed container/draw order instead of texture load order");
        runtime::Instance live(sampling_scene);
        live.set_texture_quality(0,1);
        check(render::frame(live,pool,64,64).image.rgba==nearest,"live shared quality not consumed by renderer");
        live.set_texture_quality(1,2);live.seek(1);
        check(render::frame(live,pool,64,64).image.rgba==linear,"later quality mutation was overwritten by load/draw order");
        live.set_texture_image(0,"IMAGE*gray-stripe");live.seek(2);
        auto rebound=sampling_scene;rebound.containers[0].texture_refs={"IMAGE*gray-stripe"};
        check(render::frame(live,pool,64,64).image.rgba==render::frame(runtime::Instance(rebound),pool,64,64).image.rgba,
              "live image reassignment not consumed by rendering");
        auto picture=sampling_scene;picture.containers.resize(1);picture.roots={0};
        picture.containers[0].geometry_kind=3;picture.containers[0].plugin_names.clear();
        runtime::Instance dynamic_picture(picture);
        const auto before=render::frame(dynamic_picture,pool,64,64).image.rgba;
        dynamic_picture.set_texture_image(0,"IMAGE*wide-alpha");
        const auto after=render::frame(dynamic_picture,pool,64,64);
        picture.containers[0].texture_refs={"IMAGE*wide-alpha"};
        check(after.drawn==1 && !after.skipped && after.image.rgba!=before &&
              after.image.rgba==render::frame(runtime::Instance(picture),pool,64,64).image.rgba,
              "image reassignment failed to update image-geometry bounds or transparency classification");
        sampling_scene.containers.resize(1);sampling_scene.roots={0};
        auto& node=sampling_scene.containers[0];node.texture_refs={"IMAGE*checker"};
        node.texture_state->wrap=0x2901;node.transform.scaling=scene::Vec3{0.5f,0.5f,1};
        node.texture_state->quality=1;const auto aliased=draw();
        node.texture_state->quality=3;const auto mipmapped=draw();
        const auto center=(32*64+32)*4;
        check(mipmapped!=aliased && mipmapped[center]>115 && mipmapped[center]<140 &&
              mipmapped[center+2]>115 && mipmapped[center+2]<140,
              "minified checker did not sample the generated mip chain");
        node.transform.scaling=scene::Vec3{4,4,1};
        const auto detailed=render::frame(runtime::Instance(sampling_scene),pool,64,64);
        node.texture_state->resolution=1;
        const auto coarse=draw();
        if(detailed.driver=="GDI Generic")
            check(coarse==detailed.image.rgba,"software texture LOD capability gate ignored");
        else
            check(coarse!=detailed.image.rgba && coarse[center]>115 && coarse[center]<140,
                  "authored texture resolution did not select coarse mip levels");
    }
    {
        auto colored=source;auto& node=colored.containers[0];node.texture_active=false;
        node.color=std::array<float,4>{1,0,0,1};
        const auto center=(32*64+32)*4;
        for(unsigned mode=4;mode<8;++mode) {
            node.text_state->font_reference="FONT*"+std::to_string(mode);
            node.text_state->font_style=-1;
            render::FrameSelection no_aa;no_aa.line_antialias=false;
            auto result=render::frame(runtime::Instance(colored),pool,64,64,0,no_aa);
            check(result.drawn==1 && !result.skipped && result.image.rgba[center+1]>250 && result.image.rgba[center]<5,
                  "packed text RGB did not replace material color or incorrectly forced transparency");
            result=render::frame(runtime::Instance(colored),pool,64,64);
            check(result.image.rgba[center+1]>120 && result.image.rgba[center+1]<145,
                  "global AA did not classify polygon text as transparent without cached outlines");
            node.text_state->font_style=0; // absent atlas -> polygon fallback, but transparent classification
            auto expected=reference;auto& rect=expected.containers[0];rect.texture_active=false;
            rect.geometry_parameters["use_vertexcolors"]=1;
            rect.geometry_colors={{"upperleft",0x8000ff00},{"upperright",0x8000ff00},{"lowerleft",0x8000ff00},{"lowerright",0x8000ff00}};
            check(render::frame(runtime::Instance(colored),pool,64,64).image.rgba==render::frame(runtime::Instance(expected),pool,64,64).image.rgba,
                  "packed glyph alpha differs from recovered vertex-color submission");
            if(mode&2) {
                node.texture_active=true;rect.texture_active=true;
                node.texture_refs=rect.texture_refs={"IMAGE*gray-stripe"};
                const auto textured=render::frame(runtime::Instance(colored),pool,64,64).image.rgba;
                check(textured==render::frame(runtime::Instance(expected),pool,64,64).image.rgba,
                      "packed glyph colors and UVs differ from textured vertex-color geometry");
                node.texture_active=false;rect.texture_active=false;
                check(textured!=render::frame(runtime::Instance(colored),pool,64,64).image.rgba,
                      "packed color texture probe did not exercise modulation");
            }
            if(mode&1) {
                node.material_lit=rect.material_lit=true;
                node.material_state.emplace();rect.material_state.emplace();
                for(auto* material:{&*node.material_state,&*rect.material_state}) {
                    material->ambient={0,0,0,1};material->diffuse={1,0,0,1};
                    material->specular={0,0,0,1};material->emission={0,0,0,1};
                }
                colored.lights[0].direction=expected.lights[0].direction={0,0,-1};
                colored.lights[0].color=expected.lights[0].color={1,1,1};
                const auto bright=render::frame(runtime::Instance(colored),pool,64,64).image.rgba;
                check(bright==render::frame(runtime::Instance(expected),pool,64,64).image.rgba,
                      "lit packed glyph color differs from ambient/diffuse color-material geometry");
                colored.lights[0].direction={0,0,1};
                check(bright!=render::frame(runtime::Instance(colored),pool,64,64).image.rgba,
                      "packed glyph normal did not respond to light direction");
                node.material_lit=false;node.material_state.reset();
                rect.material_lit=false;rect.material_state.reset();
            }
            node.alpha_active=true;node.transform.alpha=0.5f;node.color=std::array<float,4>{1,0,0,0.1f};
            node.text_state->character_properties.resize(1);auto& property=node.text_state->character_properties[0];
            property.use_alpha=1;property.alpha=0.2f;property.use_color=1;property.color={0,0,1};
            rect.alpha_active=true;rect.transform.alpha=0.5f;
            check(render::frame(runtime::Instance(colored),pool,64,64).image.rgba==render::frame(runtime::Instance(expected),pool,64,64).image.rgba,
                  "packed glyph alpha was multiplied by character/material alpha or RGB tint");
            property.alpha=0;
            const auto hidden=render::frame(runtime::Instance(colored),pool,64,64);
            check(hidden.image.rgba[center+1]<20,"zero-alpha character gate failed for packed colors");
            node.alpha_active=false;node.color=std::array<float,4>{1,0,0,1};node.text_state->character_properties.clear();
        }
    }
    {
        auto styled=source;auto& node=styled.containers[0];
        node.texture_active=false;node.text_state->font_reference="FONT*8";
        node.text_state->font_style=-1;node.material_lit=true;node.material_state.emplace();
        node.material_state->diffuse={1,0,0,1};node.material_state->emission={0.1f,0,0,1};
        node.text_state->character_properties.resize(1);
        auto& property=node.text_state->character_properties[0];
        property.use_color=1;property.color={0.25f,0.75f,0.5f};
        styled.lights[0].direction={0,0,-1};styled.lights[0].color={1,1,1};
        auto expected=styled;auto& control=expected.containers[0];
        control.text_state->character_properties.clear();
        control.material_state->ambient={0.05f,0.15f,0.1f,1};
        control.material_state->diffuse={0.2f,0.6f,0.4f,1};
        control.material_state->specular={0,0,0,1};control.material_state->emission={0,0,0,1};
        const auto draw=[&](const scene::Scene& scene) {
            auto result=render::frame(runtime::Instance(scene),pool,64,64);
            check(result.drawn==1 && !result.skipped,"lit character color rejected");return result.image.rgba;
        };
        check(draw(styled)==draw(expected),"lit character color did not construct temporary RGB material");
        node.alpha_active=control.alpha_active=true;node.transform.alpha=control.transform.alpha=0.5f;
        property.use_alpha=1;property.alpha=0.4f;node.color=std::array<float,4>{1,0,0,0.5f};
        control.color=std::array<float,4>{1,1,1,0.2f};
        check(draw(styled)==draw(expected),"lit character material alpha product differs");
        node.alpha_active=false;node.color=std::array<float,4>{1,0,0,1};
        property.use_alpha=0;node.text_state->text="AA";
        // Zero advance in this fixture overlays the second, unstyled glyph.
        expected=styled;expected.containers[0].text_state->character_properties.clear();
        check(draw(styled)==draw(expected),"temporary character material leaked into the following glyph");
    }
    c.text_state->drop_shadow=true;c.text_state->shadow_direction=0;c.text_state->shadow_distance=80;
    c.text_state->shadow_color=std::array<float,4>{0.5f,0.5f,0.5f,1};
    auto shadow_reference=reference;shadow_reference.containers.push_back(reference.containers[0]);shadow_reference.roots={0,1};
    shadow_reference.containers[1].transform.position=scene::Vec3{80,0,-0.5f};
    shadow_reference.containers[1].color=c.text_state->shadow_color;
    check(frame()==render::frame(runtime::Instance(shadow_reference),pool,64,64).image.rgba,
          "hard shadow did not use its material color and local texture");
    c.text_state->drop_shadow=false;
    c.text_state->font_reference="FONT*0";const auto no_uv=frame();
    c.text_state->font_reference="FONT*2";
    check(frame()==no_uv,"glyph without UV did not retain initial current coordinate");
    c.text_state->font_reference="FONT*3";const auto blue=frame();
    check(blue!=no_uv,"test image cannot distinguish current texture coordinate");
    c.text_state->font_reference="FONT*0";c.texture_state->type=1;
    check(frame()==mapped,"object-linear glyph mapping differs from equivalent packed UVs");
    c.texture_state->rotation_x=60;c.texture_state->rotation_y=60;
    auto plane_reference=reference;
    plane_reference.containers[0].texture_state->type=1;
    plane_reference.containers[0].texture_state->scale_x=2;
    plane_reference.containers[0].texture_state->scale_y=2;
    check(frame()==render::frame(runtime::Instance(plane_reference),pool,64,64).image.rgba,
          "rotated object-plane text differs from equivalent planar texture scale");
    c.texture_state->rotation_x=0;c.texture_state->rotation_y=0;
    {
        auto outline=reference;auto& node=outline.containers[0];node.plugin_names={"Noggi"};
        node.geometry_parameters={{"geomType",1},{"outlineWidth",10}};
        node.texture_state->quality=2;node.texture_state->center_x=2.5f;node.texture_state->center_y=5;
        auto expected=outline;expected.containers[0].texture_active=false;expected.containers[0].color=std::array<float,4>{1,0,0,1};
        // These probes require the preceding glyph and the mesh to share a
        // queue. Global AA would move text/flat contours to the transparent
        // pass but leave successful simple extrusions opaque (577780).
        const auto draw=[&](const scene::Scene& s) {render::FrameSelection no_aa;no_aa.line_antialias=false;
            const auto r=render::frame(runtime::Instance(s),pool,64,64,0,no_aa);
            if(r.skipped) throw std::runtime_error(r.warnings.empty()?"textured geometry rejected":r.warnings.front());return r.image.rgba;};
        check(draw(outline)==draw(expected),"Noggi outline disabled texture or invented UVs instead of initial current coordinate");
        node.texture_state->center_x=-2.5f;
        auto previous=source.containers[0];previous.text_state->font_reference="FONT*3";
        previous.texture_state->type=2;previous.transform.position=scene::Vec3{10000,0,0};
        outline.containers.push_back(previous);outline.roots={1,0};
        for(const auto* name:{"Noggi","2DRibbon"}) {
            auto zero_uv=reference;auto& n=zero_uv.containers[0];n.plugin_names={name};
            n.geometry_parameters.clear();n.expert->outline=true;
            if(std::string(name)=="2DRibbon") n.geometry_parameters={{"nofControlPoints",2},{"nofPolygons",4},
                {"controlPointX_1",-100},{"controlPointX_2",100},{"controlPointW_1",60}};
            auto after_glyph=zero_uv;after_glyph.containers.push_back(previous);after_glyph.roots={1,0};
            check(draw(zero_uv)==draw(after_glyph),"VT outline inherited preceding UV instead of emitting zero UV");
        }
        // Compare the same backend's constant-coordinate sample (not an
        // untextured ideal blue: filter rounding may differ by a byte).
        expected.containers[0].texture_active=true;
        expected.containers[0].color=std::array<float,4>{1,1,1,1};
        expected.containers[0].texture_state->quality=3;
        expected.containers[0].texture_state->center_x=7.5f;
        check(draw(outline)==draw(expected),"Noggi outline lost prior glyph texture coordinates");
        {
            auto ring=outline,control=expected;
            for(auto* s:{&ring,&control}) {
                s->containers[0].plugin_names={"Ring"};s->containers[0].geometry_parameters.clear();
            }
            check(draw(ring)==draw(control),"Ring fill invented UVs instead of retaining current coordinate");
            for(float angle:{360.0f,180.0f}) {
                for(auto* s:{&ring,&control}) {
                    s->containers[0].expert->outline=true;
                    s->containers[0].geometry_parameters["Angle"]=angle;
                }
                check(draw(ring)==draw(control),"Ring contours lost current texture coordinate");
            }
        }
        auto polygon=outline,polygon_control=expected;
        for(auto* s:{&polygon,&polygon_control}) {
            auto& p=s->containers[0];p.geometry_kind=6;p.plugin_names.clear();p.polygon.emplace();
            scene::Container::Polygon::Spline contour;contour.style=0x80;
            for(auto xy:std::array<std::array<float,2>,4>{{{-50,-50},{50,-50},{50,50},{-50,50}}}) {
                scene::Container::Polygon::Point point;point.position=xy;contour.points.push_back(point);
            }
            p.polygon->splines={contour};p.extrusion_active=p.has_extrusion=true;p.extrusion.emplace();
            p.transform.rotation=scene::Vec3{20,35,0};
        }
        check(draw(polygon)==draw(polygon_control),"extrusion without UVs reset prior glyph texture coordinates");
        {
            auto flat=polygon,control=polygon_control;
            for(auto* s:{&flat,&control}) s->containers[0].extrusion_active=false;
            check(draw(flat)==draw(control),"flat Polygon invented UVs instead of retaining current coordinate");
            for(auto* s:{&flat,&control}) s->containers[0].expert->outline=true;
            check(draw(flat)==draw(control),"Polygon contours lost retained current texture coordinate");
        }
        auto extruded_noggi=polygon_control;
        auto& n=extruded_noggi.containers[0];n.geometry_kind=4;n.plugin_names={"Noggi"};n.polygon.reset();
        n.geometry_parameters={{"width",100},{"height",100},{"stretch",0},
            {"bevel_0",0},{"bevel_1",0},{"bevel_2",0},{"bevel_3",0}};
        n.texture_state->center_x=n.texture_state->center_y=0;n.texture_state->quality=3;
        const auto textured_cap=draw(extruded_noggi);
        n.texture_active=false;
        check(textured_cap!=draw(extruded_noggi),"Noggi extruded cap lost material texture");
        n.texture_active=true;n.extrusion_active=false;
        check(textured_cap!=draw(extruded_noggi),"textured Noggi extrusion remained flat");
        for(const auto* name:{"Circle","Rectangle"}) {
            n.plugin_names={name};n.geometry_parameters.clear();n.extrusion_active=true;
            const auto textured=draw(extruded_noggi);
            n.texture_active=false;
            check(textured!=draw(extruded_noggi),"Circle/Rectangle extrusion lost texture");
            n.texture_active=true;n.extrusion_active=false;
            check(textured!=draw(extruded_noggi),"textured Circle/Rectangle extrusion remained flat");
        }
    }
    c.texture_state->type=2;
    source.containers.push_back(c);source.roots={0,1};
    source.containers[0].text_state->font_reference="FONT*3";
    source.containers[0].transform.position=scene::Vec3{10000,0,0};
    check(frame()==blue,"glyph without UV reset the coordinate emitted by preceding offscreen glyph");
    render::FrameResources snapshot;
    snapshot.decoded_assets=std::make_shared<render::FrameResources::DecodedAssets>();
    runtime::Instance cached_instance(source);
    const auto uncached=render::frame(cached_instance,pool,64,64);
    const auto cached=render::frame(cached_instance,pool,64,64,0,{},snapshot);
    check(cached.image.rgba==uncached.image.rgba && cached.skipped==uncached.skipped,"decoded snapshot changed render output");
    check(!snapshot.decoded_assets->fonts.empty() && !snapshot.decoded_assets->images.empty(),"decoded snapshot did not retain assets");
    const auto font_count=snapshot.decoded_assets->fonts.size(),image_count=snapshot.decoded_assets->images.size();
    const auto reused=render::frame(cached_instance,pool,64,64,0,{},snapshot);
    check(reused.image.rgba==cached.image.rgba && snapshot.decoded_assets->fonts.size()==font_count &&
          snapshot.decoded_assets->images.size()==image_count,"decoded snapshot reuse changed pixels or grew duplicate entries");
    {
        auto local=source;local.function_plugins.clear();
        scene::FunctionPlugin plugin;plugin.name="DataText";plugin.container=1;
        plugin.parameters={{"FieldName",8,std::string("value")}};
        local.function_plugins.push_back(plugin);
        runtime::Instance instance(local),peer(local);
        datapool::Structure scope("local");
        auto& value=static_cast<datapool::Value&>(scope.add(std::make_unique<datapool::Value>("value")));
        datapool::DataTextBinding binding(instance,0,scope);
        const auto before=render::frame(instance,pool,64,64);
        value.set("");
        const auto empty=render::frame(instance,pool,64,64);
        auto expected=local;expected.containers[1].text_state->text="";
        check(empty.image.rgba==render::frame(runtime::Instance(expected),pool,64,64).image.rgba &&
              empty.image.rgba!=before.image.rgba,"DataText callback did not update rendered glyphs");
        value.set(local.containers[1].text_state->text);
        check(render::frame(instance,pool,64,64).image.rgba==before.image.rgba,"DataText restore retained stale layout");
        check(peer.text(1)==local.containers[1].text_state->text &&
              instance.source().containers[1].text_state->text==peer.text(1),"DataText mutated authored/peer text");
    }
}

#pragma once

// Texturemanager::Bind_Environment 66F530 hands the authored mode to glTexEnvi;
// GL_TEXTURE_ENV_COLOR is never set, so GL_BLEND yields Cf*(1-Ct) (A=Af*At).
inline void test_texture_environment() {
    using namespace videlicet;
    const auto require=[](bool ok,const char* why){if(!ok) throw std::runtime_error(why);};
    const auto render=[](unsigned environment) {
        scene::Scene rect;rect.containers.resize(1);rect.roots={0};
        auto& c=rect.containers[0];c.name="panel";c.geometry_kind=4;c.plugin_names={"Rectangle"};c.geometry_active=true;
        c.color=std::array<float,4>{1,1,1,1};
        c.texture_refs={"#7"};c.texture_active=true;c.texture_state.emplace();c.texture_state->environment=environment;
        runtime::Instance instance(rect);
        auto& pixels=instance.texture_created_picture(0)->original();
        pixels.set_size(2,2);pixels.set_format(0x1908);
        pixels.write(std::vector<std::uint8_t>{255,0,0,255,255,0,0,255,255,0,0,255,255,0,0,255});
        return render::frame(instance,{},128,96);
    };
    const auto centre=[](const render::Result& r) {
        const std::size_t p=(std::size_t(r.image.height/2)*r.image.width+r.image.width/2)*4;
        return std::array<int,3>{r.image.rgba[p],r.image.rgba[p+1],r.image.rgba[p+2]};
    };
    const auto blend=render(0x0BE2),modulate=render(0x2100);
    require(blend.skipped==0 && blend.drawn==1,"GL_BLEND texture environment was not drawn");
    const auto b=centre(blend),m=centre(modulate);
    require(b[0]<20 && b[1]>235 && b[2]>235,"GL_BLEND with default env color is not Cf*(1-Ct)");
    require(m[0]>235 && m[1]<20 && m[2]<20,"GL_MODULATE baseline changed");
    const auto unknown=render(0x0104);
    require(unknown.skipped==1 && std::any_of(unknown.warnings.begin(),unknown.warnings.end(),[](const auto& w) {
        return w.find("unsupported texture environment mode 260")!=std::string::npos;
    }),"unrecognized texture environment was silently drawn");
}

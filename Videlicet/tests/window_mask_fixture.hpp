#pragma once
inline void test_window_mask() {
    using namespace videlicet;
    const auto require=[](bool ok){if(!ok) throw std::runtime_error("window-mask render regression");};
    scene::Scene s;s.containers.resize(2);s.roots={0};
    s.containers[0].children={1};
    auto& parent=s.containers[0];
    parent.window_mask_active=true;parent.window_mask.emplace();
    parent.window_mask->x=0;parent.window_mask->y=0;
    parent.window_mask->width=50;parent.window_mask->height=100;
    auto& c=s.containers[1];c.parent=0;c.geometry_kind=4;c.geometry_active=true;
    c.plugin_names={"Rectangle"};c.material_enabled=true;c.color=std::array<float,4>{1,0,0,1};
    const auto render=[&](){return render::frame(runtime::Instance(s),{},64,64);};
    const auto reds=[](const render::Result& r){
        unsigned n=0;for(std::size_t i=0;i<r.image.rgba.size();i+=4)
            n+=r.image.rgba[i]>240 && r.image.rgba[i+1]<10;return n;
    };
    parent.window_mask_active=false;auto full=render();require(full.skipped==0 && reds(full)>0);
    parent.window_mask_active=true;auto left=render();require(left.skipped==0 && reds(left)*2==reds(full));
    parent.window_mask->inherit=false;require(render().image.rgba==full.image.rgba);
    parent.window_mask->inherit=true;c.window_mask_active=true;c.window_mask=parent.window_mask;
    c.window_mask->x=50;auto right=render();require(reds(right)==reds(left) && right.image.rgba!=left.image.rgba);
    c.window_mask->width=0;require(reds(render())==0);
    c.window_mask->width=50;c.window_mask->tracking=true;
    require(render().skipped==0); // No referenced container: tracking does nothing.
    c.window_mask->track_container="1/1";
    auto tracked=render();require(tracked.skipped==0 && reds(tracked)>reds(right));
    c.window_mask->track_container="99/1";require(render().image.rgba==right.image.rgba);
    c.window_mask->track_container="T0/1/1";require(render().image.rgba==tracked.image.rgba);
    c.window_mask->tracking=false;c.window_mask->animated=true;require(render().skipped==0);
    c.director_name="Default";
    auto& ch=c.window_mask->channels[0];ch.keys.resize(2);
    ch.keys[0].time=0;ch.keys[0].value={0};ch.keys[1].time=1;ch.keys[1].value={50};
    runtime::Instance animated(s);animated.seek_stage(1);
    require(animated.window_mask(1)->x==50);
    animated.seek_stage(0);require(animated.window_mask(1)->x==0);
    animated.configure_playback(1.0/30);animated.show_director(0,1);
    require(animated.window_mask(1)->x==50 && s.containers[1].window_mask->x==50);
    // A later, fully transparent helper must still supply bounds. Tracking
    // follows its transform and is recomputed for each viewport/frame.
    scene::Scene moving=s;
    moving.containers.push_back(s.containers[1]);
    moving.containers[0].children.push_back(2);
    moving.containers[1].window_mask->track_container="1/2";
    moving.containers[1].window_mask->tracking=true;
    auto& helper=moving.containers[2];helper.window_mask_active=false;
    helper.alpha_active=true;helper.transform.alpha=0;
    helper.transform.scaling=scene::Vec3{0.5f,1,1};
    auto centered=render::frame(runtime::Instance(moving),{},128,96);
    helper.transform.position=scene::Vec3{25,0,0};
    auto shifted=render::frame(runtime::Instance(moving),{},128,96);
    require(centered.skipped==0 && shifted.skipped==0 && reds(centered)>0 && reds(shifted)>0);
    require(centered.image.rgba!=shifted.image.rgba);
    auto resized=render::frame(runtime::Instance(moving),{},256,192);
    require(resized.skipped==0 && reds(resized)>reds(shifted));
}

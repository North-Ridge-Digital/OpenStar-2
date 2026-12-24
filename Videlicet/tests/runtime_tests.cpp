#include "videlicet/runtime.hpp"
#include "videlicet/event_section.hpp"
#include "videlicet/event_state.hpp"
#include "videlicet/picture_texture_handles.hpp"
#include "videlicet/texture_manager_slots.hpp"
#include "videlicet/texture_memory.hpp"
#include "videlicet/picture_geometry.hpp"
#include "videlicet/gl_extensions.hpp"
#include "videlicet/still_picture.hpp"
#include "videlicet/still_texture.hpp"
#include "videlicet/texture_format.hpp"
#include "../src/runtime_spline.hpp"
#include "../src/runtime_tangent.hpp"

#include <cmath>
#include <cstring>
#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace videlicet;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
void close(double a, double b, const char* message) {
    if(!std::isfinite(a) || !std::isfinite(b) || std::abs(a-b)>=1e-5)
        throw std::runtime_error(std::string(message)+": got "+std::to_string(a)+", expected "+std::to_string(b));
}
scene::Keyframe key(float time, float x, float y = 0, float z = 0) {
    scene::Keyframe k;
    k.time = time; k.value = {x,y,z};
    return k;
}
template<class F> void rejects(F action) {
    try { action(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("invalid runtime input accepted");
}

int main() {
    try {
        {
            // PLUGIN_EXEC_PER_FIELD order (calculate_zsort 62FF40, update_local_data 641070, calculate_local_data
            // 58E8E0): scene plugins; per container geometry, then its function plugins; children; next sibling.
            // A function-less inactive container is skipped with its subtree; one with a plugin is not.
            scene::Scene source;source.containers.resize(6);source.roots={0,3,5};
            source.containers[0].children={1,2};source.containers[3].children={4};
            for(const auto [owner,name]:std::initializer_list<std::pair<int,const char*>>{{2,"a"},{0,"b"},{-1,"s"},{0,"c"},{4,"d"},{5,"e"}}) {
                scene::FunctionPlugin plugin;plugin.name=name;
                if(owner>=0) plugin.container=std::size_t(owner);
                source.function_plugins.push_back(plugin);
            }
            runtime::Instance instance(source);
            const auto text=[&] {
                std::string out;
                for(const auto& step:runtime::per_field_order(instance)) {
                    out+=step.container==std::size_t(-1)?"S":std::to_string(step.container);
                    out+=step.plugin?":"+source.function_plugins[*step.plugin].name:":g";out+=' ';
                }
                return out;
            };
            require(text()=="S:s 0:g 0:b 0:c 1:g 2:g 2:a 3:g 4:g 4:d 5:g 5:e ",("per-field walk order differs: "+text()).c_str());
            instance.set_visible(3,false);instance.set_visible(5,false);instance.set_visible(1,false);
            require(text()=="S:s 0:g 0:b 0:c 2:g 2:a 5:g 5:e ",("inactive containers not skipped as calculate_local_data does: "+text()).c_str());
        }
        {
            // TEXTURE::operator= 66DEC0: a copied container's texture references the same picture (create_reference),
            // except a non-database dynamic picture, which gets a new pool picture "Dynamic" (PICTURE::operator=).
            scene::Scene source;source.containers.resize(2);source.roots={0,1};
            for(auto& node:source.containers){node.texture_refs={""};node.texture_state.emplace();}
            runtime::Instance instance(source);
            auto picture=runtime::StillPicture::create_api_image(4,4,0x1908);
            instance.set_texture_picture(0,picture,false);
            const auto before=picture->reference_count();
            const auto copy=instance.copy_container(0,1,runtime::TreePlace::last_child);
            require(instance.texture_created_picture(copy)==picture && picture->reference_count()==before+1,
                    "a copied texture does not reference the same picture as TEXTURE::operator= does");
        }
        {
            scene::Scene source;source.containers.resize(2);source.roots={0,1};
            for(auto& node:source.containers){node.texture_refs={""};node.texture_state.emplace();}
            runtime::Instance instance(source);
            const auto old=instance.texture_created_picture(0);
            old->set_quality(6);old->set_color_quality(0);old->set_compression(1);
            auto imported=runtime::StillPicture::create_api_image(4,4,0x1908);
            instance.set_texture_picture(0,imported,false);
            require(old->reference_count()==0 && imported->reference_count()==1,"attachment lease transfer");
            require(imported->quality()==6 && imported->color_quality()==0 && imported->compression()==1,"old effective settings not transferred");
            imported->set_quality(2);
            instance.set_texture_picture(0,imported,false);
            require(imported->quality()==2 && imported->reference_count()==1,"same image assignment was not a no-op");
            instance.set_affect_image_quality(1,false);instance.set_texture_quality(1,1);
            instance.set_texture_picture(1,imported,false);
            require(imported->reference_count()==2 && imported->quality()==2 && instance.texture_quality(1)==1,"private texture quality altered shared image");
            {
                auto copy=instance;
                require(imported->reference_count()==4,"copied instance did not acquire attachment leases");
            }
            require(imported->reference_count()==2,"copied instance retained attachment leases");
            instance.set_texture_picture(0,nullptr,false);
            require(!instance.texture_created_picture(0) && instance.texture_image(0).empty() && imported->reference_count()==1,"pointer detach failed");
            instance.set_texture_image(1,"IMAGE*replacement");
            require(imported->reference_count()==0,"static replacement retained pointer lease");
            bool rejected=false;try{instance.set_texture_picture(1,imported,false);}catch(const std::exception&){rejected=true;}
            require(rejected && instance.texture_image(1)=="IMAGE*replacement","unresolved static replacement mutated binding");
        }
        {
            scene::Channel channel;channel.property=3;
            channel.keys={key(0.25f,1,0,2),key(0.75f,3,1,4)};
            runtime::ScaleTrack track(channel);
            const auto before=track.sample(0).value(),middle=track.sample(0.5).value();
            close(before[1],0,"scale before first key");close(middle[0],2,"scale X midpoint");
            close(middle[1],0.5,"scale Y midpoint");close(middle[2],3,"scale Z midpoint");
            scene::Scene source;source.stage_count=1;source.containers.resize(2);source.roots={0};
            source.containers[0].director_name="Default";source.containers[0].children={1};source.containers[1].parent=0;
            source.containers[1].director_name="Default";
            source.containers[1].channels={channel};source.containers[1].transform.scaling=scene::Vec3{9,9,9};
            source.timelines={{"Default",0,1}};
            runtime::Instance instance(source);instance.seek_stage(0);
            close(instance.pose()[1].scaling->y,0,"stage scaling pre-key hold");
            instance.configure_playback(0.25);instance.show_director(0,0.5);
            close(instance.pose()[1].scaling->y,0.5,"SHOW omitted scaling");
            instance.start_director(0,0);instance.tick(2);
            close(instance.pose()[1].scaling->x,2,"tick omitted scaling");
            close(instance.pose()[1].scaling->y,0.5,"tick scale Y differs");
            channel.keys.resize(1);require(!runtime::ScaleTrack(channel).sample(0),"one scaling key must not write");
            channel.keys={key(0.333667f,1,0,1),key(0.617284f,1,1,1)};
            for(auto& k:channel.keys) {k.shape.left_weight=k.shape.right_weight=0.3f;k.has_easing=true;}
            auto scalar=channel;for(auto& k:scalar.keys) k.value={k.value[1]};
            const runtime::ScaleTrack scale_curve(channel);
            const runtime::FloatTrack fine(scalar,2.5e-5),coarse(scalar);
            bool distinguishes=false;
            for(double t:{0.37,0.40,0.43,0.46,0.50,0.55}) {
                close(scale_curve.sample(t)->at(1),*fine.sample(t),"scale spline used wrong tolerance");
                distinguishes|=std::abs(*fine.sample(t)-*coarse.sample(t))>1e-4;
            }
            require(distinguishes,"scale tolerance regression has no distinguishing samples");
        }
        {
            // AN_CHANNEL_ROTATE::DoAnimateCalculation 4296C0: three scalar splines (closeness 0.01), not the position path; AN_CONTAINER::Animate 4322E0: time - offset
            scene::Channel channel;channel.property=2;
            channel.keys={key(0.5f,0,10,-30),key(1.5f,90,40,30),key(2.5f,45,-20,0)};
            for(auto& k:channel.keys) {k.shape.left_weight=k.shape.right_weight=0.3f;k.has_easing=true;}
            channel.keys[1].shape.left_angle=0.4f;channel.keys[1].shape.right_angle=0.4f;
            const runtime::RotationTrack rotation(channel);
            std::array<scene::Channel,3> lanes;
            for(unsigned c=0;c<3;++c) {lanes[c]=channel;for(auto& k:lanes[c].keys) k.value={k.value[c]};}
            const runtime::FloatTrack lane_x(lanes[0]),lane_y(lanes[1]),lane_z(lanes[2]);
            const runtime::PositionTrack position(channel);
            bool differs_from_position=false;
            for(double t:{0.7,1.0,1.3,1.9,2.2}) {
                const auto r=rotation.sample(t).value();
                close(r[0],*lane_x.sample(t),"rotation X is a scalar spline");
                close(r[1],*lane_y.sample(t),"rotation Y is a scalar spline");
                close(r[2],*lane_z.sample(t),"rotation Z is a scalar spline");
                const auto p=position.sample(t).value();
                differs_from_position|=std::abs(p[0]-r[0])+std::abs(p[1]-r[1])+std::abs(p[2]-r[2])>1e-3;
            }
            require(differs_from_position,"rotation regression test has no sample where the position path differs");
            {
                // QUATERNION segment (4296C0): the earlier key's 0C35 = 1 slerps the keys' quaternions with its 0C34 extra spins; an AXIS
                // segment of the same channel keeps the scalar splines; t is the segment fraction of the (loop-adjusted) time.
                scene::Channel q;q.property=2;
                q.keys={key(0,0,0,0),key(2,90,0,0),key(4,0,0,0)};
                q.keys[0].interpolation=1;
                const runtime::RotationTrack track(q);
                close(track.sample(1.0).value()[0],45,"QUATERNION half way about x");
                close(track.sample(0.5).value()[0],22.5,"QUATERNION a quarter about x");
                require(std::abs(runtime::quaternion_rotation({0,0,0},{90,0,0},0.5f,0)[0]-45)<1e-3,"shared quaternion_rotation");
                // Matrix::get_rotation 00428880 multiplies by float(lfData[3]): float(pi / 6) gives 30.000002, not 30 (a double factor), and
                // -0.317357 rad (0xbea27c9e) gives -18.183218, not -18.183216
                {const std::uint32_t bits=0x3f060a92u; float r; std::memcpy(&r,&bits,4); require(runtime::matrix_radians_to_degrees(r)==30.000001907348633f,"radians to degrees: float(pi/6) -> 30.000002");}
                {
                    const std::uint32_t bits=0xbea27c9eu; float r; std::memcpy(&r,&bits,4);
                    require(runtime::matrix_radians_to_degrees(r)==-18.183218002319336f,"radians to degrees: the float factor's last bit");
                }
                scene::Channel axis=q;axis.keys[0].interpolation=0;
                const runtime::RotationTrack spline(axis);
                require(std::abs(spline.sample(0.5).value()[0]-track.sample(0.5).value()[0])>0.5,"QUATERNION differs from the scalar spline (test discriminates)");
                close(track.sample(3.0).value()[0],spline.sample(3.0).value()[0],"the AXIS segment after it stays the scalar spline");
                // one extra spin: phi = t (pi + theta) -> half way the rotation is 2 phi = 225 degrees about x, read back as -135
                q.keys[0].extra_spins=1;
                close(runtime::RotationTrack(q).sample(1.0).value()[0],-135,"one extra spin");
                q.keys[0].extra_spins=0;q.keys[1].extra_spins=1;
                close(runtime::RotationTrack(q).sample(1.0).value()[0],45,"the spins are the earlier key's");
            }
            close(rotation.sample(0.1).value()[1],10,"rotation before the first key holds the first key");
            close(rotation.sample(3.0).value()[0],45,"rotation after the last key holds the last key");
            channel.keys.resize(1);require(!runtime::RotationTrack(channel).sample(0),"one rotation key must not write");
            channel.keys={key(0.5f,0,10,-30),key(1.5f,90,40,30)};
            for(auto& k:channel.keys) {k.shape.left_weight=k.shape.right_weight=0.3f;k.has_easing=true;}
            const runtime::RotationTrack plain(channel);
            // the container's animation offset: every group is animated at (director time - offset) and the director's bounds move with it
            scene::Scene source;source.stage_count=1;source.containers.resize(2);source.roots={0};
            source.containers[0].director_name="Default";source.containers[0].children={1};source.containers[1].parent=0;
            source.containers[1].director_name="Default";
            source.containers[1].channels={channel};
            source.containers[1].animation_block=true;source.containers[1].animation_offset=0.75f;
            source.timelines={{"Default",0,3}};
            runtime::Instance instance(source);
            instance.configure_playback(0.25);
            const auto bounds=instance.director_bounds(0);
            close(bounds.first,0.5+0.75,"container offset moves the director start");
            close(bounds.second,1.5+0.75,"container offset moves the director end");
            instance.show_director(0,1.25);
            close(instance.pose()[1].rotation->y,10,"offset: the first key is reached at key time + offset");
            instance.show_director(0,2.0);
            close(instance.pose()[1].rotation->y,plain.sample(1.25).value()[1],"offset: pose at director time 2.0 is the channel at 1.25");
            instance.show_director(0,0.25);
            close(instance.pose()[1].rotation->x,0,"offset: before the first key the first key holds");
        }
        {
            runtime::EventState state({{0,0,0,0,"Start"},{1,0,0,0,"End"}});
            state.reset(0,false);
            require(state.passed(0) && !state.passed(1),"reset did not consume the starting stop");
            require(!state.stop(0.5,false) && state.stop(0.995,false)==1,"forward stop boundary tolerance");
            require(!state.stop(2,false),"passed stop fired twice");
            state.reset(1,true);
            require(state.passed(1) && !state.passed(0) && state.stop(0.005,true)==0,"reverse stop/reset semantics");
            runtime::EventState directions({{0,0,1,0,"forward"},{1,0,2,0,"reverse"}});
            require(directions.stop(2,false)==0 && !directions.stop(2,false),"forward direction gate");
            directions.reset(2,true);require(directions.stop(-1,true)==1 && !directions.stop(-1,true),"reverse direction gate");
            runtime::EventState pauses({{1,3,2,0.5f,"Delay"},{2,3,1,0.25f,"Delay2"}});
            auto pause=pauses.pause(3,false);
            require(pause && pause->key==0 && pause->start==1 && pause->end==1.5 && !pauses.passed(0),"pause detection changed state or honored stop direction");
            pauses.finish_pause(0);pause=pauses.pause(3,false);
            require(pause && pause->key==1 && pause->end==2.25,"completed pause not skipped");
            pauses.reset(3,true);pause=pauses.pause(0,true);
            require(pause && pause->key==0 && pause->end==0.5,"reverse pause traversal or span changed");
            runtime::EventState tags({{0,4,0,0,"next"},{1,0,0,0,"stop"}});unsigned calls=0;
            require(tags.stop(2,false,[&]{++calls;})==1 && calls==1 && tags.passed(0),"NextTag callback ordering");
            rejects([&]{state.finish_pause(0);});
        }
        {
            std::vector<scene::EventKey> events{{0,0,0,0,"Start"},{1,0,0,0,"End"}};
            auto section=runtime::named_event_section(events,"Start","End");
            require(section && section->from==0 && section->to==1,"forward named event section");
            section=runtime::named_event_section(events,"End","Start");
            require(section && section->from==1 && section->to==0,"reverse named event section");
            require(!runtime::named_event_section(events,"start","End"),"section names must be case sensitive");
            events.insert(events.begin()+1,{0.5,99,0,0,""});
            require(!runtime::named_event_section(events,"Start","End"),"intervening unnamed/non-stop event ignored");
            events[1].time=0.005;
            require(runtime::named_event_section(events,"Start","End").has_value(),"near-boundary event tolerance lost");
            events[1].time=0.5;events.push_back({2,0,0,0,"Start"});events.push_back({3,0,0,0,"End"});
            section=runtime::named_event_section(events,"Start","End");
            require(section && section->from==2 && section->to==3,"later valid section not selected");
        }
        {
            scene::Scene s;s.containers.resize(1);s.roots={0};s.stage_count=1;
            s.timelines={{"Default",2,20}};s.containers[0].director_name="Default";
            s.containers[0].geometry_parameters={{"width",999}};
            scene::Channel lane;lane.keys={key(0,10),key(2,30)};
            for(auto& k:lane.keys) k.value.resize(1);
            lane.keys.back().name="End";
            s.containers[0].geometry_parameter_channels={{"width",3,lane}};
            runtime::Instance instance(s),peer(s);
            instance.seek(1);close(instance.geometry_parameters(0).at("width"),20,"geometry direct sample");
            instance.seek_stage(3);close(instance.geometry_parameters(0).at("width"),20,"geometry director offset");
            instance.seek_stage(2);close(instance.geometry_parameters(0).at("width"),10,"geometry backward seek");
            close(peer.geometry_parameters(0).at("width"),999,"geometry peer isolation");
            close(instance.source().containers[0].geometry_parameters.at("width"),999,"geometry source isolation");
            require(!instance.retime_geometry_key(0,"width","end",4),"key names must be case sensitive");
            require(instance.retime_geometry_key(0,"width","End",4),"geometry named key not found");
            instance.seek(2);close(instance.geometry_parameters(0).at("width"),20,"retimed geometry sample");
            require(instance.source().containers[0].geometry_parameter_channels[0].channel.keys[1].time==2,
                    "retiming mutated authored key");
            instance.configure_playback(1.0/30);instance.start_director(0,0);instance.tick(150);
            require(instance.playback(0).active(),"retimed geometry bounds still use authored endpoint");
            const auto frames_before=instance.playback(0).frames();
            require(instance.retime_geometry_key(0,"width","End",8),"live geometry key retime failed");
            require(instance.playback(0).frames()==frames_before && instance.playback(0).active(),
                    "retiming reset or stopped the clock");
            instance.tick(181); // Cached end is still 6 seconds, not the new 10.
            require(!instance.playback(0).active(),"tick unexpectedly refreshed cached animation end");
            instance.show_director(0,0);instance.continue_director(0,200);instance.tick(410);
            require(instance.playback(0).active(),"SHOW did not refresh retimed bounds");
            close(instance.playback(0).timeline(),7,"retime/show/continue retrace continuity");
            instance.seek(0); // Explicit diagnostic seek ends clocked playback.
            instance.retime_geometry_key(0,"width","End",2);
            instance.configure_playback(1.0/30);instance.show_director(0,4);
            close(instance.geometry_parameters(0).at("width"),30,"geometry director show");
        }
        {
            // Named keys on a container transform channel (HolidayCountdown's fade1/anim1 via DataKeyTime).
            scene::Scene s;s.containers.resize(1);s.roots={0};s.stage_count=1;
            s.timelines={{"Default",0,10}};s.containers[0].director_name="Default";
            scene::Channel position;position.property=1;
            position.keys={key(0,0,0,0),key(2,100,0,0)};position.keys.back().name="fade";
            s.containers[0].channels={position};
            runtime::Instance instance(s);
            instance.seek(1);close(instance.pose()[0].position->x,50,"transform channel baseline");
            require(!instance.retime_named_key(0,"Fade",4),"named key names must be case sensitive");
            require(instance.retime_named_key(0,"fade",4),"transform named key not found");
            instance.seek(1);close(instance.pose()[0].position->x,25,"retimed transform key");
            require(instance.source().containers[0].channels[0].keys[1].time==4,"retimed key not stored");
            bool crossing=false;try {(void)instance.retime_named_key(0,"fade",-1);}catch(const std::invalid_argument&) {crossing=true;}
            require(crossing,"negative key time accepted");
        }
        {
            runtime::PictureCompressedData saved;
            const std::vector<std::uint8_t> bytes{9,8,7,6};
            saved.load_size(4);saved.load_id(1);saved.load_bytes(bytes);
            require(saved.size(1)==0 && !saved.data(1),"size before recognized ID was accepted");
            saved.load_size(3);saved.load_bytes(bytes);
            require(saved.size(1)==3 && saved.data(1)[2]==7 && !saved.data(3) && saved.size(3)==0,
                    "compressed getters lost ID matching or declared extent");
            saved.load_id(2);saved.load_size(123);
            require(saved.size(2)==3 && saved.data(2)[0]==9,"unsupported ID cleared prior size/storage");
            require(saved.compression_ok(0)==0 && saved.compression_ok(1)==0 && saved.compression_ok(2)==3,
                    "loaded compression comparison differs");
            saved.load_id(3);saved.load_size(5);
            bool rejected=false;try {saved.load_bytes(bytes);}catch(const std::runtime_error&) {rejected=true;}
            require(rejected,"truncated compressed token accepted");
            saved.load_size(4);saved.load_bytes(bytes);
            runtime::PictureLoadPolicy policy;policy.saved_compressed=saved;
            runtime::StillPicture owner(false);owner.apply_load_policy(policy);
            owner.set_free_policy(false,false);owner.free_pixel_data();
            require(owner.saved_compressed().size(3)==4,"disabled release freed compressed storage");
            owner.set_free_policy(false,true);owner.free_pixel_data();
            require(owner.saved_compressed().id()==3 && owner.saved_compressed().size(3)==0 &&
                    !owner.saved_compressed().data(3) && policy.saved_compressed.data(3)[3]==6,
                    "compressed release lost ID or freed decoded source ownership");
            require(runtime::is_compressed_image(0x83f2) && runtime::compressed_image_id(0x83f2)==0 &&
                    runtime::compressed_image_id(0x83f1)==1 && runtime::compressed_image_id(0x83f3)==3 &&
                    !runtime::is_compressed_image(0x1908) && runtime::compressed_image_id(0x1908)==0,
                    "saved compressed format ID quirk differs");
        }
        {
            using runtime::texture_internal_format;
            for(int mode=1;mode<=3;++mode) {
                require(texture_internal_format(0x1907,mode,0,true)==unsigned(0x83f0+mode),"compressed internal format mapping differs");
                require(texture_internal_format(0x1908,mode,2,true)==0x8056 &&
                        texture_internal_format(0x1907,mode,2,true)==0x8050,"color-quality override lost precedence");
                require(texture_internal_format(0x1907,mode,0,false)==0x1907 &&
                        texture_internal_format(0x1907,mode,0,true,true)==0x1907 &&
                        texture_internal_format(0x1907,mode,0,true,false,true)==0x1907,"compression capability/provider gate differs");
            }
            require(texture_internal_format(0x1906,1,2,true)==0x83f1 &&
                    texture_internal_format(0x1908,4,0,true)==0x1908,"format fallback or non-RGB color-quality branch differs");
        }
        {
            runtime::StillTexture texture;
            auto picture=std::make_shared<runtime::StillPicture>(false);
            picture->original().set_size(3,5);picture->original().set_format(0x1907);
            picture->original().write(std::vector<std::uint8_t>(45,31));picture->rebuild_texture();
            picture->set_free_policy(false,true);
            texture.set_image(picture,false,[]{},[]{});
            std::string calls;
            const auto define=[&](runtime::StillPicture& owner) {
                calls+='D';require(owner.original().has_data(),"forced CPU release preceded upload");
                owner.texture_handles().set_handle(9,12);
            };
            const auto matrix=[&](float scale,const auto& geometry) {
                calls+='M';require(scale==2 && geometry.original==runtime::PictureGeometry::Size{3,5},"draw matrix inputs lost");
            };
            const auto bind=[&](unsigned handle){calls+='B';require(handle==12,"bind preceded texture definition");};
            texture.prepare_draw(9,2,define,matrix,bind);
            require(calls=="MDMB" && !picture->original().has_data(),"initial refresh ordering differs");
            calls.clear();texture.prepare_draw(9,0,define,matrix,bind);
            require(calls=="B" && texture.draw_scale()==2,"unchanged draw recalculated or accepted nonpositive scale");
            picture->change_state().changed_local();calls.clear();
            texture.prepare_draw(9,2,define,matrix,bind);
            require(calls=="MB","picture change incorrectly required GPU redefinition");
            picture->set_redefine(3,[]{});calls.clear();
            bool failed=false;
            try {texture.prepare_draw(9,2,[&](auto&){calls+='D';throw std::runtime_error("upload failure");},matrix,bind);}
            catch(const std::runtime_error&) {failed=true;}
            require(failed && calls=="D" && !picture->texture_handles().must_redefine(9),"failed upload rolled back consumed dirty flag");
            calls.clear();texture.prepare_draw(9,2,define,matrix,bind);
            require(calls=="MB","post-failure matrix change was consumed before upload");
        }
        {
            runtime::ObjectChange root,branch(&root),leaf(&branch),peer(&root);
            leaf.changed();
            require(leaf.value()==1 && branch.value()==1 && root.value()==1 && peer.value()==0,
                    "object change did not follow only its ancestor chain");
            leaf.changed_local();leaf.assign(0xffffffffu);leaf.changed();
            require(leaf.value()==0 && branch.value()==2 && root.value()==2,"local/assigned/wrapped object change differs");
            rejects([&]{root.set_parent(&leaf);});
            require(root.parent()==nullptr,"rejected cycle changed parent link");
            leaf.set_parent(&peer);leaf.changed();
            require(peer.value()==1 && root.value()==3 && branch.value()==2,"reparented change followed old chain");
            runtime::StillTexture texture;texture.change_state().set_parent(&branch);
            auto picture=std::make_shared<runtime::StillPicture>(false);
            picture->change_state().set_parent(&peer);
            texture.set_image(picture,true,[]{},[&]{
                require(texture.change_state().value()==1 && branch.value()==3 && root.value()==4,
                        "attachment observer ran before ancestor propagation");
            });
            picture->set_redefine(3,[&]{
                require(picture->change_state().value()==1 && peer.value()==2 && root.value()==5,
                        "picture redefinition did not propagate along its own parent chain");
            });
            texture.set_quality(2);texture.set_image({},true,[]{},[]{});
            require(texture.change_state().value()==1 && picture->change_state().value()==1 && root.value()==5,
                    "setting change or clearing invented change propagation");
        }
        {
            runtime::StillTexture texture;
            auto first=std::make_shared<runtime::StillPicture>(false);
            first->texture_handles().set_handle(4,7);
            unsigned rebuilt=0,changed=0;
            const auto rebuild=[&]{++rebuilt;};const auto change=[&]{++changed;};
            texture.set_quality(2);texture.set_optimize(0,false);texture.set_compression(2);
            texture.set_image(first,true,rebuild,change);
            require(first->quality()==2 && first->requested_optimization()==1 && first->compression()==3 &&
                    first->color_quality()==1 && first->geometry().effective_optimization==2,
                    "texture attachment did not propagate normalized picture settings");
            require(!first->texture_handles().must_redefine(4),"ordinary settings invented picture invalidation");
            texture.set_last_image_changed(42);texture.set_image(first,false,rebuild,change);
            require(rebuilt==1 && changed==1 && texture.last_image_changed()==42,"same-image assignment caused side effects");
            auto second=std::make_shared<runtime::StillPicture>(false);
            second->apply_loaded_compression(1);
            texture.set_image(second,false,[&]{
                ++rebuilt;require(texture.image()==second && second->quality()==3,"combined rebuild ran after settings transfer");
            },change);
            require(second->quality()==2 && second->compression()==1 && texture.last_image_changed()==-1,
                    "replacement lost old settings or overrode locked compression");
            texture.enable_affect_image_quality(false);texture.set_quality(4);texture.set_optimize(17,true);
            require(texture.quality()==4 && texture.optimize()==17 && second->quality()==2 &&
                    second->geometry().effective_optimization==1,"disabled affect flag still mutated shared picture");
            texture.enable_affect_image_quality(true);
            require(texture.quality()==2 && texture.optimize()==1,"effective getters ignored shared owner");
            texture.set_last_image_changed(55);texture.set_image({},false,rebuild,change);
            require(!texture.image() && texture.quality()==4 && rebuilt==3 && changed==2 && texture.last_image_changed()==55,
                    "image clearing reapplied settings or invalidated change state");
            runtime::StillTexture a,b;
            auto shared=std::make_shared<runtime::StillPicture>(false);
            std::weak_ptr<runtime::StillPicture> lifetime=shared;
            a.set_image(shared,true,rebuild,change);b.set_image(shared,true,rebuild,change);
            shared.reset();a.set_quality(4);
            require(!lifetime.expired() && b.quality()==4,"texture owners copied settings or lost shared picture lifetime");
            a.set_image({},true,rebuild,change);
            require(!lifetime.expired() && b.quality()==4,"detaching one texture destroyed its peer's picture");
            b.set_image({},true,rebuild,change);
            require(lifetime.expired(),"last texture detachment retained unowned picture");
        }
        {
            runtime::ObjectChange api_parent;
            const auto api_picture=runtime::StillPicture::create_api_image(3,5,0x1907);
            require(api_picture->original().recorded_size()==45 && !api_picture->original().contents_known() &&
                    !api_picture->is_db() && api_picture->change_state().value()==4,
                    "API image creation invented pixels/database ownership or lost setter changes");
            api_picture->change_state().set_parent(&api_parent);
            api_picture->set_size(3,5,[&]{
                require(api_picture->change_state().value()==6 && api_parent.value()==2,
                        "PICTURE size setter lost double change propagation");
            });
            api_picture->original().write(std::vector<std::uint8_t>(45,23));
            api_picture->free_pixel_data();
            require(api_picture->original().contents_known(),"API-created image did not retain producer pixels");
            auto& api_handles=api_picture->texture_handles();api_handles.set_handle(1,17);api_handles.set_handle(2,18);
            api_picture->set_redefine(6,[]{}); // Deliberately keep a cube target across API rebuild.
            api_handles.set_handle(1,17);api_handles.set_handle(2,18);
            const auto old_change=api_picture->change_state().value();unsigned notifications=0;
            api_picture->rebuild_from_api([&]{
                ++notifications;
                require(api_handles.must_redefine(1) && api_handles.must_redefine(2) &&
                        api_picture->change_state().value()==old_change+1 && api_picture->target()==0x8513,
                        "API rebuild ordering/invalidation/target differs");
            });
            require(notifications==1 && api_picture->original().contents_known(),"API rebuild lost pixels or observer");
            rejects([&]{api_picture->rebuild_from_api({});});
            require(api_picture->change_state().value()==old_change+1,"rejected API rebuild partially changed owner");
            auto producer=runtime::StillPicture::create_api_image(2,2,0x1908);
            producer->original().write(std::vector<std::uint8_t>(16,29));
            runtime::StillTexture consumer;consumer.set_image(producer,true,[]{},[]{});
            unsigned uploads=0,matrices=0,binds=0;std::uint8_t uploaded=0;
            const auto draw=[&] {
                return consumer.prepare_draw(9,1,
                    [&](runtime::StillPicture& owner) {
                        ++uploads;uploaded=owner.original().pixels()[0];owner.texture_handles().set_handle(9,31);
                    },
                    [&](float,const runtime::PictureGeometry&) {++matrices;},
                    [&](unsigned handle) {require(handle==31,"API producer draw bound wrong texture");++binds;});
            };
            require(draw() && uploads==1 && matrices==1 && uploaded==29,"API-created producer did not reach texture draw");
            producer->original().write(std::vector<std::uint8_t>(16,73));
            producer->rebuild_from_api([]{});
            require(draw() && uploads==2 && matrices==2 && uploaded==73,"API rebuild failed to upload changed producer pixels");
            require(draw() && uploads==2 && matrices==2 && binds==3,"unchanged producer unnecessarily rebuilt");
            runtime::StillPicture picture(false);
            auto& original=picture.original();original.set_size(3,5);original.set_format(0x1907);
            original.write(std::vector<std::uint8_t>(45,71));
            auto& prepared=picture.prepared();prepared.set_size(2,2);prepared.set_format(0x1907);
            prepared.write(std::vector<std::uint8_t>(12,99));
            require(picture.geometry().allocation_size()==runtime::PictureGeometry::Size{4,8} &&
                    &picture.definition_data(3)==&original,"owner lost constructor policy or original source");
            auto& handles=picture.texture_handles();handles.set_handle(10,5);handles.set_handle(20,9);
            picture.rebuild_texture();
            require(!handles.must_redefine(10) && !handles.must_redefine(20),"rebuild incorrectly dirtied texture records");
            unsigned changes=0;
            picture.set_redefine(6,[&]{
                ++changes;require(picture.target()==0x8513 && handles.must_redefine(10) && handles.must_redefine(20),
                                  "picture change callback ran before target/record update");
            });
            picture.set_redefine(3,[&]{++changes;});
            require(changes==2 && picture.target()==0x0de1 && handles.must_redefine(10),"ordinary redefinition target differs");
            picture.select_optimization(true);
            original.set_size(2,4);
            require(picture.geometry().allocation_size()==runtime::PictureGeometry::Size{2,4},"geometry retained stale pixel dimensions");
            picture.set_free_policy(false,false);picture.free_pixel_data();
            require(original.has_data() && prepared.has_data(),"retained picture pixels were freed");
            picture.set_free_policy(false,true);picture.free_pixel_data();
            require(!original.has_data() && !prepared.has_data() && original.width()==2 && original.height()==4 &&
                    original.format()==0x1907 && handles.get_handle(10)==5,
                    "pixel release lost geometry/format/texture handle");
        }
        {
            using runtime::has_opengl_extension;
            constexpr auto name="ARB_texture_non_power_of_two";
            require(has_opengl_extension("GL_ARB_texture_non_power_of_two",name),"single GL extension lost");
            require(has_opengl_extension(" GL_EXT_other  GL_ARB_texture_non_power_of_two GL_EXT_tail ",name),"GL token lookup failed");
            require(!has_opengl_extension("GL_ARB_texture_non_power_of_two_extra",name) &&
                    !has_opengl_extension("GL_XARB_texture_non_power_of_two",name) &&
                    !has_opengl_extension("GL_ARB_TEXTURE_NON_POWER_OF_TWO",name) &&
                    !has_opengl_extension("",name),"GL extension equality became substring/case-insensitive matching");
            auto picture=runtime::PictureGeometry::constructed_picture();picture.original={3,5};
            picture.select_optimization(has_opengl_extension("GL_ARB_texture_non_power_of_two",name),false);
            require(picture.allocation_size()==picture.original,"capability-11 producer/geometry interaction differs");
        }
        {
            using runtime::PictureGeometry;using runtime::picture_high_power;
            auto constructed=PictureGeometry::constructed_picture();
            require(constructed.requested_optimization==1 && constructed.effective_optimization==1 &&
                    !constructed.use_original && constructed.stored_scale==std::array<float,2>{1,1},
                    "PICTURE constructor geometry defaults differ");
            constructed.original={3,5};constructed.rebuild();
            require(constructed.allocation_size()==PictureGeometry::Size{4,8},
                    "ordinary load completion changed optimization selection");
            constructed.select_optimization(true,false);
            require(constructed.requested_optimization==1 && constructed.effective_optimization==2 &&
                    constructed.allocation_size()==constructed.original,
                    "post-attachment capability selection failed");
            for(const auto [input,expected]:std::array<std::pair<int,int>,9>{{{0,2},{1,2},{2,2},{3,4},{5,8},{6,8},{8,8},{9,16},{-9,16}}})
                require(picture_high_power(input)==expected,"picture high-power edge rule differs");
            require(picture_high_power(1<<30)==2 && picture_high_power(std::numeric_limits<int>::min())==4,
                    "picture high-power signed overflow behavior differs");
            PictureGeometry p;p.original={300,150};p.texture={128,64};p.stored_scale={2,-3};
            require(p.allocation_size()==p.texture && p.definition_source(2)==PictureGeometry::Source::texture,
                    "prepared texture source selection differs");
            require(p.scaling()==p.stored_scale && p.center()==std::array<float,2>{0.5f,0.5f},"ordinary stored mapping lost");
            require(p.definition_source(6)==PictureGeometry::Source::original && p.definition_size(6)==p.original,
                    "quality-six original source override lost");
            p.rebuild();require(p.allocation_size()==p.original && p.data_source()==PictureGeometry::Source::original,
                                "rebuild did not select original geometry");
            p.select_optimization(false,false);
            require(p.allocation_size()==PictureGeometry::Size{512,256} && p.definition_size(2)==p.original,
                    "padded allocation and original upload dimensions conflated");
            close(p.center()[0],300.0/1024,"padded center X");close(p.scaling()[1],256.0/150,"padded scale Y");
            p.use_original=false;p.select_optimization(true,false);
            require(p.allocation_size()==p.original && p.definition_source(2)==PictureGeometry::Source::original &&
                    p.data_source()==PictureGeometry::Source::texture,"requested/effective optimization conflated");
            p.select_optimization(true,true);
            require(p.requested_optimization==0 && p.effective_optimization==0 && p.allocation_size()==p.texture,
                    "viewer optimization exception lost precedence");
        }
        {
            using runtime::texture_level_memory;using runtime::texture_memory;
            require(texture_level_memory(8,8,0x1907,0)==16384 && texture_level_memory(8,8,0x1908,0)==32768,
                    "minimum texture accounting or exact-block extra allocation differs");
            require(texture_level_memory(64,64,0x1908,2)==16384 && texture_level_memory(128,128,0x1907,2)==49152 &&
                    texture_level_memory(64,64,0x190a,0)==16384,"texture color-quality/format accounting differs");
            require(texture_level_memory(0,-1,0,0)==16384 && texture_level_memory(65536,65536,0x1908,0)==16384,
                    "unknown format, clamped dimensions or wrapped size lost original accounting");
            runtime::TextureMemory memory{128,128,0x1908,0,3};
            require(texture_memory(memory)==147456,"uncompressed mip levels did not include the clamped 32 level");
            memory={128,8,0x1907,0,4};
            require(texture_memory(memory)==65536,"non-square uncompressed mip accounting differs");
            memory={64,64,0x1908,0,2,1,true};
            std::vector<unsigned> levels;
            const auto query=[&](unsigned level,std::int32_t& value){levels.push_back(level);value=100+level;};
            require(texture_memory(memory,query)==100 && levels==std::vector<unsigned>{0},"compressed base query differs");
            levels.clear();memory.quality=3;
            require(texture_memory(memory,query)==615 && levels==std::vector<unsigned>({0,1,2,3,4,5}),
                    "compressed mip accounting included 1x1 or omitted a level");
            levels.clear();memory.width=4;memory.height=16;
            require(texture_memory(memory,query)==201 && levels==std::vector<unsigned>({0,1}),
                    "compressed short-width mip stop differs");
            levels.clear();memory.width=16;memory.height=4;
            require(texture_memory(memory,query)==201 && levels==std::vector<unsigned>({0,1}),
                    "compressed short-height mip stop differs");
            memory.width=3;levels.clear();
            require(texture_memory(memory,query)==100 && levels==std::vector<unsigned>{0},"compressed width gate differs");
            memory.width=8;memory.height=8;
            require(texture_memory(memory,[](unsigned level,std::int32_t& value){if(!level) value=12;})==36,
                    "compressed query failure did not retain its previous output value");
            for(unsigned gate=0;gate<4;++gate) {
                auto fallback=memory;
                if(gate==0) fallback.compression=0;else if(gate==1) fallback.capability10=false;
                else if(gate==2) fallback.video=true;else fallback.device=true;
                levels.clear();require(texture_memory(fallback,query)==32768 && levels.empty(),
                                       "compression/video/device accounting gate differs");
            }
            rejects([&]{(void)texture_memory(memory);});
        }
        {
            using Manager=runtime::TextureManagerSlots;
            Manager manager;runtime::PictureTextureHandles picture(false),peer(false);
            std::vector<std::uint32_t> deleted;
            const auto destroy=[&](auto handle){deleted.push_back(handle);};
            manager.delete_pending({});
            const auto first=manager.define(picture,10,[&](auto handle) {
                require(picture.get_handle(10)==handle && !picture.must_redefine(10),
                        "manager assigned picture handle after upload");return 100u;
            },destroy);
            require(first==1 && manager.used_bytes()==100 && manager.allocated_bytes()==100,"initial manager accounting differs");
            const auto second=manager.define(picture,10,[](auto){return 200u;},destroy);
            require(second==2 && deleted.empty() && manager.entry(first).state==Manager::State::retired &&
                    manager.used_bytes()==200 && manager.allocated_bytes()==300 && manager.deletion_pending(),
                    "replacement reused/deleted old texture immediately");
            const auto reused=manager.define(peer,20,[](auto){return 50u;},destroy);
            require(reused==1 && deleted==std::vector<std::uint32_t>{1} && manager.slot_count()==2 &&
                    manager.used_bytes()==250 && manager.allocated_bytes()==250 && !manager.deletion_pending(),
                    "later definition did not drain and reuse first free slot");
            manager.remove(second);manager.remove(reused);
            require(manager.used_bytes()==0 && manager.allocated_bytes()==250 && deleted.size()==1,
                    "remove performed physical deletion or changed allocated bytes");
            manager.delete_pending(destroy);
            require(deleted==std::vector<std::uint32_t>({1,1,2}) && manager.allocated_bytes()==0 &&
                    manager.slot_count()==2 && manager.entry(1).context==20 && manager.entry(1).bytes==50 &&
                    manager.entry(1).allocation_accounted,"deletion sweep order, compaction or retained fields differ");
            manager.delete_pending(destroy);require(deleted.size()==3,"no-pending sweep deleted again");
            rejects([&]{manager.remove(0);});rejects([&]{manager.remove(99);});
            // The original subtraction is not idempotent, even after retirement.
            Manager duplicate;runtime::PictureTextureHandles duplicate_picture(false);
            const auto h=duplicate.define(duplicate_picture,1,[](auto){return 7u;},destroy);
            duplicate.remove(h);duplicate.remove(h);
            require(duplicate.used_bytes()==0u-7u && duplicate.allocated_bytes()==7,
                    "repeated retirement was silently made idempotent");
            duplicate.delete_pending(destroy);require(duplicate.allocated_bytes()==0,"retired record was deleted twice");
        }
        {
            runtime::PictureTextureHandles local(false);
            require(local.get_handle(11)==0 && local.must_redefine(11) && local.must_redefine(11) &&
                    local.record_count()==0,"missing texture record was created/consumed by query");
            local.mark_all_for_redefinition();
            require(local.record_count()==0,"Set_Redefine invented a handle record");
            local.set_handle(11,41);local.set_handle(22,42);
            require(local.record_count()==2 && local.get_handle(11)==41 && local.get_handle(22)==42 &&
                    local.get_handle(33)==0 && !local.must_redefine(11) && !local.must_redefine(22),
                    "context-keyed texture handle installation differs");
            local.mark_all_for_redefinition();
            require(local.must_redefine(11) && !local.must_redefine(11) && local.must_redefine(22) &&
                    !local.must_redefine(22),"dirty query was not consuming and independent per context");
            // No intervening set_handle: a failed definition attempt must not
            // leave the existing record dirty or destroy its previous handle.
            require(local.get_handle(11)==41 && !local.must_redefine(11),
                    "definition failure was silently turned into a transactional retry");
            local.mark_all_for_redefinition();local.set_handle(11,43);
            require(local.record_count()==2 && local.get_handle(11)==43 && !local.must_redefine(11) &&
                    local.must_redefine(22),"handle replacement appended or cleared a peer's dirty flag");
            local.set_handle(11,0);
            require(local.get_handle(11)==0 && !local.must_redefine(11) && local.record_count()==2,
                    "zero handle was confused with an absent record");
            local.set_handle(0xffffffffu,0xffffffffu);
            require(local.get_handle(0xffffffffu)==0xffffffffu && !local.must_redefine(0xffffffffu),
                    "opaque context or handle bits were rejected");
            auto copied=local;copied.mark_all_for_redefinition();
            require(!local.must_redefine(22) && copied.must_redefine(22),"handle registry copy aliases dirty state");
            runtime::PictureTextureHandles first_record(true);
            require(first_record.must_redefine(7) && first_record.must_redefine(8) &&
                    first_record.record_count()==0,"capability-0 missing query differs");
            first_record.set_handle(7,91);
            require(first_record.get_handle(8)==91 && !first_record.must_redefine(8),
                    "capability-0 lookup incorrectly required matching context");
            first_record.mark_all_for_redefinition();
            require(first_record.must_redefine(8) && !first_record.must_redefine(7),
                    "capability-0 dirty flag was not shared across lookups");
            first_record.mark_all_for_redefinition();first_record.set_handle(99,92);
            require(first_record.record_count()==1 && first_record.get_handle(7)==92 &&
                    !first_record.must_redefine(7),"capability-0 assignment appended instead of replacing first record");
            first_record.set_handle(0,0);
            require(first_record.record_count()==1 && first_record.get_handle(99)==0 &&
                    !first_record.must_redefine(99),"capability-0 zero handle lost record presence");
        }
        {
            scene::Scene source;source.containers.resize(3);source.roots={0,2};
            source.containers[0].children={1};source.containers[1].parent=0;
            runtime::Instance instance(source);
            require(instance.scene_change_counter()==0,"new runtime change baseline differs");
            instance.command_position(1,{4,5,6});
            require(instance.pose()[1].position->x==4 && instance.scene_change_counter()==1 &&
                    instance.position_change_counter(1)==1 && instance.position_change_counter(0)==0 &&
                    instance.container_change_counter(0)==1 && instance.container_change_counter(1)==1 &&
                    instance.container_change_counter(2)==0,"position command propagation/ownership differs");
            instance.command_position(1,{4,5,6});
            require(instance.scene_change_counter()==2,"identical position SET did not mark changed");
            instance.seek(1);
            require(instance.pose()[1].position->x==4 && instance.scene_change_counter()==2,
                    "diagnostic seek lost the command value or invented a change event");
            instance.set_override(1,1,{9,8,7});
            require(instance.scene_change_counter()==2,"raw diagnostic write marked the scene changed");
            rejects([&]{instance.command_position(1,{1,2,3});});
            instance.clear_override(1,1);
            require(instance.pose()[1].position->x==4 && instance.scene_change_counter()==2,
                    "override clearing changed command state/counters");
            auto copied=instance;copied.command_position(2,{7,8,9});
            require(copied.scene_change_counter()==3 && instance.scene_change_counter()==2 &&
                    instance.container_change_counter(2)==0,"copied change state shared ownership");
            rejects([&]{instance.command_position(9,{1,2,3});});
            rejects([&]{instance.command_position(1,{std::numeric_limits<float>::infinity(),0,0});});
            require(instance.scene_change_counter()==2,"rejected command changed the counter");
            source.containers[0].parent=1;
            runtime::Instance cycle(source);
            rejects([&]{cycle.command_position(1,{1,2,3});});
            require(!cycle.pose()[1].position && cycle.scene_change_counter()==0,
                    "invalid ownership partially committed position command");
            source.containers[0].parent.reset();
            scene::Channel position;position.property=1;
            position.keys={key(0,0),key(1,10)};
            source.containers[1].channels={position};
            runtime::Instance animated(source);
            animated.command_position(1,{99,0,0});animated.seek(1);
            require(animated.pose()[1].position->x==10 && animated.scene_change_counter()==1 &&
                    animated.position_change_counter(1)==1,
                    "position command became a sticky override or animation invented change events");
        }
        {
            // AN_STAGE::Update 45CD90 bumps the scene's change counter once per field while any director's
            // AN_DIRECTOR::Update 439100 returns true (it returns 0 only for a director inactive on entry; a pause, a
            // skipped retrace and the stopping tick all return 1). ON_CHANGE dynamic images compare that counter
            // (RENDER_TEXTURE::redrawTextuers 63CA60), so a map capture taken while a label design was still fading
            // in used to stay stale for the whole product (the Azul NowMetroMap orphan label shadow, program-host).
            scene::Scene source;source.stage_count=1;source.containers.resize(2);source.roots={0};
            source.containers[0].director_name="Default";source.containers[0].children={1};source.containers[1].parent=0;
            source.containers[1].director_name="Default";
            scene::Channel position;position.property=1;position.keys={key(0,0),key(4,10)};
            source.containers[1].channels={position};
            source.timelines={{"Default",0,4,false,false,{{1,3,2,5.0f,"Hold"}}}}; // a 5 s pause at t=1
            runtime::Instance instance(source);instance.seek_stage(0);
            instance.configure_playback(0.25);
            const auto baseline=instance.scene_change_counter();
            instance.tick(2);
            require(instance.scene_change_counter()==baseline,"an idle director marked the scene changed");
            instance.start_director(0,0);
            const auto started=instance.scene_change_counter();
            instance.tick(2);
            require(instance.scene_change_counter()==started+1,"an active director did not mark the scene changed (AN_STAGE::Update)");
            instance.tick(4);
            require(instance.scene_change_counter()==started+2,"the tick reaching the pause did not mark the scene changed");
            instance.tick(8);
            require(instance.playback(0).active() && instance.scene_change_counter()==started+3,
                    "a director held in a pause (Update still returns 1) stopped marking the scene changed");
            // The change counter is what an ON_CHANGE image compares: it re-captures after every active tick.
            scene::DynamicImage picture;scene::SubsceneImage viewer;viewer.update_mode=1;
            runtime::DynamicImageResource on_change(0,picture,viewer);
            require(on_change.begin_update(instance.scene_change_counter()),"ON_CHANGE first capture refused");
            require(!on_change.begin_update(instance.scene_change_counter()),"ON_CHANGE recaptured an unchanged scene");
            instance.tick(9);
            require(on_change.begin_update(instance.scene_change_counter()),"ON_CHANGE image did not recapture while the stage animates");
            instance.stop_director(0);
            const auto stopped=instance.scene_change_counter();
            instance.tick(10);
            require(!instance.playback(0).active() && instance.scene_change_counter()==stopped,
                    "a stopped director kept marking the scene changed");
            instance.seek(1);
            require(instance.scene_change_counter()==stopped,"diagnostic seek marked the scene changed");
            instance.set_stage_changed(); // AN_STAGE::Show/Start/Continue/Stop_animation 45CF40..45D170
            require(instance.scene_change_counter()==stopped+1,"stage-level command did not mark the scene changed");
        }
        {
            scene::Scene source;source.containers.resize(3);source.roots={0,2};
            source.containers[0].children={1};source.containers[1].parent=0;
            for(std::uint8_t property=1;property<=4;++property) {
                runtime::Instance instance(source);
                const scene::Vec3 value{725,-2,0};
                instance.command_transform_vector(1,property,value);
                instance.command_transform_vector(1,property,value);
                instance.seek(2);
                const auto& pose=instance.pose()[1];
                const auto selected=property==1?pose.position:property==2?pose.rotation:property==3?pose.scaling:pose.center;
                require(selected && selected->x==725 && selected->y==-2 && selected->z==0,
                        "vector SET clamped/wrapped coordinates or lost them on seek");
                require(instance.scene_change_counter()==2 && instance.container_change_counter(0)==2 &&
                        instance.container_change_counter(1)==2 && instance.container_change_counter(2)==0 &&
                        instance.transform_change_counter(1)==2 && instance.transform_change_counter(0)==0,
                        "transform SET propagation traversed the wrong owner chain");
                for(std::uint8_t other=1;other<=4;++other)
                    require(instance.transform_vector_change_counter(1,other)==(other==property?2:0),
                            "transform command changed a sibling property's counter");
                instance.set_override(1,property,{0,0,0});
                rejects([&]{instance.command_transform_vector(1,property,value);});
                require(instance.scene_change_counter()==2,"rejected vector command changed scene state");
            }
            runtime::Instance combined(source);
            for(std::uint8_t property=1;property<=4;++property)
                combined.command_transform_vector(1,property,{1,2,3});
            require(combined.transform_change_counter(1)==4 && combined.scene_change_counter()==4,
                    "different vector objects failed to accumulate at their shared transformation");
            rejects([&]{combined.command_transform_vector(1,0,{1,2,3});});
            rejects([&]{combined.command_transform_vector(1,5,{1,2,3});});
            rejects([&]{(void)combined.transform_vector_change_counter(1,5);});
        }
        {
            scene::Channel c;scene::Keyframe a,b;a.time=0;a.value={1};b.time=1;b.value={30};c.keys={a,b};
            runtime::IntegerTrack plain(c);
            require(plain.sample(-1)==1 && plain.sample(0)==1 && plain.sample(0.5)==16 && plain.sample(1)==30,
                    "integer track endpoints/rounding differ");
            require(plain.sample((0.499999995)/29)==2 && plain.sample((0.49999998)/29)==1,
                    "original integer half threshold lost");
            c.loop=true;c.loop_count=2;runtime::IntegerTrack loop(c);
            require(loop.sample(1)==1 && loop.sample(1.5)==16 && loop.sample(2)==1 && loop.sample(2.1)==30,
                    "integer loop boundary/count differs");
            c.swing=true;runtime::IntegerTrack swing(c);
            require(swing.sample(1)==30 && swing.sample(1.5)==16 && swing.sample(2)==1,"integer swing differs");
            c.loop=c.swing=false;c.keys[0].value={-3.9f};c.keys[1].value={-1.9f};
            require(runtime::IntegerTrack(c).sample(0.25)==-2,"integer load truncation or negative interpolation differs");
            c.keys[0].shape.right_angle=2;c.keys[1].shape.left_angle=-2;
            require(runtime::IntegerTrack(c).sample(0.25)==-2,"integer lane incorrectly used Bezier handles");
            c.keys.resize(1);require(!runtime::IntegerTrack(c).sample(0),"single integer key executed");
            rejects([&]{(void)plain.sample(std::numeric_limits<double>::quiet_NaN());});
            c.keys[0].value={std::numeric_limits<float>::infinity()};
            rejects([&]{runtime::IntegerTrack invalid(c);});
        }
        {
            scene::Scene source;source.stage_count=1;source.timelines={{"A",2,1},{"B",4,1}};
            source.containers.resize(2);source.containers[0].director_name="A";source.containers[1].director_name="B";
            scene::Channel c;scene::Keyframe a,b;a.time=0;a.value={1};b.time=1;b.value={30};c.keys={a,b};
            scene::FunctionPlugin plugin;plugin.name="Temo";plugin.container=0;
            plugin.parameters={{"show_tile",2,std::uint32_t(19)},{"mode",5,std::uint32_t(0)},{"text",8,std::string("test")}};
            plugin.parameter_channels.push_back({"show_tile",8,c});source.function_plugins.push_back(plugin);
            plugin.container=1;source.function_plugins.push_back(plugin);
            plugin.container.reset();source.function_plugins.push_back(plugin);
            runtime::Instance instance(source),independent(source);
            require(instance.function_integer(0,"show_tile")==19 && instance.function_integer(0,"mode")==0,
                    "function parameter initial state differs");
            require(!instance.function_integer(0,"text") && !instance.function_integer(0,"absent"),"noninteger parameter coerced");
            instance.seek_stage(2.5);
            require(instance.function_integer(0,"show_tile")==16 && instance.function_integer(1,"show_tile")==1 &&
                    instance.function_integer(2,"show_tile")==19,"function director offset or unbound behavior differs");
            require(independent.function_integer(0,"show_tile")==19 &&
                    std::get<std::uint32_t>(instance.source().function_plugins[0].parameters[0].value)==19,
                    "function animation mutated source or another instance");
            auto copy=instance;copy.set_function_integer(0,"show_tile",7);
            require(instance.function_integer(0,"show_tile")==16 && copy.function_integer(0,"show_tile")==7,"function copy shares mutable state");
            copy.seek(0.5);require(copy.function_integer(2,"show_tile")==16,"direct function seek incorrectly requires director");
            {   // one plugin's animated value at a stage time (the offline renderer's per field value), nothing else touched
                runtime::Instance fields(source);
                fields.seek_stage(2.5);
                fields.sample_function_plugin(0,2.5+0.5);   // director A starts at 2: local 1.0 = the last key
                require(fields.function_integer(0,"show_tile")==30,"sample_function_plugin does not follow the plugin's director");
                require(fields.function_integer(1,"show_tile")==1,"sample_function_plugin changed another plugin");
                fields.sample_function_plugin(0,2.0);
                require(fields.function_integer(0,"show_tile")==1,"sample_function_plugin before the first key");
                fields.sample_function_plugin(2,3.0);        // a scene-owned plugin has no director: untouched
                require(fields.function_integer(2,"show_tile")==19,"sample_function_plugin animated an unbound plugin");
                rejects([&]{fields.sample_function_plugin(9,0);});
            }
            instance.configure_playback(0.04);instance.show_director(0,2.75);
            require(instance.function_integer(0,"show_tile")==23 && instance.function_integer(1,"show_tile")==1,
                    "director show changed wrong plugin instance");
            instance.start_director(0,0);instance.tick(70);
            require(instance.function_integer(0,"show_tile")==24,"plugin-only director playback did not include animation bounds");
            instance.seek_stage(4.5);
            require(instance.function_integer(1,"show_tile")==16 && instance.function_integer(0,"show_tile")==30,
                    "function seek did not restore deterministic sampled state");
            rejects([&]{instance.set_function_integer(0,"text",3);});
            rejects([&]{(void)instance.function_integer(99,"show_tile");});
            {
                // Replacing a container's picture replays the animation that
                // drives it: the scenes' sprite flipbooks are one-shot director
                // runs, and an item change writes a new picture into the slot
                // (UpNext strip icons). The other director must not move.
                instance.configure_playback(0.04);   // STAGE SEEK invalidates the clock
                instance.show_director(0,3.0);
                const auto sprite_end=instance.function_integer(0,"show_tile").value();
                const auto other=instance.function_integer(1,"show_tile").value();
                require(sprite_end>1,"sprite lane end state differs");
                instance.set_texture_image(0,"IMAGE*domestic/icons/temo/regionalradar");
                require(instance.function_integer(0,"show_tile")==1,
                        "picture write did not replay the container's sprite animation");
                require(instance.function_integer(1,"show_tile")==other,
                        "picture write moved another director's lane");
                // The replay continues on the engine's retrace counter (the last tick saw 70): the next field (71) is one
                // step of 0.04 s, not the distance between the counter and the instance's own tick count.
                instance.tick(71);
                const auto replayed=instance.function_integer(0,"show_tile").value();
                require(replayed>1 && replayed<=4,
                        ("replayed sprite animation did not advance by one field: "+std::to_string(replayed)).c_str());
                instance.set_texture_image(0,"IMAGE*domestic/icons/temo/regionalradar");
                require(instance.function_integer(0,"show_tile").value()>1,
                        "unchanged picture restarted the sprite animation");
            }
        }
        {
            // Viz command SET of a float plugin parameter (e.g. i2 WPosition longitude).
            scene::Scene source;source.containers.resize(1);
            scene::FunctionPlugin plugin;plugin.name="WPosition";plugin.container=0;
            plugin.parameters={{"longitude",1,-84.338f},{"Tangent",4,true}};
            source.function_plugins.push_back(plugin);
            runtime::Instance instance(source),other(source);
            require(instance.function_float(0,"longitude")==-84.338f,"authored float parameter differs");
            instance.set_function_float(0,"longitude",-105.68f);
            require(instance.function_float(0,"longitude")==-105.68f && other.function_float(0,"longitude")==-84.338f,
                    "float SET not stored per instance");
            rejects([&]{instance.set_function_float(0,"Tangent",1.0f);});
            rejects([&]{instance.set_function_float(0,"absent",1.0f);});
        }
        {
            scene::Scene source;source.stage_count=1;source.timelines={{"A",2,1},{"B",4,1}};
            source.containers.resize(2);source.containers[0].director_name="A";source.containers[1].director_name="B";
            scene::Channel c;c.keys={key(0,-25.5f),key(1,125.5f)};
            for(auto& k:c.keys) k.value.resize(1);
            scene::FunctionPlugin plugin;plugin.name="float-fixture";plugin.container=0;
            plugin.parameters={{"progress",1,7.25f},{"integer",2,std::uint32_t(1)}};
            plugin.parameter_channels.push_back({"progress",3,c});source.function_plugins.push_back(plugin);
            plugin.container=1;source.function_plugins.push_back(plugin);
            plugin.container.reset();source.function_plugins.push_back(plugin);
            runtime::Instance instance(source),independent(source);
            require(!instance.function_float(0,"integer") && !instance.function_float(0,"absent"),"float getter coerced parameter");
            rejects([&]{(void)instance.function_float(3,"progress");});
            instance.seek_stage(2.5);
            close(*instance.function_float(0,"progress"),*runtime::FloatTrack(c).sample(0.5),"float director offset");
            close(*instance.function_float(1,"progress"),-25.5,"float pre-start state");
            close(*instance.function_float(2,"progress"),7.25,"unbound float stage changed");
            close(*independent.function_float(0,"progress"),7.25,"float instance state leaked");
            close(std::get<float>(instance.source().function_plugins[0].parameters[0].value),7.25,"float source mutated");
            auto copy=instance;copy.seek(1);
            close(*copy.function_float(2,"progress"),125.5,"direct float seek or units differ");
            instance.configure_playback(0.04);instance.show_director(0,3);
            close(*instance.function_float(0,"progress"),125.5,"float director show");
            close(*instance.function_float(1,"progress"),-25.5,"float show changed other director");
            instance.start_director(0,0);instance.tick(70);
            close(*instance.function_float(0,"progress"),*runtime::FloatTrack(c).sample(0.8),"float-only playback bounds");
            instance.seek_stage(2);
            close(*instance.function_float(0,"progress"),-25.5,"float backward seek");
        }
        {
            scene::DynamicImage picture;picture.type=2;
            {
                using Data=runtime::PictureData;
                Data data;data.set_format(0x1907);data.set_size(2,2);
                require(data.has_data() && data.recorded_size()==12 && !data.contents_known(),
                        "new PICTURE_DATA invented initialized pixels");
                bool rejected=false;
                try {(void)data.pixels();}catch(const std::runtime_error&) {rejected=true;}
                require(rejected,"unknown original pixels exposed");
                const std::vector<std::uint8_t> bytes{1,2,3,4,5,6,7,8,9,10,11,12};
                data.write(bytes);
                auto copied=data;copied.release_data();
                require(data.contents_known() && !copied.has_data(),"picture-data copy aliased ownership");
                data.set_size(1,2);
                require(data.recorded_size()==6 && data.contents_known() && data.pixels()[5]==6,
                        "picture shrink discarded pointer/pixels or retained old recorded size");
                data.set_size(2,2);
                require(data.recorded_size()==12 && !data.contents_known(),
                        "growth after shrink used allocation capacity instead of recorded size");
                data.write(bytes);data.clear();
                require(data.has_data() && data.recorded_size()==0 && data.width()==0 && data.format()==0,
                        "PICTURE_DATA Clear incorrectly freed its pointer");
                data.release_data();require(!data.has_data(),"set_data null failed to release storage");
                data.set_no_image_data(true);data.set_format(0x1908);data.set_size(2,2);
                require(data.storage()==Data::Storage::shared_no_image_data && data.recorded_size()==16 &&
                        !data.contents_known(),"no-image-data was treated as owned or null storage");
                data.set_no_image_data(false);data.set_size(2,2);
                require(data.storage()==Data::Storage::shared_no_image_data,
                        "changing no-image-data flag reallocated on equal size");
                data.set_size(3,2);require(data.storage()==Data::Storage::owned,"growth did not honor changed ownership flag");
                require(Data::pixel_size(0x80e1)==1 && Data::pixel_size(0x80e0)==3 &&
                        Data::pixel_size(0x190a)==2 && Data::pixel_size(0)==0,
                        "PICTURE_DATA format-size dispatch differs from 5BCB40");
                rejected=false;
                try {data.set_size(0xffffffffu,0xffffffffu);}catch(const std::runtime_error&) {rejected=true;}
                require(rejected,"oversized picture allocation wrapped");
                for(bool force:{false,true}) {
                    auto grab_picture=picture;grab_picture.format=0x1907;
                    grab_picture.force_free_image_data_after_define=force;
                    scene::SubsceneImage grab;grab.update_mode=4;
                    runtime::DynamicImageResource resource(0,grab_picture,grab);
                    resource.prepare_original_image(2,2);resource.write_original_pixels(bytes);
                    resource.free_pixel_data();resource.prepare_original_image(2,2);
                    require(resource.original_image().has_data()==!force,
                            "GRAB free policy or repeated size preparation recreated released CPU storage");
                }
            }
            {
                runtime::DynamicImageScheduler scheduler;
                std::vector<runtime::DynamicImageResource> images;
                require(!scheduler.request_next_auto(images),"empty AUTO registration selected an image");
                for(unsigned mode:{0u,2u,0u,3u,4u,1u,99u,0u}) {
                    scene::SubsceneImage viewer;viewer.update_mode=mode;
                    images.emplace_back(images.size(),picture,viewer);
                }
                require(scheduler.request_next_auto(images)==0 && images[0].needs_render() &&
                        images[0].last_scene_change()==-999 && images[0].last_update()==-999,
                        "AUTO prepass did not request/invalidate the first resource");
                require(images[0].begin_update(12),"AUTO selection did not reach the existing update gate");
                require(scheduler.request_next_auto(images)==2 && scheduler.request_next_auto(images)==7 &&
                        scheduler.request_next_auto(images)==0,"AUTO request rotation/order/wrap differs");
                images[2].set_visible(false);
                require(scheduler.request_next_auto(images)==7,"AUTO selected an invisible resource");
                scheduler.reset_visibility(images);
                for(const auto& image:images) require(!image.visible(),"post-pass visibility was retained");
                require(!scheduler.request_next_auto(images) && images[7].needs_render(),
                        "empty visible set selected AUTO or consumed its pending request");
                require(images[1].begin_update(12),"visibility reset stopped ALWAYS mode");
                images[0].set_visible(true);images[2].set_visible(true);images[7].set_visible(true);
                require(scheduler.request_next_auto(images)==0,"AUTO cursor changed on a candidate-less pass");
                scheduler.registration_changed();
                require(scheduler.request_next_auto(images)==0,"registration did not reset AUTO cursor");
                images[0].set_visible(false);images[2].set_visible(false);
                require(scheduler.request_next_auto(images)==7 && scheduler.request_next_auto(images)==7,
                        "single visible AUTO resource failed to repeat across wraps");
                auto non_dynamic=picture;non_dynamic.type=1;
                images.emplace_back(8,non_dynamic,scene::SubsceneImage{});
                scheduler.registration_changed();scheduler.reset_visibility(images);
                require(images.back().visible() && !scheduler.request_next_auto(images),
                        "non-type-2 resource participated in scheduler/reset");
                images[0].set_visible(true);
                require(scheduler.request_next_auto(images)==0 && !scheduler.request_next_auto(images),
                        "non-type-2 tail failed to suppress the original wrap branch");
                scheduler.registration_changed();
                require(scheduler.request_next_auto(images)==0,"registration reset did not restart after tail bypass");
            }
            for(unsigned mode:{0u,1u,2u,3u,4u,99u}) {
                scene::SubsceneImage viewer;viewer.update_mode=mode;
                runtime::DynamicImageResource resource(7,picture,viewer);
                auto forced=resource;forced.set_visible(false);
                forced.force_redraw_dynamic();
                require(forced.needs_render() && !forced.visible() && forced.last_scene_change()==-2 &&
                        forced.last_update()==0,"force dynamic redraw reused explicit-request side effects");
                require(forced.begin_update(10)==(mode==2),"forced redraw bypassed raw visibility gate");
                forced.set_visible(true);require(forced.begin_update(10),"forced redraw did not reach ordinary update gate");
                forced.set_need_render(true);forced.set_need_render(false);
                forced.set_visible(false);forced.force_redraw_dynamic();
                require(forced.last_update()==-999 && forced.last_scene_change()==-2 && !forced.visible(),
                        "forced redraw changed an existing last-update counter or visibility");
                forced.set_visible(true);require(forced.begin_update(10),"forced redraw failed to invalidate unchanged scene");
                auto commanded=resource;commanded.set_visible(false);
                const bool accepts_command=mode==3 || mode==4;
                require(commanded.command_render()==accepts_command && commanded.needs_render()==accepts_command &&
                        commanded.visible()==accepts_command && commanded.last_scene_change()==(accepts_command?-999:-1) &&
                        commanded.last_update()==(accepts_command?-999:0),
                        "resource RENDER command gate or invalidation differs");
                commanded.set_need_render(true);commanded.set_visible(false);
                require(commanded.command_render()==accepts_command && commanded.needs_render() &&
                        commanded.visible()==accepts_command && commanded.last_update()==-999 &&
                        commanded.last_scene_change()==(accepts_command?-999:-1),
                        "ignored RENDER lost its entry invalidation or changed unrelated request/visibility state");
                if(mode==1 || mode==99) {
                    auto previously_drawn=resource;
                    require(previously_drawn.begin_update(10) && previously_drawn.last_scene_change()==10,
                            "command invalidation fixture did not record a scene counter");
                    require(!previously_drawn.command_render() && previously_drawn.last_scene_change()==-1 &&
                            previously_drawn.begin_update(10),
                            "ignored RENDER failed to invalidate a previously cached scene counter");
                }
                const bool requested=mode==0 || mode==3 || mode==4;
                require(resource.owner()==7 && resource.visible() && !resource.needs_render() &&
                        resource.last_scene_change()==-1 && resource.last_update()==0,"loaded dynamic state defaults differ");
                require(resource.begin_update(10)==!requested,"dynamic initial update gate differs");
                require(resource.begin_update(10)==(mode==2),"unchanged scene updated in non-ALWAYS mode");
                resource.set_visible(false);
                require(resource.begin_update(11)==(mode==2),"invisible dynamic update gate differs");
                resource.set_need_render(true);
                require(resource.visible() && resource.needs_render() && resource.last_scene_change()==-999 &&
                        resource.last_update()==-999,"render request did not invalidate counters/visibility");
                resource.set_visible(false);
                require(resource.begin_update(12)==(mode==2),"pending request bypassed invisible gate");
                require(resource.needs_render(),"invisible request was consumed");
                resource.set_visible(true);
                require(resource.begin_update(12),"visible requested update rejected");
                require(resource.needs_render()==!requested,"request consumption differs by update mode");
                require(resource.begin_update(12)==(mode==2),"same scene update repeated");
                resource.set_need_render(true);
                require(!resource.begin_update(std::nullopt),"missing scene updated");
                require(resource.needs_render()==!requested,"missing scene changed gate consumption order");
                resource.set_need_render(false);
                require(resource.visible() && resource.last_scene_change()==-999 &&
                        resource.last_update()==-999,"clearing request reset unrelated state");
            }
            peak::TagTree tags;tags.nodes.emplace_back();
            const auto add=[&](std::size_t parent,unsigned subtype,unsigned value,bool payload=true) {
                const auto index=tags.nodes.size();
                std::vector<std::uint8_t> bytes;
                if(payload) for(unsigned shift=0;shift<32;shift+=8) bytes.push_back(std::uint8_t(value>>shift));
                tags.nodes.push_back({7,std::uint8_t(subtype),parent,{},bytes});
                tags.nodes[parent].children.push_back(index);return index;
            };
            const auto root=add(0,0,0,false);
            add(root,0x12,2);add(root,0x15,0x1907);add(root,0x16,9);add(root,0x17,9);
            const auto dynamic=add(root,0x48,0,false);add(dynamic,0x4f,3);
            scene::Scene source;source.containers.resize(3);
            source.containers[0].embedded_image=tags;source.containers[0].texture_load_order=20;
            source.containers[2].embedded_image=tags;source.containers[2].texture_load_order=10;
            runtime::Instance first(source),second(source);
            require(first.dynamic_images().size()==2 && first.dynamic_images()[0].owner()==2 &&
                    first.dynamic_images()[1].owner()==0,"dynamic registration did not follow texture load order");
            first.dynamic_image(0).set_need_render(true);
            first.seek_stage(1);
            require(first.dynamic_image(0).needs_render() && !first.dynamic_image(2).needs_render() &&
                    !second.dynamic_image(0).needs_render(),"dynamic state did not survive seek or leaked across resources");
            auto copy=first;require(copy.dynamic_image(0).begin_update(8),"copied dynamic request missing");
            require(first.dynamic_image(0).needs_render(),"instance copy aliased dynamic scheduling state");
            require(first.dynamic_image(0).picture().width_mode==9 && first.dynamic_image(0).viewer().update_mode==3,
                    "dynamic resource metadata lost");
            rejects([&]{(void)first.dynamic_image(1);});rejects([&]{(void)first.dynamic_image(3);});
        }
        {
            using namespace runtime::detail;
            require(projected_point({0,0,0},{10,0,0},{5,0,0})==FloatPoint{5,0,0},"projection collinear zero gate differs");
            const auto mirrored=reflected_point({100,0,0},{0,0,0},{100,100,0});
            require(mirrored==FloatPoint{100,-100,0},"endpoint second-neighbor reflection differs");
            const auto endpoint=tangent_frame({0,0,0},mirrored,{100,0,0},true,false,true);
            close(endpoint.direction[0],std::cos(std::numbers::pi/8),"reflected endpoint x direction");
            close(endpoint.direction[1],-std::sin(std::numbers::pi/8),"reflected endpoint y direction");
            const auto interior=tangent_frame({100,0,0},{0,0,0},{100,100,0},false,false,false);
            close(interior.direction[0],std::sqrt(0.5),"interior direction x");
            close(interior.direction[1],std::sqrt(0.5),"interior direction y");
            const auto reversal=tangent_frame({0,0,0},{100,0,0},{100,0,0},false,false,false);
            require(reversal.direction==FloatPoint{-1,0,0},"degenerate tangent used replacement axis too early");
            const auto first=tangent_frame({0,0,0},{0,0,0},{10,0,0},true,false,false);
            const auto last=tangent_frame({10,0,0},{0,0,0},{10,0,0},false,true,false);
            require(first.direction==FloatPoint{1,0,0} && last.direction==FloatPoint{1,0,0},"two-point endpoint orientation differs");
            require(first.left_length==0 && last.right_length==0,"missing neighbor was extrapolated");
            const auto rotated=rotate_tangent({1,0,0},float(std::numbers::pi/2),{0,0,10});
            close(rotated[0],0,"radian tangent rotation x");close(rotated[1],1,"radian tangent rotation y");
            scene::Channel bend;bend.property=1;bend.keys={key(0,0),key(1,100),key(2,100,100)};
            const auto sample=*runtime::PositionTrack(bend).sample(0.1);
            require(sample[0]>0 && sample[1]<0,"reflected open endpoint was not applied to path");
        }
        {
            scene::Channel negative;negative.property=1;
            negative.keys={key(-2,0),key(-1,10)};
            for(auto& k:negative.keys) k.shape.left_mode=k.shape.right_mode=1;
            runtime::PositionTrack track(negative);
            close((*track.sample(-1.5))[0],5,"negative authored time was clamped to zero");
            close((*track.sample(-3))[0],0,"negative pre-roll did not hold first position");
            close((*track.sample(0))[0],10,"negative track post-roll did not hold last position");
            negative.keys={key(0,0),key(1,1)};
            for(auto& k:negative.keys) k.shape.left_mode=k.shape.right_mode=1;
            require((*runtime::PositionTrack(negative).sample(0.1))[0]==double(0.1f),
                    "position sample failed float speed/spatial rounding");
            negative.keys={key(0,7),key(1,7),key(2,7)};
            runtime::PositionTrack stationary(negative);
            for(double t:{-1.0,0.5,1.5,3.0}) close((*stationary.sample(t))[0],7,"stationary track must write last key");
            scene::Scene source;source.containers.resize(1);
            source.containers[0].transform.position=scene::Vec3{99,0,0};
            source.containers[0].channels={negative};
            runtime::Instance instance(source);instance.seek(0.5);
            close(instance.pose()[0].position->x,7,"stationary track left loaded pose unchanged");
            negative.keys.resize(1);source.containers[0].channels={negative};
            runtime::Instance single(source);single.seek(0.5);
            close(single.pose()[0].position->x,99,"single key overwrote loaded pose");
        }
        {
            scene::Channel timing;timing.property=1;
            timing.keys={key(0,0),key(0.25f,9),key(1,10)};
            for(auto& k:timing.keys) k.shape.left_mode=k.shape.right_mode=1;
            close((*runtime::PositionTrack(timing).sample(0.25))[0],2.5,"unlocked interior time was retained");
            timing.keys[1].time_locked=1;
            close((*runtime::PositionTrack(timing).sample(0.25))[0],9,"locked interior time was retimed");
            timing.keys[1].time_locked=0;timing.keys[1].speed_enabled=1;
            close((*runtime::PositionTrack(timing).sample(0.25))[0],9,"interior speed key omitted");
            timing.keys={key(0,0),key(1,10),key(2,10),key(3,0),key(4,20)};
            for(auto& k:timing.keys) k.shape.left_mode=k.shape.right_mode=1;
            runtime::PositionTrack holds(timing);
            close((*holds.sample(1.5))[0],10,"repeated position did not split movement runs");
            close((*holds.sample(3))[0],5,"return path aliased earlier occurrence or retained unlocked time");
            require(runtime::detail::position_equal({0,0,0},{0.00098f,0,0}),"position equality tolerance missing");
            require(!runtime::detail::position_equal({0,0,0},{0.001f,0,0}),"position equality tolerance too wide");
        }
        {
            const auto controls=runtime::detail::closed_position_controls(
                {0,0,0},{0,100,0},{100,0,0},0.3f,0.6f);
            const float direction=1.0f/float(std::sqrt(2.0));
            const float extent=float(double(float(direction*100))/double(1.3f));
            require(controls.left==runtime::detail::FloatPoint{extent*0.3f,-extent*0.3f,0},
                    "closed seam left control precision/direction differs");
            require(controls.right==runtime::detail::FloatPoint{extent*0.6f,-extent*0.6f,0},
                    "closed seam right weight differs");
            const auto flat=runtime::detail::closed_position_controls({0,0,0},{-1,0,0},{1,0,0},1,1);
            require(flat.left==runtime::detail::FloatPoint{} && flat.right==runtime::detail::FloatPoint{},
                    "closed seam must retain zero direction without open-path fallback");
            scene::Channel closed;closed.property=1;
            closed.keys={key(0,0),key(1,100),key(2,0,100),key(3,0)};
            const auto before=runtime::PositionTrack(closed).sample(0.1);
            require((*before)[0]>0 && (*before)[1]<0,"closed path departure lacks seam tangent");
            closed.keys.front().shape.right_angle=1.2f;
            closed.keys.back().shape.left_angle=-0.8f;
            const auto after=runtime::PositionTrack(closed).sample(0.1);
            require(before==after,"closed seam unexpectedly rotated by endpoint handle angle");
        }
        {
            using runtime::detail::subdivide_scalar;
            std::vector<std::array<float,2>> loose,tight;
            subdivide_scalar(loose,{0,0},{0,0.1},{0.1,0.1},{0.1,0},0.01);
            subdivide_scalar(tight,{0,0},{0,0.1},{0.1,0.1},{0.1,0},1e-8);
            require(loose.size()==2 && tight.size()>loose.size(),"scalar/speed closeness distinction lost");
            require(tight.back()==std::array<float,2>{0.1f,0},"speed spline endpoint lost");
            std::vector<std::array<float,2>> line;
            subdivide_scalar(line,{0,0},{1.0/3,1.0/3},{2.0/3,2.0/3},{1,1},1e-8);
            require(line==std::vector<std::array<float,2>>{{0.5f,0.5f},{1,1}},"2D forced split differs");
            line.clear();subdivide_scalar(line,{0,0},{0,1},{1,1},{1,0},1e-8,false,1);
            require(line.empty(),"2D polygon length guard ignored");
            line={{0,0},{0.5f,0},{1,0},{1,0.5f},{1,1},{0.75f,2}};
            runtime::detail::simplify_scalar(line);
            require(line==std::vector<std::array<float,2>>{{0,0},{1,0},{1,1},{0.75f,2}},
                    "2D simplification changed authored order or retained straight-run middles");
        }
        {
            scene::Channel speed;speed.property=1;speed.keys={key(0,0),key(1,10)};
            for(auto& k:speed.keys) k.shape.left_mode=k.shape.right_mode=1;
            auto& from=speed.keys[0];auto& to=speed.keys[1];
            from.speed_enabled=1;from.speed.right_mode=0;
            from.speed.right_angle=-1.5707963267948966f;from.speed.right_weight=0.5f;
            // Cubic midpoint: b=(~0,.5), c=(1,1) -> (.5,.6875).
            close((*runtime::PositionTrack(speed).sample(0.5))[0],6.875,"departure speed radians/sign");
            from.speed_enabled=0;to.speed_enabled=1;to.speed.left_mode=0;
            to.speed.left_angle=1.5707963267948966f;to.speed.left_weight=0.5f;
            // b=(0,0), c=(1,.5) -> (.5,.3125).
            close((*runtime::PositionTrack(speed).sample(0.5))[0],3.125,"arrival speed radians/sign");
            to.speed_enabled=0;
            close((*runtime::PositionTrack(speed).sample(0.25))[0],2.5,"disabled speed handles must be linear");
            from.speed_enabled=to.speed_enabled=1;
            from.speed.right_mode=to.speed.left_mode=1;
            close((*runtime::PositionTrack(speed).sample(0.25))[0],2.5,"linear speed modes ignored");
            to.value=from.value;
            close((*runtime::PositionTrack(speed).sample(0.5))[0],0,"speed curve disturbed zero-arc hold");
        }
        {
            using runtime::detail::subdivide_position;
            std::vector<runtime::Point> points;
            subdivide_position(points,{0,0,0},{0,0,0},{1,0,0},{1,0,0});
            require(points==std::vector<runtime::Point>{{0.5,0,0},{1,0,0}},"position spline forced first split differs");
            points.clear();subdivide_position(points,{1,2,3},{1,2,3},{1,2,3},{1,2,3});
            require(points.empty(),"zero-length spline should not emit endpoint");
            subdivide_position(points,{0,0,0},{0,0.1f,0},{0.1f,0.1f,0},{0.1f,0,0});
            require(points.size()==2 && points[0]==runtime::Point{double(0.05f),double(0.075f),0} &&
                    points[1]==runtime::Point{double(0.1f),0,0},"absolute closeness or float midpoint differs");
            points.clear();subdivide_position(points,{0,0,0},{0,100,0},{100,100,0},{100,0,0},false,1);
            require(points.empty(),"nondecreasing polygon-length gate ignored");
            subdivide_position(points,{0,0,0},{0,100,0},{100,100,0},{100,0,0});
            require(points.size()>2 && points.back()==runtime::Point{100,0,0},"curved spline endpoint missing");
            require(std::find(points.begin(),points.end(),runtime::Point{50,75,0})!=points.end(),"curved spline midpoint missing");
        }
        {
            scene::Channel channel;channel.property=5;
            // Original cursor history matters for a nonmonotone point path.
            const std::vector<std::array<float,2>> points{{0,0},{2,20},{1,100},{3,300}};
            std::size_t cursor=0;
            close(runtime::detail::sample_scalar_cursor(points,cursor,1.5),15,"initial scalar branch");
            close(runtime::detail::sample_scalar_cursor(points,cursor,2.5),250,"forward scalar branch");
            close(runtime::detail::sample_scalar_cursor(points,cursor,1.5),150,"retained scalar branch");
            close(runtime::detail::sample_scalar_cursor(points,cursor,0.5),5,"backward scalar branch");
            close(runtime::detail::sample_scalar_cursor(points,cursor,-1),0,"scalar cursor start clamp");
            close(runtime::detail::sample_scalar_cursor(points,cursor,4),300,"scalar cursor end clamp");
            // PollenWeed stores a tiny positive key time followed by zero.
            auto reversed_a=key(2.43372e-9,0),reversed_b=key(0,4);
            reversed_a.value.resize(1);reversed_b.value.resize(1);
            channel.keys={reversed_a,reversed_b};runtime::FloatTrack reversed(channel);
            close(*reversed.sample(0),0,"reversed scalar first authored key");
            close(*reversed.sample(1),4,"reversed scalar last authored key");
            close(*reversed.sample(0),0,"reversed scalar reverse query");
            auto a=key(0,0),b=key(1,100);a.value.resize(1);b.value.resize(1);
            a.shape.right_mode=1;b.shape.left_mode=1;channel.keys={a,b};
            runtime::FloatTrack linear(channel);
            close(*linear.sample(0.25),25,"scalar linear segment");
            close(*linear.sample(-1),0,"scalar lower endpoint");close(*linear.sample(2),100,"scalar upper endpoint");
            channel.loop=true;channel.loop_count=3;
            runtime::FloatTrack loop(channel);
            close(*loop.sample(1.25),25,"scalar loop");
            require(*loop.sample(9)>99.98f,"scalar loop terminal epsilon");
            channel.loop=false;channel.swing=true;
            close(*runtime::FloatTrack(channel).sample(1.25),75,"scalar swing");
            channel.swing=false;channel.keys[0].shape.right_mode=0;channel.keys[1].shape.left_mode=0;
            runtime::FloatTrack eased(channel);
            close(*eased.sample(0.5),50,"scalar symmetric midpoint");
            require(*eased.sample(0.25)<25,"scalar handles ignored");
            scene::Scene source;source.containers.resize(1);source.containers[0].channels={channel};
            source.containers[0].alpha_active=true;source.containers[0].transform.alpha=0.7f;
            source.containers[0].director_name="Default";
            runtime::Instance instance(source);instance.seek(0.5);
            close(*instance.pose()[0].alpha,0.5,"scalar percent conversion");
            instance.seek(0);close(*instance.pose()[0].alpha,0,"scalar reverse seek");
            instance.configure_playback(1.0/60);instance.show_director(0,0.5);
            close(*instance.pose()[0].alpha,0.5,"scalar director pose");
            channel.keys.resize(1);
            require(!runtime::FloatTrack(channel).sample(0.5),"scalar single key overwrote loaded value");
            channel.keys[0].value={std::numeric_limits<float>::infinity()};
            rejects([&]{runtime::FloatTrack invalid(channel);});
        }
        {
            scene::Scene source;source.containers.resize(2);source.containers[0].geometry_kind=3;
            runtime::Instance first(source),second(source);
            first.set_image_size(0,100,50);
            scene::Container::TextureState mapping;mapping.scale_x=32;mapping.x=155;
            first.set_texture_mapping(0,mapping);first.seek(1);
            require(first.image_size(0)->at(1)==50 && first.texture_mapping(0)->x==155,"render overrides lost on seek");
            require(!second.image_size(0) && !second.texture_mapping(0),"render overrides leaked across instances");
            require(!first.source().containers[0].texture_state,"mapping override changed authored source");
            rejects([&]{first.set_image_size(1,100,100);});
            mapping.x=std::numeric_limits<float>::quiet_NaN();
            rejects([&]{first.set_texture_mapping(0,mapping);});
            require(first.texture_mapping(0)->x==155,"invalid override changed previous mapping");
            first.set_image_size(0,0,100);first.clear_texture_mapping(0);
            require(!first.image_size(0) && !first.texture_mapping(0),"render override reset failed");
        }
        {
            scene::Scene source;source.containers.resize(3);
            for(auto& node:source.containers) node.texture_state.emplace();
            source.containers[0].texture_refs={"IMAGE*shared"};source.containers[0].texture_state->quality=1;
            source.containers[1].texture_refs={"IMAGE*shared"};source.containers[1].texture_state->quality=2;
            source.containers[0].texture_load_order=20;source.containers[1].texture_load_order=10;
            runtime::Instance first(source),second(source);
            require(first.texture_quality(0)==1 && first.texture_quality(1)==1,"serialized shared quality order differs");
            first.set_texture_quality(1,3);first.set_texture_quality(0,6);first.seek(5);
            require(first.texture_quality(1)==6 && first.texture_quality(0)==6,"live quality changes followed authored order or reset on seek");
            require(second.texture_quality(1)==1,"image quality leaked between instances");
            first.set_texture_quality(2,4);
            require(first.texture_quality(2)==4 && first.texture_quality(0)==6,"unbound texture quality contaminated image state");
            auto mapping=*source.containers[1].texture_state;mapping.quality=2;
            first.set_texture_mapping(1,mapping);
            require(first.texture_quality(0)==2,"mapping snapshot failed to propagate quality");
            mapping.quality=3;mapping.sharpen=std::numeric_limits<float>::quiet_NaN();
            rejects([&]{first.set_texture_mapping(1,mapping);});
            require(first.texture_quality(0)==2,"invalid sampling override changed shared quality");
            first.clear_texture_mapping(0);
            require(first.texture_quality(1)==1,"mapping reset failed to restore authored quality through shared image");
            rejects([&]{first.set_texture_quality(3,2);});
            rejects([&]{(void)first.texture_quality(3);});
            first.set_texture_quality(1,2); // shared=2, texture 0's retained local value=1
            first.set_texture_image(0,"IMAGE*new");
            require(first.texture_quality(0)==2 && first.texture_quality(1)==2,
                    "image reassignment failed to carry old effective quality");
            first.set_texture_quality(0,6);
            require(first.texture_quality(1)==2,"quality mutation still targeted detached old image");
            first.set_texture_image(0,"IMAGE*shared"); // overwrites shared with effective 6
            first.set_texture_quality(1,4);
            first.set_texture_image(0,"IMAGE*shared");
            require(first.texture_quality(0)==4,"same-image assignment unexpectedly reapplied retained quality");
            first.set_texture_image(0,"");
            require(first.texture_quality(0)==6 && first.texture_quality(1)==4,
                    "detach did not expose retained local quality or changed old image");
            first.set_texture_image(0,"IMAGE*shared");
            first.set_affect_image_quality(0,false);
            first.set_texture_quality(0,1);
            require(!first.texture_affects_image_quality(0) && first.texture_picture_quality(0)==6,
                    "private texture quality concealed shared picture state");
            require(first.texture_quality(0)==1 && first.texture_quality(1)==6,"private texture quality changed shared image");
            first.set_affect_image_quality(0,true);
            require(first.texture_affects_image_quality(0),"quality affect flag getter differs");
            require(first.texture_quality(0)==6,"enabling shared quality pushed local quality instead of only changing flag");
            require(first.source().containers[0].texture_refs.front()=="IMAGE*shared" && second.texture_image(0)=="IMAGE*shared",
                    "image binding changed source or another instance");
            rejects([&]{first.set_texture_image(0,"SCENE*bad");});
            require(first.texture_image(0)=="IMAGE*shared","invalid reference changed previous binding");
            rejects([&]{first.set_texture_image(3,"");});
            rejects([&]{first.set_affect_image_quality(3,false);});
            rejects([&]{(void)first.texture_affects_image_quality(3);});
            rejects([&]{(void)first.texture_picture_quality(3);});
            rejects([&]{(void)first.texture_picture_quality(2);});
        }
        {
            // TEXTURE::Load 66D820: saved runtime names allocate fresh images,
            // never resolve the old system number (nor share equal spellings).
            scene::Scene source;source.containers.resize(6);
            source.containers[0].texture_refs={"#8409"};
            source.containers[1].texture_refs={"#8409"};
            source.containers[2].texture_refs={""};
            source.containers[3].texture_refs={"#"};
            source.containers[4].texture_refs={"#not-a-number"};
            for(auto& c:source.containers) c.texture_state.emplace();
            source.containers[0].texture_state->quality=1;
            source.containers[1].texture_state->quality=2;
            runtime::Instance first(source),second(source);
            const auto a=first.texture_created_picture(0),b=first.texture_created_picture(1);
            require(a && b && a!=b && a!=second.texture_created_picture(0),"saved ID reused old or another instance's picture");
            require(first.texture_created_picture(2) && first.texture_created_picture(4),"empty/non-numeric saved name did not create image");
            require(!first.texture_created_picture(3) && !first.texture_created_picture(5),"bare # or absent reference created image");
            require(!a->is_db() && !a->original().width() && !a->original().height() &&
                    !a->original().format() && !a->original().has_data(),"new image defaults differ");
            require(first.texture_quality(0)==1 && first.texture_quality(1)==2,"equal saved names shared quality");
            first.set_texture_quality(0,6);first.seek_stage(1);
            require(first.texture_created_picture(0)==a && first.texture_quality(1)==2 && second.texture_quality(0)==1,
                    "created image identity or quality changed on seek/leaked");
            first.set_affect_image_quality(0,false);first.set_texture_quality(0,4);
            require(first.texture_quality(0)==4 && first.texture_picture_quality(0)==6,"private quality mutated created picture");
            first.set_affect_image_quality(0,true);
            first.set_texture_image(0,"IMAGE*replacement");
            require(!first.texture_created_picture(0) && first.texture_quality(0)==6 && a->quality()==6,
                    "replacement did not detach created owner/carry effective quality");
            first.set_texture_image(2,"");
            require(!first.texture_created_picture(2),"explicit detach mistaken for equal empty saved reference");
            rejects([&]{first.set_texture_image(1,"#8409");}); // Runtime SET is NOT Load.
            require(first.texture_created_picture(1)==b && source.containers[0].texture_refs[0]=="#8409",
                    "invalid runtime binding or load mutated authored state");
        }
        scene::Channel ch;
        ch.property = 1;
        ch.keys = {key(0, 518,14,58), key(0.26693359f, 44,14,58)};
        runtime::PositionTrack crawl(ch);
        close((*crawl.sample(0))[0], 518, "crawl start");
        close((*crawl.sample(ch.keys.back().time/2.0))[0], 281, "crawl midpoint");
        close((*crawl.sample(99))[0], 44, "crawl endpoint hold");
        close((*crawl.sample(-5))[0], 518, "negative time hold");

        // Unequal collinear spans exposed reciprocal-multiply normalization
        // rounding: a tiny residual selected a perpendicular tangent.
        ch.keys = {key(0,-55,-156,56), key(1,-55,26,56), key(2,-55,187,56)};
        runtime::PositionTrack vertical(ch);
        close((*vertical.sample(0.75))[0],-55,"collinear path must not bulge sideways");

        ch.keys = {key(0,61),key(1,61),key(2,29),key(3,29),key(4,61)};
        runtime::PositionTrack holds(ch);
        close((*holds.sample(0.5))[0],61,"initial zero-arc hold");
        close((*holds.sample(2.5))[0],29,"interior zero-arc hold");
        // The old Python-derived exact sample is not an original-engine oracle.
        // Keep the path-shape regression; subdivision has separate exact tests.
        const auto returning=*holds.sample(3.5);
        require(returning[0]>29 && returning[0]<61 && returning[1]==0,
                "collinear return acquired artificial bend");

        ch.keys = {key(0,0),key(1,10)};
        ch.loop = true; ch.loop_count = 99999;
        runtime::PositionTrack loop(ch);
        close((*loop.sample(4.25))[0],2.5,"loop period");
        ch.loop_count = 3;
        runtime::PositionTrack bounded(ch);
        close((*bounded.sample(9))[0],9.999,"total playback clamp");
        ch.loop = false; ch.swing = true;
        runtime::PositionTrack swing(ch);
        close((*swing.sample(1.25))[0],7.5,"swing reflection");
        ch.swing = false;

        scene::Scene source;
        source.containers.resize(2);
        source.roots = {0,1};
        source.containers[0].name = source.containers[1].name = "duplicate";
        source.containers[0].transform.position = scene::Vec3{77,0,0};
        source.containers[0].channels.push_back(ch);
        runtime::Instance instance(source);
        close(instance.pose()[0].position->x,77,"load must preserve rest pose");
        instance.set_override(0,1,{33,0,0});
        instance.clear_override(0,1);
        close(instance.pose()[0].position->x,77,"clear before first seek restores rest");
        instance.seek(0.25);
        close(instance.pose()[0].position->x,2.5,"seek writes pose");
        instance.set_override(0,1,{99,0,0});
        instance.seek(0.75);
        close(instance.pose()[0].position->x,99,"override priority");
        require(!instance.pose()[1].position,"duplicate name must not alias ID");
        instance.clear_override(0,1);
        close(instance.pose()[0].position->x,7.5,"clear restores keyed pose");
        instance.seek(0.25);
        close(instance.pose()[0].position->x,2.5,"backward seek deterministic");
        close(instance.source().containers[0].transform.position->x,77,"authored data mutated");

        rejects([&]{ instance.seek(std::numeric_limits<double>::quiet_NaN()); });
        rejects([&]{ instance.set_override(9,1,{0,0,0}); });
        rejects([&]{ instance.set_override(0,1,{std::numeric_limits<double>::max(),0,0}); });

        source.containers.resize(4, source.containers[0]);
        for (auto& container : source.containers) {
            container.channels = {ch};
            container.transform.position = scene::Vec3{77,0,0};
        }
        source.stage_count = 1;
        source.timelines = {{"First", 2, 1}, {"Second", 4, 1}};
        source.containers[0].director_name = "Second";
        source.containers[1].director_name = "Missing";
        source.containers[2].director_name.reset();
        source.containers[3].director_name = "";
        runtime::Instance staged(source);
        require(staged.directors().size() == 2, "missing name must not create a director");
        require(staged.owners()[0] == 1 && staged.owners()[1] == 0 &&
                !staged.owners()[2] && staged.owners()[3] == 0, "director routing differs");
        staged.seek_stage(2.5);
        close(staged.pose()[0].position->x,0,"director offset clamp");
        close(staged.pose()[1].position->x,5,"missing-name fallback offset");
        close(staged.pose()[2].position->x,77,"unbound channel must retain rest");
        close(staged.pose()[3].position->x,5,"explicit empty name selects first");
        staged.set_override(1,1,{99,0,0});
        staged.clear_override(1,1);
        close(staged.pose()[1].position->x,5,"clear must retain stage time domain");
        staged.seek_stage(4.5);
        close(staged.pose()[0].position->x,5,"second director sample");
        staged.seek_stage(2.5);
        close(staged.pose()[0].position->x,0,"backward stage seek");
        staged.configure_playback(0.02);
        staged.show_director(0,2.5);
        staged.show_director(1,4.5);
        close(staged.pose()[0].position->x,5,"independent second director pose");
        close(staged.pose()[1].position->x,5,"independent first director pose");
        staged.start_director(0,100);
        staged.tick(125);
        close(staged.pose()[0].position->x,5,"first director must not reset second pose");
        close(staged.pose()[1].position->x,0,"running director offset clamp");
        staged.tick(225); // 2.5 seconds, offset=2, halfway through its keys
        close(staged.pose()[1].position->x,5,"director bounds must include offset");
        require(staged.playback(0).active(),"offset director stopped prematurely");
        staged.set_override(0,1,{99,0,0});
        staged.clear_override(0,1);
        close(staged.pose()[0].position->x,5,"override clear must restore evaluated director pose");
        close(staged.pose()[2].position->x,77,"unbound pose changed during playback");
        {
            // STAGE START / CONTINUE REVERSE (AN_STAGE::Start_animation 45D030, Continue_animation
            // 45D0C0): the stage's end is every director's master_time_reverse; each director is
            // posed at its own end (AN_DIRECTOR::Start_animation 43A490 set_timeline(end)).
            const double master=staged.stage_animation_end();
            staged.start_stage(300,true);
            require(staged.playback(0).reverse() && staged.playback(1).reverse(),"stage START REVERSE reverses every director");
            close(staged.playback(0).reverse_span(),master,"director 0 master_time_reverse is the stage end");
            close(staged.playback(1).reverse_span(),master,"director 1 master_time_reverse is the stage end");
            const double end0=staged.playback(0).pose_time(),end1=staged.playback(1).pose_time();
            require(std::max(end0,end1)==master && std::min(end0,end1)<master,"each director starts at its own end");
            // a running director answers 1 but its span is still rewritten first
            require(staged.continue_stage(310,true)==1,"CONTINUE of a running stage answers the first director's 1");
            staged.stop_director(0);staged.stop_director(1);
            const std::size_t shorter=end0<end1?0:1;
            staged.show_director(shorter,0.5);staged.show_director(1-shorter,0.5);
            staged.continue_stage(400,true);
            close(staged.playback(shorter).reverse_span(),master,"stage CONTINUE REVERSE spans the stage end, not the director's");
            staged.stop_director(0);staged.stop_director(1);
            staged.show_director(shorter,0.5);
            staged.continue_director(shorter,500,true);
            close(staged.playback(shorter).reverse_span(),std::min(end0,end1),"director CONTINUE REVERSE spans its own end");
            staged.stop_director(shorter);
            // forward START through the stage is the old loop
            staged.start_stage(600);
            require(!staged.playback(0).reverse() && staged.playback(0).pose_time()==0,"stage START forward");
            staged.stop_director(0);staged.stop_director(1);
        }
        source.timelines[1].name = "";
        require(runtime::Instance(source).owners()[3] == 0,
                "empty assignment selects first even when another director has empty name");
        source.timelines.clear();
        runtime::Instance empty_stage(source);
        require(empty_stage.directors().empty(),"explicit empty stage must remain empty");
        empty_stage.seek_stage(9);
        close(empty_stage.pose()[0].position->x,77,"empty stage must retain rest");
        source.stage_count = 0;
        require(runtime::Instance(source).directors().size() == 1,"constructor Default missing");
        source.stage_count = 2;
        runtime::Instance multiple(source);
        rejects([&]{ multiple.seek_stage(0); });
        ch.keys.resize(1);
        require(!runtime::PositionTrack(ch).sample(2),"single key must hold loaded state");
        ch.keys[0].value.resize(1);
        rejects([&]{ runtime::PositionTrack invalid(ch); });
        scene::Scene expert_scene;
        expert_scene.containers.resize(5);
        expert_scene.containers[0].expert.emplace();
        expert_scene.containers[0].expert->wireframe=true;
        expert_scene.containers[1].parent=0;
        expert_scene.containers[2].parent=1;
        expert_scene.containers[2].expert.emplace();
        expert_scene.containers[2].expert->outline=true;
        expert_scene.containers[3].parent=2;
        expert_scene.containers[4].expert_active=true; // No object: does not manufacture one.
        runtime::Instance experts(expert_scene);
        require(experts.resolved_expert(1)==experts.resolved_expert(0) &&
                experts.resolved_expert(1)->wireframe,"inactive expert object must inherit");
        require(experts.resolved_expert(3)==experts.resolved_expert(2) &&
                experts.resolved_expert(3)->outline && !experts.resolved_expert(3)->wireframe,
                "local expert must replace, not merge parent fields");
        require(!experts.resolved_expert(4),"expert leaked between roots");
        rejects([&]{(void)experts.resolved_expert(5);});
        expert_scene.containers[4].parent=4;
        runtime::Instance cyclic_experts(expert_scene);
        rejects([&]{(void)cyclic_experts.resolved_expert(4);});
        scene::Scene key_scene;key_scene.containers.resize(5);
        key_scene.containers[0].key.emplace();key_scene.containers[0].key->draw_rgb=false;key_scene.containers[0].key_active=true;
        key_scene.containers[1].parent=0;key_scene.containers[1].key.emplace(); // inactive local must inherit
        key_scene.containers[2].parent=1;key_scene.containers[2].key.emplace();key_scene.containers[2].key_active=true;
        key_scene.containers[3].parent=2;key_scene.containers[4].key_active=true;
        runtime::Instance keys(key_scene);
        require(keys.resolved_key(1)==keys.resolved_key(0) && !keys.resolved_key(1)->draw_rgb,"inactive local key blocked inheritance");
        require(keys.resolved_key(3)==keys.resolved_key(2) && keys.resolved_key(3)->draw_rgb,"active local key did not replace whole parent key");
        require(!keys.resolved_key(4),"active flag without key manufactured an object or leaked another root");
        rejects([&]{(void)keys.resolved_key(5);});
        key_scene.containers[4].parent=4;runtime::Instance cyclic_keys(key_scene);
        rejects([&]{(void)cyclic_keys.resolved_key(4);});
        std::cout << "Native runtime tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

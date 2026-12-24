#include "videlicet/scene.hpp"
#include <algorithm>

#include <bit>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cmath>
#include <limits>

namespace {

using Bytes = std::vector<std::uint8_t>;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void le32(Bytes& out, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8) {
        out.push_back(static_cast<std::uint8_t>(value >> shift));
    }
}

Bytes pstr(const std::string& text) {
    Bytes out;
    le32(out, static_cast<std::uint32_t>(text.size()));
    out.insert(out.end(), text.begin(), text.end());
    return out;
}

std::size_t add(videlicet::peak::TagTree& tags, std::size_t parent,
                std::uint8_t group, std::uint8_t subtype, Bytes raw = {}) {
    const auto index = tags.nodes.size();
    tags.nodes.push_back({group, subtype, parent, {}, std::move(raw)});
    tags.nodes[parent].children.push_back(index);
    return index;
}

void test_container_graph() {
    videlicet::peak::File file;
    file.header.kind = "Peak_Scene";
    videlicet::peak::TagTree tags;
    tags.nodes.emplace_back();
    const auto root = add(tags, 0, 0x03, 0x00);
    const auto light_slot=add(tags,root,3,0x0b,Bytes{3,0,0,0});
    const auto light=add(tags,light_slot,8,0);
    add(tags,light,8,1,Bytes{2,0,0,0});add(tags,light,8,2,Bytes{1,0,0,0});
    Bytes cutoff;le32(cutoff,std::bit_cast<std::uint32_t>(25.0f));
    add(tags,light,8,3,cutoff);add(tags,light,8,4,cutoff);
    add(tags,light,8,5,pstr("Spot"));
    Bytes direction;
    for(float v:{1.0f,2.0f,-3.0f}) le32(direction,std::bit_cast<std::uint32_t>(v));
    add(tags,light,4,2,direction);
    const auto light_material=add(tags,light,5,0);add(tags,light_material,5,6,direction);
    add(tags,root,3,0x4f,Bytes{4,0,0,0});
    Bytes custom_aspect;le32(custom_aspect,std::bit_cast<std::uint32_t>(2.25f));
    add(tags,root,3,0x60,custom_aspect);
    add(tags,root,3,0x44,Bytes{2,0,0,0});
    const auto background_texture=add(tags,root,3,0x23);
    const auto background_picture=add(tags,background_texture,0x0a,0x00);
    const std::string background_ref="IMAGE*Guides/METROMAPS_guide_HD";
    add(tags,background_picture,0x0a,0x05,Bytes(background_ref.begin(),background_ref.end()));
    add(tags,root,3,0x24,Bytes{1,0,0,0});
    const auto background=add(tags,root,3,0x18);
    const auto background_material=add(tags,background,5,0);
    Bytes background_rgb;for(float v:{0.125f,0.25f,0.5f}) le32(background_rgb,std::bit_cast<std::uint32_t>(v));
    add(tags,background_material,5,6,background_rgb);
    Bytes background_alpha;le32(background_alpha,std::bit_cast<std::uint32_t>(0.75f));
    add(tags,background_material,5,7,background_alpha);
    Bytes timeline;
    le32(timeline, std::bit_cast<std::uint32_t>(0.0f));
    le32(timeline, std::bit_cast<std::uint32_t>(1.0f));
    const auto timeline_name = pstr("Default");
    timeline.insert(timeline.end(), timeline_name.begin(), timeline_name.end());
    const auto stage = add(tags, root, 0x0c, 0x18);
    const auto director = add(tags, stage, 0x0c, 0x14);
    add(tags, director, 0x0c, 0x15, timeline);
    add(tags, director, 0x0c, 0x30, Bytes{1});
    add(tags, director, 0x0c, 0x6d, Bytes{1});
    const auto event_wrapper=add(tags,director,0x0c,0x16),event_channel=add(tags,event_wrapper,0x0c,0x1a);
    const auto event_key=add(tags,event_channel,0x0c,0x1b);
    Bytes event_value,event_time,pause_length;
    le32(event_value,std::bit_cast<std::uint32_t>(2.75f));le32(event_time,std::bit_cast<std::uint32_t>(1.25f));
    le32(pause_length,std::bit_cast<std::uint32_t>(3.5f));
    const auto event_leaf=add(tags,event_key,0x0c,1,event_value);
    add(tags,event_leaf,0x0c,2,event_time);add(tags,event_leaf,0x0c,0x1f,Bytes{'E','n','d'});
    add(tags,event_leaf,0x0c,0x6e,Bytes{2,0,0,0});add(tags,event_leaf,0x0c,0x71,pause_length);
    const auto list = add(tags, root, 0x03, 0x02);
    const auto top = add(tags, list, 0x03, 0x01);
    add(tags,top,3,0x1f,Bytes{1,0,0,0});
    add(tags, top, 0x03, 0x04, pstr("TopNode"));
    add(tags, top, 0x03, 0x12, pstr("Default"));
    add(tags, top, 0x03, 0x10, Bytes{1, 0, 0, 0});
    add(tags,top,3,6,Bytes{1,0,0,0});
    add(tags,top,3,7,Bytes{1,0,0,0});
    // 030D gates KEY, not Material. Its zero must not disable this material.
    add(tags, top, 3, 0x0d, Bytes{0,0,0,0});
    const auto material=add(tags,top,5,0);
    Bytes rgb;
    for(float value:{0.25f,0.5f,0.75f}) le32(rgb,std::bit_cast<std::uint32_t>(value));
    const auto color=add(tags,material,5,6,rgb);
    add(tags,material,5,1,rgb);
    add(tags,material,5,2,rgb);
    add(tags,material,5,3,rgb);
    add(tags,material,5,4,rgb);
    Bytes shine;le32(shine,std::bit_cast<std::uint32_t>(64.0f));
    add(tags,material,5,5,shine);
    Bytes opacity;le32(opacity,std::bit_cast<std::uint32_t>(0.5f));
    add(tags,color,5,7,opacity);
    add(tags,color,5,8,Bytes{1});
    const auto transform = add(tags, top, 0x04, 0x00);
    const auto geometry = add(tags,top,6,0);
    add(tags,geometry,2,0x15,Bytes{4,0,0,0});
    add(tags,geometry,2,0x1c,Bytes{3,0,0,0});
    add(tags,geometry,2,0x72,Bytes{0,0,200,65});
    const auto plugin = add(tags,geometry,2,0x1d);
    add(tags,plugin,2,0x1e,Bytes{'R','e','c','t','a','n','g','l','e'});
    const auto params = add(tags,plugin,2,0x1f);
    add(tags,params,2,0x20,Bytes{'w','i','d','t','h'});
    Bytes width;le32(width,std::bit_cast<std::uint32_t>(120.0f));
    add(tags,params,2,0x22,width);
    add(tags,params,2,0x20,Bytes{'g','e','o','m','T','y','p','e'});
    add(tags,params,2,0x23,Bytes{1,0,0,0});
    add(tags,params,2,0x20,Bytes{'u','p','p','e','r','l','e','f','t'});
    add(tags,params,2,0x21,Bytes{4,0,0,0});
    add(tags,params,2,0x25,Bytes{0x12,0x34,0x56,0x78});
    const auto camera_slot=add(tags,root,3,0x1c,Bytes{0,0,0,0});
    const auto camera=add(tags,camera_slot,0x0d,0);
    add(tags,root,3,0x14,Bytes{0,0,0,0});
    Bytes fovy;le32(fovy,std::bit_cast<std::uint32_t>(40.0f));
    add(tags,camera,0x0d,3,fovy);
    const auto other_slot=add(tags,root,3,0x1c,Bytes{2,0,0,0});
    const auto other_camera=add(tags,other_slot,0x0d,0);
    add(tags,other_camera,0x0d,0x0e,Bytes{1});
    add(tags,camera,0x0d,0x0f,fovy);
    Bytes camera_y;le32(camera_y,std::bit_cast<std::uint32_t>(-25.0f));
    add(tags,camera,0x0d,0x10,camera_y);
    Bytes ortho;
    for(float v:{-100.0f,200.0f,-300.0f,400.0f}) le32(ortho,std::bit_cast<std::uint32_t>(v));
    add(tags,camera,0x0d,0x19,ortho);
    Bytes position;
    for (float value : {1.0f, 2.0f, 3.0f}) {
        le32(position, std::bit_cast<std::uint32_t>(value));
    }
    const auto position_node = add(tags, transform, 0x04, 0x01, position);
    const auto channel = add(tags, position_node, 0x0c, 0x11);
    const auto channel_header = add(tags, channel, 0x0c, 0x0f);
    add(tags, channel_header, 0x0c, 0x26, Bytes{1});
    add(tags, channel_header, 0x0c, 0x27, Bytes{1});
    add(tags, channel_header, 0x0c, 0x28, Bytes{3,0,0,0});
    const auto key_group = add(tags, channel_header, 0x0c, 0x10);
    const auto value_node = add(tags, key_group, 0x0c, 0x01, position);
    add(tags,value_node,0x0c,0x1f,Bytes{'P','o','s','i','t','i','o','n','E','n','d'});
    Bytes time;
    le32(time, std::bit_cast<std::uint32_t>(0.5f));
    add(tags, value_node, 0x0c, 0x02, time);
    const auto tangent = add(tags, value_node, 0x0c, 0x21, Bytes{1});
    const auto shape = add(tags, tangent, 0x0c, 0x2d);
    const auto shape_handle = add(tags, shape, 0x0e, 0x00);
    add(tags, shape_handle, 0x0e, 0x03, Bytes{1,0,0,0});
    const auto speed = add(tags, shape, 0x0c, 0x2e);
    const auto speed_handle = add(tags, speed, 0x0e, 0x00);
    add(tags, speed_handle, 0x0e, 0x06, Bytes{1,0,0,0});
    add(tags, speed, 0x0c, 0x2f, Bytes{1});
    Bytes alpha;
    le32(alpha, std::bit_cast<std::uint32_t>(1.0f));
    const auto alpha_node = add(tags, transform, 0x04, 0x05, alpha);
    add(tags, alpha_node, 0x0c, 0x11);
    Bytes container_alpha;le32(container_alpha,std::bit_cast<std::uint32_t>(0.25f));
    const auto real_alpha=add(tags,top,9,0,container_alpha);
    add(tags,top,3,0x0c,Bytes{1,0,0,0});
    add(tags,real_alpha,0x0c,0x48);
    const auto nested = add(tags, list, 0x03, 0x03);
    const auto child = add(tags, nested, 0x03, 0x01);
    add(tags, child, 0x03, 0x04, pstr("Child"));
    add(tags,child,3,0x4e,Bytes{0,0,0,0});
    const auto text_geometry=add(tags,child,6,0);
    add(tags,text_geometry,2,0x15,Bytes{2,0,0,0});
    const auto text_group=add(tags,text_geometry,2,0x16);
    add(tags,text_group,2,0x17,pstr("Forecast\nHigh"));
    add(tags,text_group,2,0x18,pstr("FONT*weather/body"));
    add(tags,text_group,2,0x1b,Bytes{2,0,0,0});
    add(tags,text_group,2,0x52,Bytes{1});
    add(tags,text_group,2,0x53,Bytes{1,0,0,0});
    add(tags,text_group,2,0x55,Bytes{0,0,200,65});
    add(tags,text_group,2,0x76,Bytes{1,0,0,0});
    add(tags,text_group,2,0x2c,Bytes{1});
    add(tags,text_group,2,0x2e,Bytes{0,0,160,64});
    const auto shadow_material=add(tags,text_group,5,0);
    add(tags,shadow_material,5,6,Bytes(12,0));
    Bytes spacing;le32(spacing,std::bit_cast<std::uint32_t>(1.5f));
    add(tags,text_group,2,0x19,spacing);
    const auto per_character=add(tags,text_group,2,0x41);
    add(tags,per_character,2,0x19,width); // must not overwrite global kerning
    add(tags,per_character,2,0x42,spacing);
    add(tags,per_character,2,0x6b,Bytes{1,0,0,0});
    const auto neutral_character=add(tags,text_group,2,0x41);
    add(tags,neutral_character,2,0x6a,spacing); // inactive alpha does not change output
    add(tags,child,3,5,Bytes{0,0,0,0});
    add(tags,top,3,0x4e,Bytes{2,0,0,0}); // any nonzero selects reverse order
    const auto disabled_material=add(tags,child,5,0);
    add(tags,disabled_material,5,6,rgb);
    add(tags,disabled_material,5,8,Bytes{1}); // pending 0305 overrides after load
    const auto texture = add(tags, nested, 0x0a, 0x00);
    const std::string ref = "IMAGE*domesticSD/test";
    const auto image_ref=add(tags, texture, 0x0a, 0x05, Bytes(ref.begin(), ref.end()));
    add(tags,image_ref,0x0a,1,Bytes{3,0,0,0});
    Bytes mapping;
    for(float value:{1.f,2.f,30.f,4.f,5.f,6.f,7.f}) le32(mapping,std::bit_cast<std::uint32_t>(value));
    le32(mapping,0x2900);
    add(tags,image_ref,0x0a,3,mapping);
    add(tags,image_ref,0x0a,6,Bytes{1,0,0,0});
    Bytes resolution;le32(resolution,std::bit_cast<std::uint32_t>(0.25f));
    add(tags,image_ref,0x0a,0x10,resolution);
    add(tags,image_ref,0x0a,0x11,Bytes{2,0,0,0});
    Bytes sharpening;le32(sharpening,std::bit_cast<std::uint32_t>(0.75f));
    add(tags,image_ref,0x0a,0x12,sharpening);
    add(tags,image_ref,0x0a,0x13,Bytes{2,0,0,0});
    add(tags,image_ref,0x0a,0x14,Bytes{255,255,255,255});
    add(tags,image_ref,0x0a,0x15,Bytes{2,0,0,0});
    const std::string secondary="IMAGE*mask";
    add(tags,image_ref,0x0a,0x0c,Bytes(secondary.begin(),secondary.end()));
    add(tags,image_ref,0x0a,0x0d,Bytes{1,0,0,0});
    add(tags,image_ref,0x0a,0x0e,resolution);
    const auto embedded=add(tags,texture,7,0);
    const auto dynamic=add(tags,embedded,7,0x48);
    add(tags,dynamic,7,0x4e,Bytes{0,0,0,0});
    add(tags,dynamic,7,0x49,Bytes{3,0,0,0});
    add(tags,dynamic,7,0x4b,Bytes{2,0,0,0});
    add(tags,dynamic,7,0x4f,Bytes{4,0,0,0});
    add(tags,dynamic,7,0x50,Bytes{1});
    const auto functions=add(tags,top,0x15,0);
    const auto geometry_animation=add(tags,geometry,0x0c,0x1c);
    const auto geometry_plugin_animation=add(tags,geometry_animation,0x0c,0x1d);
    const auto width_binding=add(tags,geometry_plugin_animation,2,0x1f,pstr("width"));
    const auto width_channel=add(tags,width_binding,0x0c,3);
    const auto width_key=add(tags,width_channel,0x0c,0);
    Bytes width_value,width_time;
    le32(width_value,std::bit_cast<std::uint32_t>(278.0f));
    le32(width_time,std::bit_cast<std::uint32_t>(4.5f));
    const auto width_leaf=add(tags,width_key,0x0c,1,width_value);
    add(tags,width_leaf,0x0c,2,width_time);
    add(tags,width_leaf,0x0c,0x1f,Bytes{'T','i','m','e','B','a','r','E','n','d'});
    add(tags,width_channel,0x0c,0x27,Bytes{1});
    const auto record=add(tags,functions,0x15,1);
    const auto data=add(tags,record,2,0x1d);
    add(tags,data,2,0x1e,Bytes{'D','a','t','a','T','e','x','t'});
    add(tags,data,0x15,2,Bytes{7});
    const auto parameters=add(tags,data,2,0x1f);
    const auto parameter=[&](const std::string& name,unsigned type,unsigned token,Bytes raw) {
        add(tags,parameters,2,0x20,Bytes(name.begin(),name.end()));
        Bytes kind;le32(kind,type);add(tags,parameters,2,0x21,kind);
        if(token) add(tags,parameters,2,static_cast<std::uint8_t>(token),raw);
    };
    parameter("field",8,0x3e,Bytes{'T','E','M','P'});
    parameter("signed_bits",2,0x23,Bytes{255,255,255,255});
    parameter("enabled",3,0x24,Bytes{1});
    parameter("factor",1,0x22,opacity);
    parameter("path",7,0x3f,pstr("IMAGE*test"));
    parameter("color",4,0x25,Bytes{1,2,3,4});
    parameter("opaque",17,0x71,Bytes{2,0,0,0,0xfe,0xff});
    parameter("unknown",999,0,{});
    parameter("mismatch",1,0x23,Bytes{1,0,0,0});
    const auto animation=add(tags,data,0x15,3);
    const auto binding=add(tags,animation,2,0x1f,pstr("show_tile"));
    const auto integer_channel=add(tags,binding,0x0c,8);
    add(tags,integer_channel,0x0c,0x27,Bytes{1});
    add(tags,integer_channel,0x0c,0x28,Bytes{0x9f,0x86,1,0});
    for(unsigned k=0;k<2;++k) {
        const auto integer_key=add(tags,integer_channel,0x0c,9);
        Bytes v,t;le32(v,std::bit_cast<std::uint32_t>(k?30.0f:1.0f));le32(t,std::bit_cast<std::uint32_t>(float(k)));
        const auto value=add(tags,integer_key,0x0c,1,v);add(tags,value,0x0c,2,t);
    }
    const auto float_binding=add(tags,animation,2,0x1f,pstr("progress"));
    const auto float_channel=add(tags,float_binding,0x0c,3);
    for(unsigned k=0;k<2;++k) {
        const auto float_key=add(tags,float_channel,0x0c,0);
        Bytes v,t;le32(v,std::bit_cast<std::uint32_t>(k?125.5f:-25.5f));le32(t,std::bit_cast<std::uint32_t>(float(k)));
        const auto value=add(tags,float_key,0x0c,1,v);add(tags,value,0x0c,2,t);
    }
    add(tags,animation,2,0x20,Bytes{'f','i','e','l','d'});
    add(tags,animation,2,0x21,Bytes{8,0,0,0});
    add(tags,animation,2,0x3e,Bytes{'B','A','D'});
    const auto global_stack=add(tags,root,0x15,0);
    const auto global_record=add(tags,global_stack,0x15,1);
    add(tags,global_record,2,0x1e,Bytes{'D','a','t','a','P','o','o','l'});

    const auto scene = videlicet::scene::read(file, tags);
    require(scene.timelines[0].events.size()==1 && scene.timelines[0].events[0].value==2 &&
            scene.timelines[0].events[0].time==1.25 && scene.timelines[0].events[0].name=="End" &&
            scene.timelines[0].events[0].direction==2 && scene.timelines[0].events[0].pause_length==3.5f,
            "director event decoding lost fields or float-to-integer conversion");
    const auto& geometry_lanes=scene.containers[0].geometry_parameter_channels;
    require(geometry_lanes.size()==1 && geometry_lanes[0].name=="width" && geometry_lanes[0].kind==3,
            "geometry parameter binding lost or confused with function animation");
    const auto& width_track=geometry_lanes[0].channel;
    require(width_track.loop && width_track.keys.size()==1 && width_track.keys[0].name=="TimeBarEnd" &&
            width_track.keys[0].time==4.5f && width_track.keys[0].value==std::vector<float>{278},
            "geometry key identity, time or parameter units changed");
    require(scene.background==std::array<float,4>{0.125f,0.25f,0.5f,0.75f} &&
            !scene.background_animated && scene.key_mode==2,"scene background material/key mode lost");
    require(scene.background_image_block && scene.background_image_active,"scene background image 0323/0324 lost");
    require(scene.background_image=="IMAGE*Guides/METROMAPS_guide_HD","scene background image reference 0a/05 lost");
    require(scene.containers[0].priority_active && !scene.containers[1].priority_active,
            "priority grouping flag missing or leaked to child");
    require(scene.containers[1].text_state->drop_shadow && scene.containers[1].text_state->shadow_distance==5 &&
            scene.containers[1].text_state->shadow_z==-0.5f && scene.containers[1].text_state->shadow_color->at(0)==0,
            "text shadow fields differ");
    require(scene.containers[1].text_state->text_quality==1,"text quality field differs");
    require(scene.containers[1].text_state->sharpen==25,"font sharpening field differs");
    require(scene.containers[1].text_state->bounds_method==1,"authored text bounds method lost");
    require(!videlicet::scene::Container::TextState{}.bounds_method,"absent text bounds mode must remain distinguishable");
    const auto& properties=scene.containers[1].text_state->character_properties;
    require(properties.size()==2 && properties[0].kerning==1.5f && properties[0].use_alpha==1 &&
            properties[0].alpha==1 && properties[0].scaling.x==1 && properties[0].affects_plain_render() &&
            properties[1].alpha==1.5f && !properties[1].affects_plain_render(),"character properties differ");
    require(scene.containers[0].geometry_detail_setting==3 && scene.containers[0].geometry_lod_scale==25 &&
            scene.containers[1].geometry_detail_setting==999,"geometry LOD fields differ");
    require(scene.containers[0].texture_active && !scene.containers[1].texture_active &&
            scene.containers[0].geometry_active && !scene.containers[1].geometry_active &&
            scene.containers[0].geometry_kind==4 &&
            scene.containers[0].geometry_colors.at("upperleft")==0x78563412u &&
            scene.containers[0].geometry_parameters.at("width")==120 &&
            scene.containers[0].geometry_parameters.at("geomType")==1 &&
            scene.camera_aspect==4 && scene.custom_camera_aspect==2.25f &&
            scene.cameras.size()==3 && scene.cameras[0].fovy==40 &&
            scene.cameras[1].fovy==45 && scene.cameras[2].use_external && scene.default_camera==0 &&
            scene.cameras[0].center_x_percent==40 && scene.cameras[0].center_y_percent==-25 &&
            scene.cameras[0].ortho_bounds==std::array<float,4>{-100,200,-300,400} &&
            scene.cameras[0].near_clip==1 && scene.cameras[0].far_clip==20000,
            "render metadata differs");
    require(scene.roots == std::vector<std::size_t>{0}, "scene root differs");
    require(scene.lights[0].active==1 && scene.lights[1].active==0 &&
            scene.lights[0].position.z==1200 && scene.lights[0].direction.z==-1200 &&
            scene.lights[3].name=="Spot" && scene.lights[3].type==2 && scene.lights[3].active==1 &&
            scene.lights[3].cutoff==90 && scene.lights[3].exponent==25 &&
            scene.lights[3].direction.z==-3 && scene.lights[3].color==std::array<float,3>{1,2,-3},
            "light defaults, slot identity or fields differ");
    require(scene.containers[0].material_enabled && scene.containers[0].material_lit &&
            scene.containers[0].color==std::array<float,4>{0.25f,0.5f,0.75f,0.5f},
            "RGB/separate alpha or material activation differs");
    require(scene.containers.size() == 2, "container count differs");
    const auto& text=*scene.containers[1].text_state;
    require(text.text=="Forecast\nHigh" && text.font_reference=="FONT*weather/body" &&
            text.orientation==2 && text.vertical_orientation==6 && text.kerning==1.5f &&
            text.box_active && text.box_width==500 && text.wrap_height && text.font_style==-1,
            "text metadata/defaults or per-character isolation differ");
    const auto& coefficients=*scene.containers[0].material_state;
    require(coefficients.ambient==std::array<float,4>{0.25f,0.5f,0.75f,1} &&
            coefficients.diffuse==coefficients.ambient && coefficients.specular==coefficients.ambient &&
            coefficients.emission==coefficients.ambient && coefficients.shininess==64,
            "material coefficients not preserved");
    require(!scene.containers[1].material_lit && scene.containers[1].material_enabled &&
            scene.containers[1].material_state->diffuse[0]==0.8f,
            "pending lighting override or coefficient defaults differ");
    require(scene.containers[0].name == "TopNode" &&
            scene.containers[0].children == std::vector<std::size_t>{1},
            "parent container differs");
    require(scene.containers[0].transform.position.has_value() &&
            scene.containers[0].transform.position->z == 3.0f,
            "position differs");
    require(scene.timelines.size() == 1 && scene.timelines[0].name == "Default" &&
            scene.timelines[0].duration == 1.0f,
            "timeline differs");
    require(scene.stage_count == 1 && scene.timelines[0].open && scene.timelines[0].auto_start,
            "director flags differ");
    require(scene.containers[0].director_name == "Default" && !scene.containers[1].director_name,
            "director assignment presence lost");
    require(scene.containers[0].alpha_active && scene.containers[0].alpha_animated &&
            scene.containers[0].transform.alpha==0.25f,"separate ALPHA object or activation not decoded");
    require(!scene.containers[1].alpha_active && !scene.containers[1].transform.alpha,"absent alpha did not retain constructor defaults");
    require(scene.containers[0].channels.size() == 2 && scene.containers[0].channels[1].property==5 &&
            scene.containers[0].channels[1].runtime_fed &&
            scene.containers[0].channels[0].keys.size() == 1 &&
            scene.containers[0].channels[0].keys[0].time == 0.5f &&
            scene.containers[0].channels[0].keys[0].name == "PositionEnd",
            "animation channels differ");
    const auto& loaded_channel = scene.containers[0].channels[0];
    require(loaded_channel.swing && loaded_channel.loop && loaded_channel.loop_count == 3,
            "channel playback flags differ");
    require(loaded_channel.keys[0].shape.left_mode == 1 &&
            loaded_channel.keys[0].speed.right_mode == 1 &&
            loaded_channel.keys[0].time_locked == 1 && loaded_channel.keys[0].speed_enabled == 1,
            "Bezier mode or key flags lost");
    require(scene.containers[1].parent == 0 && scene.containers[1].name == "Child",
            "child container differs");
    require(scene.containers[1].texture_refs == std::vector<std::string>{ref},
            "texture assignment differs");
    const auto& state=*scene.containers[1].texture_state;
    require(state.color_quality==2 && state.optimize==-1 && state.compression==2,
            "texture attachment settings lost signed/raw values");
    const videlicet::scene::Container::TextureState default_texture;
    require(default_texture.color_quality==1 && default_texture.optimize==0 && default_texture.compression==0,
            "texture attachment constructor defaults differ");
    require(scene.containers[1].texture_load_order==texture,"texture load order lost");
    const auto& embedded_tree=*scene.containers[1].embedded_image;
    require(embedded_tree.nodes.size()==8 && embedded_tree.nodes[1].group==7 &&
            embedded_tree.nodes[1].children==std::vector<std::size_t>{2} &&
            embedded_tree.nodes[2].subtype==0x48 && embedded_tree.nodes[3].parent==2 &&
            embedded_tree.nodes[3].raw==Bytes({0,0,0,0}),"embedded image tree lost or retained foreign node indexes");
    const auto subscene=videlicet::scene::read_subscene_image(embedded_tree);
    require(!videlicet::scene::read_dynamic_image(embedded_tree),"missing dynamic picture type invented");
    auto dynamic_picture=embedded_tree;
    add(dynamic_picture,1,7,0x12,Bytes{2,0,0,0});
    auto picture=videlicet::scene::read_dynamic_image(dynamic_picture);
    require(picture && picture->type==2 && picture->format==0 && picture->width_mode==4 && picture->height_mode==4 &&
            !picture->force_free_image_data_after_define,
            "dynamic picture load defaults differ");
    add(dynamic_picture,1,7,0x15,Bytes{8,0x19,0,0});
    add(dynamic_picture,1,7,0x16,Bytes{9,0,0,0});
    add(dynamic_picture,1,7,0x17,Bytes{7,0,0,0});
    add(dynamic_picture,2,7,0x16,Bytes{1,0,0,0}); // foreign subscene record
    const auto force_free_tag=add(dynamic_picture,1,7,0x62,Bytes{1});
    add(dynamic_picture,2,7,0x62,Bytes{0}); // foreign subscene record must not override
    picture=videlicet::scene::read_dynamic_image(dynamic_picture);
    require(picture && picture->format==0x1908 && picture->width_mode==9 && picture->height_mode==7 &&
            picture->force_free_image_data_after_define,
            "dynamic picture dimensions/ownership differ");
    auto malformed_flag=dynamic_picture;malformed_flag.nodes[force_free_tag].raw={1,0};
    bool flag_rejected=false;
    try {(void)videlicet::scene::read_dynamic_image(malformed_flag);}catch(const std::runtime_error&) {flag_rejected=true;}
    require(flag_rejected,"malformed picture force-free flag accepted");
    add(dynamic_picture,1,7,0x17,Bytes{1});
    bool picture_rejected=false;
    try {(void)videlicet::scene::read_dynamic_image(dynamic_picture);}catch(const std::runtime_error&) {picture_rejected=true;}
    require(picture_rejected,"truncated dynamic picture integer accepted");
    require(subscene && subscene->scene_type==3 && subscene->viewer==0 && subscene->camera==2 &&
            subscene->light==1 && subscene->update_mode==4 && subscene->always_visible && !subscene->draw_me,
            "dynamic image fields/defaults differ");
    auto empty_dynamic=embedded_tree;empty_dynamic.nodes[2].children.clear();
    const auto defaults=videlicet::scene::read_subscene_image(empty_dynamic);
    require(defaults && defaults->scene_type==0 && defaults->camera==1 && defaults->update_mode==0,
            "dynamic image load defaults replaced with constructor defaults");
    require(defaults->crop_mode==0 && defaults->crop_width==100 && defaults->crop_height==100 &&
            defaults->crop_x==0 && defaults->crop_y==0,"dynamic crop defaults differ");
    auto cropped_dynamic=empty_dynamic;
    add(cropped_dynamic,2,7,0x53,Bytes{2,0,0,0});
    unsigned crop_tag=0x54;
    for(float value:{75.0f,50.0f,-12.5f,25.0f}) {
        Bytes encoded;le32(encoded,std::bit_cast<std::uint32_t>(value));
        add(cropped_dynamic,2,7,crop_tag++,encoded);
    }
    const auto cropped=videlicet::scene::read_subscene_image(cropped_dynamic);
    require(cropped->crop_mode==2 && cropped->crop_width==75 && cropped->crop_height==50 &&
            cropped->crop_x==-12.5f && cropped->crop_y==25,"dynamic crop fields lost");
    cropped_dynamic.nodes.back().raw.pop_back();
    bool crop_rejected=false;
    try {(void)videlicet::scene::read_subscene_image(cropped_dynamic);} catch(const std::runtime_error&) {crop_rejected=true;}
    require(crop_rejected,"truncated dynamic crop float accepted");
    auto broken_dynamic=embedded_tree;broken_dynamic.nodes[4].raw={1};
    bool dynamic_rejected=false;
    try {(void)videlicet::scene::read_subscene_image(broken_dynamic);} catch(const std::runtime_error&) {dynamic_rejected=true;}
    require(dynamic_rejected,"truncated dynamic image integer accepted");
    require(state.type==3 && state.wrap==0x2900 && state.x==1 && state.y==2 &&
            state.rotation==30 && state.scale_x==4 && state.scale_y==5 &&
            state.center_x==6 && state.center_y==7,"texture block layout differs");
    require(state.quality==1 && state.resolution==0.25f && state.resolution_type==2 && state.sharpen==0.75f,
            "texture sampling fields lost");
    require(state.secondary_image==secondary && state.combine==1 && state.blend_factor==0.25f,
            "secondary image/combine fields lost");
    const videlicet::scene::Container::TextureState sampling_defaults;
    require(sampling_defaults.quality==3 && sampling_defaults.resolution_type==0 &&
            sampling_defaults.resolution==0 && sampling_defaults.sharpen==0,"texture sampling defaults differ");
    require(scene.containers[1].material_enabled && !scene.containers[1].reverse_rotation_order &&
            scene.containers[0].reverse_rotation_order,"rotation-order tag incorrectly controls material");
    require(scene.function_plugins.size()==2,"function plugin records lost");
    const auto& function=scene.function_plugins[0];
    require(function.parameter_channels.size()==2 && function.parameter_channels[0].name=="show_tile" &&
            function.parameter_channels[0].kind==8,"plugin integer animation binding lost");
    const auto& integer_lane=function.parameter_channels[0].channel;
    const auto& float_lane=function.parameter_channels[1];
    require(float_lane.name=="progress" && float_lane.kind==3 && float_lane.channel.keys.size()==2 &&
            float_lane.channel.keys[0].value[0]==-25.5f && float_lane.channel.keys[1].value[0]==125.5f &&
            float_lane.channel.keys[1].time==1,"plugin float units or key binding lost");
    require(integer_lane.loop && integer_lane.loop_count==99999 && !integer_lane.swing &&
            integer_lane.keys.size()==2 && integer_lane.keys[0].value==std::vector<float>{1} &&
            integer_lane.keys[1].value==std::vector<float>{30} && integer_lane.keys[1].time==1,
            "plugin integer key storage or loop flags differ");
    require(function.name=="DataText" && function.container==0 && function.stored_flag==7 &&
            function.has_animation && function.parameters.size()==9,"function identity/ownership differs");
    const auto& values=function.parameters;
    require(std::get<std::string>(values[0].value)=="TEMP" &&
            std::get<std::uint32_t>(values[1].value)==0xffffffff &&
            std::get<bool>(values[2].value) && std::get<float>(values[3].value)==0.5f &&
            std::get<std::string>(values[4].value)=="IMAGE*test" &&
            std::get<std::uint32_t>(values[5].value)==0x04030201 &&
            std::get<Bytes>(values[6].value)==Bytes({0xfe,0xff}) &&
            std::holds_alternative<std::monostate>(values[7].value) &&
            std::holds_alternative<std::monostate>(values[8].value),"typed function parameters differ");
    require(scene.function_plugins[1].name=="DataPool" && !scene.function_plugins[1].container,
            "scene plugin misattributed to container");
}

}  // namespace

void test_polygon() {
    videlicet::peak::File file;file.header.kind="Peak_Scene";
    videlicet::peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),container=add(tags,list,3,1);
    const auto geometry=add(tags,container,6,0);
    add(tags,geometry,2,0x15,Bytes{6,0,0,0});
    const auto polygon=add(tags,geometry,0x1b,0);
    add(tags,container,3,0x20,Bytes{1,0,0,0});
    const auto extrusion=add(tags,container,0x14,0);
    add(tags,extrusion,0x14,1,Bytes{0});
    add(tags,extrusion,0x14,8,Bytes{0,0,40,66}); // 42
    const auto path=add(tags,extrusion,0x14,5),spline3d=add(tags,path,0x16,0);
    add(tags,spline3d,0x16,7,Bytes{1});
    const auto anchor=add(tags,spline3d,0x16,3,Bytes{0,0,128,63,0,0,0,64,0,0,64,64});
    add(tags,anchor,0x16,4,Bytes{0,0,128,64,0,0,160,64,0,0,192,64});
    const auto handle3d=add(tags,anchor,0x16,6),handlefields=add(tags,handle3d,0x0e,0);
    add(tags,handlefields,0x0e,2,Bytes{0,0,0,63});
    const auto maximum=add(tags,polygon,0x1b,1,Bytes{0,0,0,0});
    const auto count=add(tags,maximum,0x1b,2,Bytes{2,0,0,0});
    for(unsigned i=0;i<2;++i) {
        const auto wrapper=add(tags,count,0x1b,3),spline=add(tags,wrapper,0x16,0x50);
        const auto style=add(tags,spline,0x16,0x54,Bytes{0x83,4,0,0});
        const auto state=add(tags,style,0x16,0x55,Bytes{3,8});
        const auto closeness=add(tags,state,0x16,0x53,Bytes{0,0,0,0,0,0,224,63});
        for(unsigned j=0;j<2;++j) {
            const auto point=add(tags,closeness,0x16,0x51);
            for(unsigned k=0;k<2;++k) {
                const auto handle=add(tags,point,0x16,0x58);
                Bytes weight;le32(weight,std::bit_cast<std::uint32_t>(float(k+1)*0.25f));
                const auto w=add(tags,handle,0x16,0x61,weight);
                Bytes position;le32(position,std::bit_cast<std::uint32_t>(float(k+10)));le32(position,0);
                add(tags,w,0x16,0x63,position);
            }
            const auto flags=add(tags,point,0x16,0x56,Bytes{255,255});
            Bytes xy;le32(xy,std::bit_cast<std::uint32_t>(float(i*10+j)));le32(xy,0);
            add(tags,flags,0x16,0x57,xy);
        }
    }
    auto scene=videlicet::scene::read(file,tags);
    require(scene.containers.size()==1 && scene.containers[0].polygon.has_value(),"polygon not decoded");
    require(scene.containers[0].extrusion_active && scene.containers[0].has_extrusion,"extrusion activation/object not retained");
    const auto& ex=*scene.containers[0].extrusion;
    require(!ex.backface && ex.bevel_size==42 && ex.shading_angle==30 && ex.bevel_back,"extrusion fields/defaults differ");
    require(ex.expert.points.size()==2 && ex.expert.points[1].position.z==-10 && !ex.expert.interpolate,
            "absent extrusion path constructor defaults differ");
    require(ex.simple.points.size()==1 && ex.simple.interpolate && ex.simple.points[0].position.z==3 &&
            ex.simple.points[0].control_left.y==5 && ex.simple.points[0].handle.left_weight==0.5f,
            "nested 3D extrusion path did not replace defaults");
    const auto& p=*scene.containers[0].polygon;
    require(p.max_splines==1 && p.declared_splines==2 && p.splines.size()==2,"polygon count/default clamp differs");
    require(p.splines[1].style==1155 && p.splines[1].state==2051 && p.splines[1].closeness==0.5,"spline field widths differ");
    const auto& point=p.splines[1].points[1];
    require(point.state==0xf8fb && point.position[0]==11 && point.handles.size()==2,"point ordering/state mask differs");
    require(point.handles[0].weight==0.25f && point.handles[1].weight==0.5f && point.handles[1].position[0]==11,
            "handle order or nested fields differ");
}

void test_material() {
    using namespace videlicet;
    peak::File file;file.header.type_id=5;
    peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,5,0);
    auto material=scene::read_material(file,tags);
    require(material.lit && material.color[0]==0.8f && material.coefficients.shininess==25.6f,"material defaults differ");
    Bytes rgb;for(float v:{0.1f,0.3f,0.7f}) le32(rgb,std::bit_cast<std::uint32_t>(v));
    add(tags,root,5,6,rgb);add(tags,root,5,8,Bytes{0});
    Bytes alpha;le32(alpha,std::bit_cast<std::uint32_t>(2.0f));add(tags,root,5,7,alpha);
    const auto animation=add(tags,root,0x0c,0x41);
    add(tags,animation,5,6,Bytes(12,0));
    material=scene::read_material(file,tags);
    require(!material.lit && material.animated && material.color==std::array<float,4>{0.1f,0.3f,0.7f,1},"material animation leaked into static defaults or alpha range differs");
    file.header.type_id=7;bool rejected=false;
    try {(void)scene::read_material(file,tags);}catch(const std::runtime_error&){rejected=true;}
    require(rejected,"nonmaterial accepted");
    file.header.kind="Peak_Scene";tags.nodes.clear();tags.nodes.emplace_back();
    const auto scene_root=add(tags,0,3,0),list=add(tags,scene_root,3,2),node=add(tags,list,3,1);
    add(tags,node,5,0);add(tags,node,3,8,pstr("MATERIAL*Palette/Blue"));
    auto scene=scene::read(file,tags);
    require(scene.containers[0].material_reference=="MATERIAL*Palette/Blue" && !scene.containers[0].color,"shared material did not replace embedded material");
    add(tags,node,5,0);scene=scene::read(file,tags);
    require(!scene.containers[0].material_reference && scene.containers[0].color.has_value(),"embedded material did not replace reference");
}

void test_alpha_keys() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";
    peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),node=add(tags,list,3,1);
    Bytes raw;le32(raw,std::bit_cast<std::uint32_t>(0.4f));
    const auto alpha=add(tags,node,9,0,raw),animation=add(tags,alpha,0x0c,0x48),channel=add(tags,animation,0x0c,3);
    add(tags,channel,0x0c,0x26,Bytes{1});add(tags,channel,0x0c,0x27,Bytes{1});add(tags,channel,0x0c,0x28,Bytes{3,0,0,0});
    for(float value:{0.25f,0.75f}) {
        const auto key=add(tags,channel,0x0c,0);Bytes scalar;le32(scalar,std::bit_cast<std::uint32_t>(value));
        const auto v=add(tags,key,0x0c,1,scalar);add(tags,v,0x0c,2,scalar);
        const auto handle=add(tags,v,0x0e,0);add(tags,handle,0x0e,2,scalar);
    }
    auto scene=scene::read(file,tags);const auto& modern=scene.containers[0].channels[0];
    require(modern.property==5 && modern.keys.size()==2 && modern.swing && modern.loop && modern.loop_count==3,"scalar channel structure differs");
    require(modern.keys[0].name.empty(),"unnamed scalar key must stay empty");
    // Parsed 0C1F payloads are raw strings, not nested length-prefixed strings.
    for(std::size_t i=0;i<tags.nodes.size();++i) {
        if(tags.nodes[i].group==0x0c && tags.nodes[i].subtype==0) {
            add(tags,i,0x0c,0x1f,Bytes{'E','n','d'});break;
        }
    }
    const auto named=scene::read(file,tags);
    require(named.containers[0].channels[0].keys[0].name=="End","scalar key name lost");
    require(modern.keys[1].time==0.75f && modern.keys[1].value==std::vector<float>{0.75f} && modern.keys[1].shape.left_weight==0.75f,"scalar key fields differ");
    tags.nodes[animation].subtype=0x19;scene=scene::read(file,tags);
    require(scene.containers[0].channels[0].keys[0].value[0]==25 && scene.containers[0].channels[0].keys[1].value[0]==75,"old alpha percent conversion differs");
}

void test_render_settings() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const Bytes unclosed_settings{0xfe,3,0,0xfe,3,2,0xfe,3,1,0xfe,0xfc,0xfe,0xfe,0xfc,0xfd,
        0xfe,3,0x18,0xfe,5,0,0xfe,0xfa,0xff,
        0xfe,3,0x22,1,0xfe,3,0x25,1,0,0,0,0xfe,0xfc,0xff};
    require(scene::read(file,peak::parse_tags(unclosed_settings)).mask_invert==1,
            "serialized scene settings with omitted scalar closes lost inversion");
    const auto root=add(tags,0,3,0);
    const auto list=add(tags,root,3,2);add(tags,list,3,1);
    const auto masked_container=tags.nodes[list].children.front();
    add(tags,masked_container,3,0x4d,Bytes{1,0,0,0});
    const auto wm=add(tags,masked_container,0x26,0);
    Bytes position;for(float v:{41.5f,35.0f}) le32(position,std::bit_cast<std::uint32_t>(v));
    const auto xy=add(tags,wm,0x26,1,position);
    Bytes dimensions;for(float v:{51.0f,6.3f}) le32(dimensions,std::bit_cast<std::uint32_t>(v));
    const auto size=add(tags,xy,0x26,2,dimensions);
    add(tags,size,0x26,3,Bytes{0,0,0,0});add(tags,size,0x26,5,Bytes{0});
    auto with_mask=scene::read(file,tags);
    const auto& decoded_mask=with_mask.containers[0].window_mask;
    require(with_mask.containers[0].window_mask_active && decoded_mask &&
        decoded_mask->x==41.5f && decoded_mask->y==35 && decoded_mask->width==51 &&
        decoded_mask->height==6.3f && !decoded_mask->inherit && !decoded_mask->animated,
        "nested window-mask settings were not decoded");
    auto decoded=scene::read(file,tags);
    require(decoded.enable_shadows==0 && scene::Scene{}.enable_shadows==1,"scene shadow load/constructor defaults differ");
    require(decoded.culling && decoded.zsort==0x10002 && decoded.depth_buffer_enabled && decoded.zsort_order_tolerance==0.0001f &&
            decoded.sort_priority==std::vector<std::uint32_t>{0,3,5},"scene render defaults differ");
    add(tags,root,3,0x45,Bytes{1,0,0,0});add(tags,root,3,0x46,Bytes{0});
    const auto culling=add(tags,root,3,0x22,Bytes{0});
    const auto inversion=add(tags,root,3,0x25,Bytes{0x81,1,0,0});
    const auto shadows=add(tags,root,3,0x39,Bytes{2,0,0,0});
    Bytes priorities;for(auto v:{2u,4u,5u,99u}) le32(priorities,v);
    add(tags,root,3,0x47,priorities);
    Bytes tolerance;le32(tolerance,std::bit_cast<std::uint32_t>(0.25f));add(tags,root,3,0x58,tolerance);
    decoded=scene::read(file,tags);
    require(decoded.mask_invert==0x181,"scene mask inversion lost stored bits");
    // Scalar records without closes wrap subsequent scene fields in real files.
    // Reparent inversion beneath culling, preserving serialized order.
    auto& root_children=tags.nodes[root].children;
    root_children.erase(std::remove(root_children.begin(),root_children.end(),inversion),root_children.end());
    tags.nodes[culling].children.push_back(inversion);tags.nodes[inversion].parent=culling;
    require(scene::read(file,tags).mask_invert==0x181,"nested scene mask inversion ignored");
    // A similarly named record inside a container must not override scene state.
    add(tags,tags.nodes[list].children.front(),3,0x25,Bytes{0xff,0,0,0});
    require(scene::read(file,tags).mask_invert==0x181,"container field leaked into scene settings");
    require(decoded.enable_shadows==2,"scene shadow flag lost noncanonical nonzero value");
    tags.nodes[shadows].raw={1};
    bool bad_shadow=false;try {(void)scene::read(file,tags);}catch(const std::runtime_error&) {bad_shadow=true;}
    require(bad_shadow,"truncated scene shadow integer accepted");
    tags.nodes[shadows].raw={2,0,0,0};
    tags.nodes[inversion].raw={1};
    bool bad_mask=false;try {(void)scene::read(file,tags);}catch(const std::runtime_error&) {bad_mask=true;}
    require(bad_mask,"truncated scene mask inversion accepted");
    tags.nodes[inversion].raw={0x81,1,0,0};
    require(!decoded.culling && decoded.zsort==0x10002 && !decoded.depth_buffer_enabled && decoded.zsort_order_tolerance==0.25f &&
            decoded.sort_priority==std::vector<std::uint32_t>{2,4,5},"scene render settings or terminator differ");
    const auto mode=add(tags,root,3,0x45,Bytes{3,0,2,0});
    require(scene::read(file,tags).zsort==0x20003,"authored packed sort mode lost");
    tags.nodes[mode].raw={1};
    bool rejected=false;try {(void)scene::read(file,tags);} catch(const std::runtime_error&) {rejected=true;}
    require(rejected,"truncated sort mode accepted");
    tags.nodes[mode].raw={2,0,1,0};tags.nodes[culling].raw={};rejected=false;
    try {(void)scene::read(file,tags);} catch(const std::runtime_error&) {rejected=true;}
    require(rejected,"empty culling boolean accepted");
}
void test_cache_records() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),parent=add(tags,list,3,1);
    add(tags,parent,3,0x15,Bytes{2,0,0,0});
    add(tags,parent,3,0x16,Bytes{0,0,0,0});
    const auto source=add(tags,parent,9,2,Bytes{0x81,1,0,0});
    add(tags,parent,9,3,Bytes{4,0,0,0});
    const auto nested=add(tags,list,3,3),child=add(tags,nested,3,1);
    add(tags,child,3,0x16,Bytes{1,0,0,0});add(tags,child,9,3,Bytes{0xff,0xff,0xff,0xff});
    const auto decoded=scene::read(file,tags);
    const auto& p=decoded.containers[0];const auto& c=decoded.containers[1];
    require(p.cache_source_active && !p.cache_target_active && p.cache_source_layer==0x181 && p.cache_target_layer==4,
            "cache ownership/flags/full stored bitsets differ");
    require(!c.cache_source_active && !c.cache_source_layer && c.cache_target_active && c.cache_target_layer==0xffffffffu,
            "cache records leaked from parent or lost raw bits");
    tags.nodes[source].raw={1};bool rejected=false;
    try {(void)scene::read(file,tags);}catch(const std::runtime_error&) {rejected=true;}
    require(rejected,"truncated cache layer accepted");
}

void test_geometry_data() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),node=add(tags,list,3,1);
    const auto geometry=add(tags,node,6,0),plugin=add(tags,geometry,2,0x1d);
    add(tags,plugin,2,0x1e,Bytes{'2','D','R','i','b','b','o','n'});
    const auto parameters=add(tags,plugin,2,0x1f);
    add(tags,parameters,2,0x20,Bytes{'d','a','t','a'});
    const auto type=add(tags,parameters,2,0x21,Bytes{17,0,0,0});
    const auto value=add(tags,parameters,2,0x71,Bytes{4,0,0,0,0,254,255,17});
    add(tags,parameters,2,0x20,Bytes{'e','m','p','t','y'});
    add(tags,parameters,2,0x21,Bytes{17,0,0,0});
    add(tags,parameters,2,0x71,Bytes{0,0,0,0});
    // A new name must not inherit the previous parameter's declared type.
    add(tags,parameters,2,0x20,Bytes{'u','n','t','y','p','e','d'});
    add(tags,parameters,2,0x71,Bytes{255,255,255,255});
    const auto decoded=scene::read(file,tags);
    const auto& data=decoded.containers[0].geometry_data;
    require(data.size()==2 && data.at("data")==Bytes{4,0,0,0,0,254,255,17} && data.at("empty")==Bytes{0,0,0,0},
            "geometry blob ownership, binary bytes or empty payload differ");
    require(decoded.containers[0].geometry_parameters.empty(),"blob coerced to geometry scalar");
    // Do not treat arbitrary bytes as a little-endian payload-only length.
    // Non-FE original loading has a different, self-inclusive size encoding.
    for(const auto& opaque:std::vector<Bytes>{{},{1,0,0},{5,0,0,0,1,2,3,4},{255,255,255,255}}) {
        tags.nodes[value].raw=opaque;
        require(scene::read(file,tags).containers[0].geometry_data.at("data")==opaque,
                "opaque geometry plugin data was interpreted or truncated");
    }
    tags.nodes[type].raw={1,0,0,0}; // mismatched value must not be interpreted as data
    require(!scene::read(file,tags).containers[0].geometry_data.contains("data"),"mismatched blob type accepted");
    add(tags,parameters,2,0x20,Bytes{'B','a','s','e','C','o','n','t','a','i','n','e','r'});
    add(tags,parameters,2,0x21,Bytes{11,0,0,0});
    add(tags,parameters,2,0x57,pstr("T0/1/2"));
    add(tags,parameters,2,0x20,Bytes{'t','e','x','t'});
    add(tags,parameters,2,0x21,Bytes{8,0,0,0});
    add(tags,parameters,2,0x3e,Bytes{'h','e','l','l','o'});
    const auto strings=scene::read(file,tags).containers[0].geometry_strings;
    require(strings.at("BaseContainer")=="T0/1/2" && strings.at("text")=="hello","geometry string/reference decoding");
}

void test_expert_wire_fields() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";
    peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0);
    const auto list=add(tags,root,3,2);
    const auto owner=add(tags,list,3,1);
    const auto expert=add(tags,owner,0x10,0);
    auto decoded=scene::read(file,tags);
    require(decoded.containers[0].expert.has_value(),"expert object missing");
    require(!decoded.containers[0].expert_active,"expert must default inactive");
    require(!decoded.containers[0].expert->backside && decoded.containers[0].expert->mirror==0,
            "expert face defaults differ");
    require(!decoded.containers[0].expert->twosided_lighting && decoded.containers[0].expert->shade_model==0x1d01,
            "expert lighting/shading defaults differ");
    require(!decoded.containers[0].expert->separate_specular,"expert separate-specular default differs");
    require(decoded.containers[0].expert->render_mode==1,"expert render-mode default differs");
    require(decoded.containers[0].expert->transparency_mode==0,"expert transparency-mode default differs");
    const auto active=add(tags,owner,3,0x1b,{2,0,0,0});
    require(!decoded.containers[0].expert->wireframe && !decoded.containers[0].expert->outline &&
            decoded.containers[0].expert->line_antialias && decoded.containers[0].expert->zbuffer_draw &&
            decoded.containers[0].expert->wireframe_width==1,"expert constructor defaults differ");
    const auto flag=add(tags,expert,0x10,1,{1});
    add(tags,expert,0x10,0x0b,{1});add(tags,expert,0x10,0x0f,{0});
    const auto depth_flag=add(tags,expert,0x10,0x0c,{0});
    const auto backside_flag=add(tags,expert,0x10,2,{2});
    const auto mirror_tag=add(tags,expert,0x10,0x0a,{0xff,0xff,0xff,0xff});
    const auto lighting_flag=add(tags,expert,0x10,7,{2});
    const auto specular_flag=add(tags,expert,0x10,0x11,{2});
    const auto render_tag=add(tags,expert,0x10,0x10,{5,0,0,0});
    const auto transparency_tag=add(tags,expert,0x10,0x12,{2,0,0,0});
    const auto shade_tag=add(tags,expert,0x10,0x13,{0,0x1d,0,0});
    Bytes width;le32(width,std::bit_cast<std::uint32_t>(2.5f));
    const auto width_tag=add(tags,expert,0x10,8,width);
    const auto animation=add(tags,expert,0x10,3);
    add(tags,animation,0x10,1,{0});add(tags,animation,0x10,8,{0,0,0,0});
    add(tags,animation,0x10,0x0c,{1});
    add(tags,animation,0x10,2,{0});add(tags,animation,0x10,0x0a,{0,0,0,0});
    add(tags,animation,0x10,7,{0});add(tags,animation,0x10,0x13,{1,0x1d,0,0});
    add(tags,animation,0x10,0x11,{0});
    add(tags,animation,0x10,0x10,{0,0,0,0});
    add(tags,animation,0x10,0x12,{1,0,0,0});
    const auto sibling=add(tags,list,3,1);(void)sibling;
    decoded=scene::read(file,tags);
    const auto& state=*decoded.containers[0].expert;
    require(decoded.containers[0].expert_active && !decoded.containers[1].expert_active,
            "expert activation decoding or ownership differs");
    require(state.wireframe && state.outline && !state.line_antialias && !state.zbuffer_draw && state.wireframe_width==2.5f,
            "expert fields or animation ownership differ");
    require(!decoded.containers[1].expert,"expert fields leaked to sibling");
    require(state.backside && state.mirror==-1,"expert face fields or animation ownership differ");
    require(state.twosided_lighting && state.shade_model==0x1d00,"expert lighting/shading fields or animation ownership differ");
    require(state.separate_specular,"expert separate specular field or animation ownership differs");
    require(state.render_mode==5,"expert render mode field or animation ownership differs");
    require(state.transparency_mode==2,"expert transparency mode or animation ownership differs");
    for(auto mode:{0u,1u,2u,3u,0xffffffffu}) for(bool cap2:{false,true}) for(bool cap18:{false,true}) {
        auto probe=state;probe.transparency_mode=mode;
        require(probe.transparency_mask(cap2,cap18)==(mode==1 || (mode==2 && cap2 && !cap18)),
                "effective expert transparency mode differs");
    }
    auto nonzero=tags;nonzero.nodes[depth_flag].raw={2};
    require(scene::read(file,nonzero).containers[0].expert->zbuffer_draw,"nonzero expert depth flag not normalized");
    for(auto index:{flag,width_tag,active,depth_flag,backside_flag,mirror_tag,lighting_flag,shade_tag,specular_flag,render_tag,transparency_tag}) {
        auto broken=tags;broken.nodes[index].raw.clear();bool rejected=false;
        try {(void)scene::read(file,broken);}catch(const std::runtime_error&) {rejected=true;}
        require(rejected,"truncated expert field accepted");
    }
}

// Real scenes (for example the Azul ForecastMetroMap GeoReferenceMap) store the EXPERT
// record as a chain 10:1 > 10:8 > 10:b > ... because its unclosed leaves nest the next
// field. EXPERT::Load reads one flat stream, so every chained field must be honored --
// in particular zbuffer_draw=0, which the whole map subtree inherits.
void test_expert_chained_fields() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";
    peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0);
    const auto list=add(tags,root,3,2);
    const auto owner=add(tags,list,3,1);
    const auto expert=add(tags,owner,0x10,0);
    Bytes width;le32(width,std::bit_cast<std::uint32_t>(2.5f));
    auto link=add(tags,expert,0x10,1,{0});           // wireframe (first field, a direct child)
    link=add(tags,link,0x10,8,width);                // wireframe width, nested in the previous leaf
    link=add(tags,link,0x10,0x0b,{1});               // outline
    link=add(tags,link,0x10,2,{1});                  // backside
    link=add(tags,link,0x10,0x0c,{0});               // zbuffer_draw = 0
    link=add(tags,link,0x10,0x0f,{0});               // line antialias off
    link=add(tags,link,0x10,0x10,{5,0,0,0});         // render mode
    // A payload-less group-0x10 container reached through the chain is not a field.
    const auto container=add(tags,link,0x10,7);
    add(tags,container,0x0c,0x0a);
    const auto decoded=scene::read(file,tags);
    const auto& state=*decoded.containers[0].expert;
    require(!state.wireframe && state.outline && state.backside && !state.zbuffer_draw,
            "chained expert flags were not read");
    require(!state.line_antialias && state.render_mode==5 && state.wireframe_width==2.5f,
            "chained expert scalar fields were not read");
    require(!state.twosided_lighting,"payload-less 10:7 container was read as the lighting flag");
}

// KEY::Save 005AF5A0 leaves the marks 0904..090A unclosed, so a real scene stores the record as the chain
// 9:4 > 9:5 > 9:6 > 9:7 > 9:8 > 9:a (> 0c:4c). The loader used to read only the first direct child, so the render mode
// (and every other field) came back as the defaults (docs/SCENE_EDIT_EVIDENCE.md, step 0).
void test_key_chained_fields() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),owner=add(tags,list,3,1);
    const auto key=add(tags,owner,9,1);
    Bytes alpha;le32(alpha,std::bit_cast<std::uint32_t>(0.25f));
    auto link=add(tags,key,9,4,{0});                 // draw rgb off (first field, a direct child)
    link=add(tags,link,9,5,{0});                     // draw key off
    link=add(tags,link,9,6,{0});                     // automatic alpha off
    link=add(tags,link,9,7,alpha);
    link=add(tags,link,9,8,{1});                     // alpha as key only
    link=add(tags,link,9,0x0a,{3,0,0,0});            // render mode 3
    const auto animation=add(tags,link,0x0c,0x4c);   // AN_KEY nests below the last mark
    add(tags,animation,9,4,{1});                     // must not leak into the key fields
    const auto decoded=scene::read(file,tags);
    const auto& state=*decoded.containers[0].key;
    require(!state.draw_rgb && !state.draw_key && !state.automatic_alpha && state.alpha_as_key_only,"chained key flags were not read");
    require(state.alpha==0.25f && state.render_mode==3,"chained key alpha / render mode were not read");
    require(state.has_animation,"key animation nested below the chain was not seen");
}

// Rendercamera::Save 0061EB00 leaves the mark D0D unclosed, so D0E, D11, D12 and D19..D1F nest below it. The loader used to read
// only the direct children and lost the ortho bounds (D19) and the external flag (D0E).
void test_camera_chained_fields() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0);
    add(tags,add(tags,root,3,2),3,1);
    const auto slot=add(tags,root,3,0x1c,Bytes{1,0,0,0});
    const auto camera=add(tags,slot,0x0d,0);
    Bytes position;
    for(float v:{1.0f,2.0f,3.0f}) le32(position,std::bit_cast<std::uint32_t>(v));
    add(tags,camera,4,1,position);
    const auto direction=add(tags,camera,0x0d,8);
    add(tags,direction,4,1,Bytes(12,0x11));          // the D08 direction block holds its own 4:1: not the position
    auto link=add(tags,camera,0x0d,0x0d,{2,0,0,0});  // projection = 2, unclosed mark
    link=add(tags,link,0x0d,0x0e,{1});               // external camera
    link=add(tags,link,0x0d,0x11,{1});
    Bytes ortho;
    for(float v:{-100.0f,200.0f,-300.0f,400.0f}) le32(ortho,std::bit_cast<std::uint32_t>(v));
    link=add(tags,link,0x0d,0x19,ortho);
    add(tags,link,0x0d,0x1a,{0});
    const auto decoded=scene::read(file,tags);
    require(decoded.cameras.size()>=2,"chained camera slot missing");
    const auto& read=decoded.cameras[1];
    require(read.projection==2 && read.use_external,"chained camera projection / external flag were not read");
    require(read.ortho_bounds==std::array<float,4>{-100,200,-300,400},"chained camera ortho bounds were not read");
    require(read.position.x==1.0f && read.position.y==2.0f && read.position.z==3.0f,"camera position taken from the direction block");
}

void test_key_state() {
    using namespace videlicet;
    require(scene::Container::KeyState{}.render_mode==1,"new key must default BLEND");
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),owner=add(tags,list,3,1);
    const auto key=add(tags,owner,9,1);
    auto decoded=scene::read(file,tags);
    const auto defaults=*decoded.containers[0].key;
    require(!decoded.containers[0].key_active && defaults.draw_rgb && defaults.draw_key && defaults.automatic_alpha &&
            !defaults.alpha_as_key_only && defaults.alpha==1 && defaults.render_mode==0,"loaded key defaults differ");
    const auto active=add(tags,owner,3,0x0d,{2,0,0,0});
    const auto rgb=add(tags,key,9,4,{0});add(tags,key,9,5,{0});add(tags,key,9,6,{0});add(tags,key,9,8,{2});
    Bytes alpha;le32(alpha,std::bit_cast<std::uint32_t>(0.25f));
    const auto amount=add(tags,key,9,7,alpha),mode=add(tags,key,9,0x0a,{3,0,0,0});
    const auto animation=add(tags,key,0x0c,0x4c);add(tags,animation,9,4,{1});
    add(tags,list,3,1);decoded=scene::read(file,tags);
    const auto state=*decoded.containers[0].key;
    require(decoded.containers[0].key_active && !state.draw_rgb && !state.draw_key && !state.automatic_alpha &&
            state.alpha_as_key_only && state.alpha==0.25f && state.render_mode==3 && state.has_animation,
            "key fields or animation ownership differ");
    require(!decoded.containers[1].key && !decoded.containers[1].key_active,"key leaked to sibling");
    for(auto index:{active,rgb,amount,mode}) {
        auto broken=tags;broken.nodes[index].raw.clear();bool rejected=false;
        try {(void)scene::read(file,broken);}catch(const std::runtime_error&) {rejected=true;}
        require(rejected,"truncated key field accepted");
    }
}

void test_scene_auto_key() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0);
    const auto list=add(tags,root,3,2);add(tags,list,3,1);
    auto decoded=scene::read(file,tags);
    require(!decoded.use_auto_key && decoded.auto_key_position.z==0 && !decoded.auto_key_position_animated,
            "scene auto-key defaults differ");
    const auto flag=add(tags,root,3,0x28,{2}),group=add(tags,root,3,0x29);
    Bytes value;for(float v:{1.0f,2.0f,-30.0f}) le32(value,std::bit_cast<std::uint32_t>(v));
    const auto position=add(tags,group,4,1,value);
    const auto animation=add(tags,position,0x0c,0x11);add(tags,animation,4,1,Bytes(12,0));
    decoded=scene::read(file,tags);
    require(decoded.use_auto_key && decoded.auto_key_position.x==1 && decoded.auto_key_position.y==2 &&
            decoded.auto_key_position.z==-30 && decoded.auto_key_position_animated,
            "auto-key position/animation ownership differs");
    for(auto index:{flag,position}) {
        auto broken=tags;broken.nodes[index].raw.clear();bool rejected=false;
        try {(void)scene::read(file,broken);}catch(const std::runtime_error&) {rejected=true;}
        require(rejected,"truncated auto-key field accepted");
    }
}

void test_scaling_keys() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),container=add(tags,list,3,1);
    const auto transform=add(tags,container,4,0);
    const auto floats=[](std::initializer_list<float> values) {
        Bytes out;for(float value:values) le32(out,std::bit_cast<std::uint32_t>(value));return out;
    };
    const auto scaling=add(tags,transform,4,3,floats({1,1,1}));
    const auto wrapper=add(tags,scaling,0x0c,0x2c),channel=add(tags,wrapper,0x0c,0x2a);
    add(tags,channel,0x0c,0x26,{1});add(tags,channel,0x0c,0x27,{1});add(tags,channel,0x0c,0x28,{2,0,0,0});
    for(float time:{0.25f,0.75f}) {
        const auto key=add(tags,channel,0x0c,0x2b);
        add(tags,key,4,3,floats({1,time,2}));add(tags,key,0x0c,2,floats({time}));
        add(tags,key,0x0c,0x1f,Bytes{'S','c','a','l','e'});
        const auto shape=add(tags,key,0x0e,0);add(tags,shape,0x0e,2,floats({0.3f}));
    }
    const auto scene=scene::read(file,tags);
    require(scene.containers.size()==1 && scene.containers[0].channels.size()==1,"scaling wrapper not decoded");
    const auto& c=scene.containers[0].channels[0];
    require(c.property==3 && c.keys.size()==2 && c.swing && c.loop && c.loop_count==2,"scaling channel metadata lost");
    require(c.keys[0].value==std::vector<float>{1,0.25f,2} && c.keys[1].time==0.75f &&
            c.keys[0].name=="Scale" && c.keys[0].shape.left_weight==0.3f,"scaling key fields lost");
}

// Azul Main NowWeatherAnimation: the animated rotation lane is 0C:33 -> 0C:32 -> 0C:31
// with 4:2 Euler values; the static 4:2 Vec3 only stores the last pose (180 degrees).
void test_rotation_keys() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),container=add(tags,list,3,1);
    const auto transform=add(tags,container,4,0);
    const auto floats=[](std::initializer_list<float> values) {
        Bytes out;for(float value:values) le32(out,std::bit_cast<std::uint32_t>(value));return out;
    };
    const auto rotation=add(tags,transform,4,2,floats({180,0,0}));
    const auto wrapper=add(tags,rotation,0x0c,0x33),channel=add(tags,wrapper,0x0c,0x32);
    add(tags,channel,0x0c,0x26,{0});add(tags,channel,0x0c,0x27,{0});add(tags,channel,0x0c,0x28,{2,0,0,0});
    for(float time:{2.0f,2.5f}) {
        const auto key=add(tags,channel,0x0c,0x31);
        add(tags,key,4,2,floats({time==2.0f?0.0f:180.0f,0,0}));add(tags,key,0x0c,2,floats({time}));
        const auto shape=add(tags,key,0x0e,0);add(tags,shape,0x0e,2,floats({0.3f}));
    }
    const auto scene=scene::read(file,tags);
    require(scene.containers.size()==1 && scene.containers[0].channels.size()==1,"rotation wrapper not decoded");
    const auto& c=scene.containers[0].channels[0];
    require(c.property==2 && c.keys.size()==2 && !c.runtime_fed,"rotation channel metadata lost");
    require(c.keys[0].value==std::vector<float>{0,0,0} && c.keys[1].value==std::vector<float>{180,0,0} &&
            c.keys[1].time==2.5f && c.keys[0].shape.left_weight==0.3f,"rotation key fields lost");
    require(scene.containers[0].transform.rotation && scene.containers[0].transform.rotation->x==180,"static rotation lost");
}

void test_camera_fov_load() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";
    peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),slot=add(tags,root,3,0x1c,Bytes{0,0,0,0});
    const auto list=add(tags,root,3,2);add(tags,list,3,1);
    const auto camera=add(tags,slot,13,0);
    const auto fov=add(tags,camera,13,3,Bytes{0,0,0,0});
    for(float value:{-1.f,0.f,0.0009f,0.001f,45.f,179.998f,179.999f,180.f,
                     std::numeric_limits<float>::infinity(),-std::numeric_limits<float>::infinity()}) {
        tags.nodes[fov].raw.clear();le32(tags.nodes[fov].raw,std::bit_cast<std::uint32_t>(value));
        const auto expected=value<0.001 || value>179.999?45.f:value;
        require(scene::read(file,tags).cameras[0].fovy==expected,"native camera FOV reset differs");
    }
    tags.nodes[fov].raw.clear();le32(tags.nodes[fov].raw,std::bit_cast<std::uint32_t>(std::numeric_limits<float>::quiet_NaN()));
    require(std::isnan(scene::read(file,tags).cameras[0].fovy),"loader must preserve NaN for render validation");
}

void test_georeference_retention() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),owner=add(tags,list,3,1);
    // The same token in scene scope must not be assigned to a container.
    add(tags,root,0x23,0);
    const auto georef=add(tags,owner,0x23,0),projection=add(tags,georef,0x25,0);
    const auto field=add(tags,projection,0x25,6,Bytes{1,2,3,0xfe,5});
    add(tags,owner,3,0x54,Bytes{0,0,0,0});
    const auto s=scene::read(file,tags);
    require(s.containers[0].georeference && s.containers[0].georeference_active==false,"container georef/gate lost");
    const auto& g=*s.containers[0].georeference;
    require(g.type==3 && g.serialized.nodes.size()==4,"georef type/subtree differs");
    require(g.serialized.nodes[1].parent==0 && g.serialized.nodes[2].parent==1 &&
        g.serialized.nodes[3].parent==2 && g.serialized.nodes[3].raw==tags.nodes[field].raw,"georef ownership/payload lost");
    tags.nodes[field].raw.clear();require(g.serialized.nodes[3].raw.size()==5,"georef retained source lifetime");
    for(const auto [token,type]:std::vector<std::pair<unsigned,unsigned>>{{0x2a01,1},{0x2a00,2},{0x2500,3},
            {0x2400,4},{0x2700,5},{0x2a0c,6},{0x2a10,7},{0x2a1c,8},{0xeeee,0}}) {
        tags.nodes[projection].group=token>>8;tags.nodes[projection].subtype=token&255;
        require(scene::read_georeference(tags,georef).type==type,"georef native type classification differs");
    }
}

void test_texture_reference_presence() {
    using namespace videlicet;
    peak::File file;file.header.kind="Peak_Scene";peak::TagTree tags;tags.nodes.emplace_back();
    const auto root=add(tags,0,3,0),list=add(tags,root,3,2),owner=add(tags,list,3,1);
    const auto texture=add(tags,owner,0x0a,0);
    require(scene::read(file,tags).containers[0].texture_refs.empty(),"absent texture reference fabricated");
    const auto ref=add(tags,texture,0x0a,5);
    require(scene::read(file,tags).containers[0].texture_refs==std::vector<std::string>{""},
            "empty primary texture reference confused with absence");
    for(const std::string name:{"#8409","#","#text","IMAGE*map"}) {
        tags.nodes[ref].raw.assign(name.begin(),name.end());
        require(scene::read(file,tags).containers[0].texture_refs==std::vector<std::string>{name},
                "saved texture reference spelling lost");
    }
}

int main() {
    try {
        test_container_graph();
        test_camera_fov_load();
        test_georeference_retention();
        test_texture_reference_presence();
        test_scaling_keys();
        test_rotation_keys();
        test_polygon();
        test_material();
        test_alpha_keys();
        test_render_settings();
        test_cache_records();
        test_geometry_data();
        test_expert_wire_fields();
        test_expert_chained_fields();
        test_key_chained_fields();
        test_camera_chained_fields();
        test_key_state();
        test_scene_auto_key();
        std::cout << "Scene graph tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

#include "videlicet/scene.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace videlicet::scene {
namespace {

bool tag(const peak::TagNode& node, std::uint8_t group, std::uint8_t subtype) {
    return node.group == group && node.subtype == subtype;
}

std::uint32_t le32(const std::vector<std::uint8_t>& raw) {
    if (raw.size() < 4) throw std::runtime_error("truncated scene integer");
    return static_cast<std::uint32_t>(raw[0]) |
           (static_cast<std::uint32_t>(raw[1]) << 8) |
           (static_cast<std::uint32_t>(raw[2]) << 16) |
           (static_cast<std::uint32_t>(raw[3]) << 24);
}

std::uint32_t le32(const std::vector<std::uint8_t>& raw, std::size_t offset) {
    if (offset > raw.size() || raw.size() - offset < 4) {
        throw std::runtime_error("truncated scene integer");
    }
    return static_cast<std::uint32_t>(raw[offset]) |
           (static_cast<std::uint32_t>(raw[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(raw[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(raw[offset + 3]) << 24);
}

float f32(const std::vector<std::uint8_t>& raw, std::size_t offset = 0) {
    if (offset > raw.size() || raw.size() - offset < 4) throw std::runtime_error("truncated scene float");
    const auto bits = static_cast<std::uint32_t>(raw[offset]) |
                      (static_cast<std::uint32_t>(raw[offset + 1]) << 8) |
                      (static_cast<std::uint32_t>(raw[offset + 2]) << 16) |
                      (static_cast<std::uint32_t>(raw[offset + 3]) << 24);
    return std::bit_cast<float>(bits);
}

Vec3 vec3(const std::vector<std::uint8_t>& raw) {
    if (raw.size() != 12) throw std::runtime_error("invalid scene vector length");
    return {f32(raw, 0), f32(raw, 4), f32(raw, 8)};
}

std::string pstr(const std::vector<std::uint8_t>& raw) {
    const auto length = le32(raw);
    if (length > raw.size() - 4) throw std::runtime_error("truncated scene string");
    return {reinterpret_cast<const char*>(raw.data() + 4), length};
}

std::string leaf_string(const peak::TagNode& node) {
    return {reinterpret_cast<const char*>(node.raw.data()), node.raw.size()};
}

BezierHandle read_handle(const peak::TagTree& tags, std::size_t index) {
    BezierHandle handle;
    for (const auto child : tags.nodes[index].children) {
        const auto& node = tags.nodes[child];
        if (node.group != 0x0e) continue;
        switch (node.subtype) {
            case 1: handle.left_angle = f32(node.raw); break;
            case 2: handle.left_weight = f32(node.raw); break;
            case 3: handle.left_mode = le32(node.raw); break;
            case 4: handle.right_angle = f32(node.raw); break;
            case 5: handle.right_weight = f32(node.raw); break;
            case 6: handle.right_mode = le32(node.raw); break;
            case 7: handle.extra = le32(node.raw); break;
            default: break;
        }
    }
    return handle;
}

Container::Extrusion read_extrusion(const peak::TagTree& tags,std::size_t index) {
    Container::Extrusion result;
    const auto boolean=[](const auto& raw) {
        if(raw.size()!=1) throw std::runtime_error("invalid extrusion boolean");
        return raw[0]!=0;
    };
    const auto path=[&](std::size_t root,Container::Extrusion::Path& out) {
        out.points.clear();
        const auto scan=[&](auto&& self,std::size_t i)->void {
            const auto& n=tags.nodes[i];
            if(n.group==0x16) switch(n.subtype) {
                case 1:out.closed=boolean(n.raw);break;
                case 2:out.closeness=f32(n.raw);break;
                case 3:out.points.emplace_back();out.points.back().position=vec3(n.raw);break;
                case 4:case 5:
                    if(out.points.empty()) throw std::runtime_error("extrusion control before anchor");
                    (n.subtype==4?out.points.back().control_left:out.points.back().control_right)=vec3(n.raw);break;
                case 7:out.interpolate=boolean(n.raw);break;
            }
            if(n.group==0x0e && n.subtype>=1 && n.subtype<=7) {
                if(out.points.empty()) throw std::runtime_error("extrusion handle before anchor");
                auto& h=out.points.back().handle;
                switch(n.subtype) {
                    case 1:h.left_angle=f32(n.raw);break;
                    case 2:h.left_weight=f32(n.raw);break;
                    case 3:h.left_mode=le32(n.raw);break;
                    case 4:h.right_angle=f32(n.raw);break;
                    case 5:h.right_weight=f32(n.raw);break;
                    case 6:h.right_mode=le32(n.raw);break;
                    case 7:h.extra=le32(n.raw);break;
                }
            }
            for(auto child:n.children) self(self,child);
        };
        scan(scan,root);
    };
    const auto scan=[&](auto&& self,std::size_t i)->void {
        const auto& n=tags.nodes[i];
        if(n.group==0x14) switch(n.subtype) {
            case 1:result.backface=boolean(n.raw);break;
            case 2:result.follow_path=boolean(n.raw);break;
            case 3:result.shading_angle=f32(n.raw);break;
            case 4:path(i,result.expert);return;
            case 5:path(i,result.simple);return;
            case 6:result.expert_mode=boolean(n.raw);break;
            case 7:result.bevel_type=le32(n.raw);break;
            case 8:result.bevel_size=f32(n.raw);break;
            case 9:result.bevel_back=boolean(n.raw);break;
            case 10:result.bevel_closeness=f32(n.raw);break;
        }
        for(auto child:n.children) self(self,child);
    };
    scan(scan,index);return result;
}

void read_key_handles(const peak::TagTree& tags, std::size_t index, Keyframe& key) {
    const auto& node = tags.nodes[index];
    if (tag(node, 0x0c, 0x21) && !node.raw.empty()) key.time_locked = node.raw[0];
    if (tag(node, 0x0c, 0x1f)) key.name = leaf_string(node);
    if (tag(node, 0x0c, 0x2f) && !node.raw.empty()) key.speed_enabled = node.raw[0];
    if (tag(node, 0x0c, 0x2d) || tag(node, 0x0c, 0x2e)) {
        for (const auto child : node.children) {
            if (tag(tags.nodes[child], 0x0e, 0x00)) {
                if (node.subtype == 0x2d) key.shape = read_handle(tags, child);
                else key.speed = read_handle(tags, child);
                key.has_easing = true;
            }
        }
    }
    for (const auto child : node.children) read_key_handles(tags, child, key);
}

std::optional<Channel> read_channel(const peak::TagTree& tags,
                                    std::size_t property_index) {
    Channel channel;
    channel.property = tags.nodes[property_index].subtype;
    bool has_header = false;
    for (const auto channel_index : tags.nodes[property_index].children) {
        if (!tag(tags.nodes[channel_index], 0x0c, 0x11)) continue;
        has_header = true;
        for (const auto header_index : tags.nodes[channel_index].children) {
            if (!tag(tags.nodes[header_index], 0x0c, 0x0f)) continue;
            for (const auto key_index : tags.nodes[header_index].children) {
                const auto& header = tags.nodes[key_index];
                if (tag(header, 0x0c, 0x26) && !header.raw.empty()) channel.swing = header.raw[0] != 0;
                if (tag(header, 0x0c, 0x27) && !header.raw.empty()) channel.loop = header.raw[0] != 0;
                if (tag(header, 0x0c, 0x28)) channel.loop_count = le32(header.raw);
                if (!tag(tags.nodes[key_index], 0x0c, 0x10)) continue;
                for (const auto value_index : tags.nodes[key_index].children) {
                    const auto& value = tags.nodes[value_index];
                    if (!tag(value, 0x0c, 0x01) || value.raw.empty() ||
                        value.raw.size() % 4 != 0) continue;
                    Keyframe key;
                    read_key_handles(tags, key_index, key);
                    for (std::size_t offset = 0; offset < value.raw.size(); offset += 4) {
                        key.value.push_back(f32(value.raw, offset));
                    }
                    bool has_time = false;
                    for (const auto leaf_index : value.children) {
                        const auto& leaf = tags.nodes[leaf_index];
                        if (tag(leaf, 0x0c, 0x02) && leaf.raw.size() == 4) {
                            key.time = f32(leaf.raw);
                            has_time = true;
                        } else if (tag(leaf, 0x0e, 0x00) || tag(leaf, 0x0c, 0x21)) {
                            key.has_easing = true;
                        }
                    }
                    if (has_time) channel.keys.push_back(std::move(key));
                }
            }
        }
    }
    if (!has_header) return std::nullopt;
    std::stable_sort(channel.keys.begin(), channel.keys.end(),
                     [](const Keyframe& a, const Keyframe& b) {
                         return a.time < b.time;
                     });
    channel.runtime_fed = channel.keys.empty();
    return channel;
}

Channel read_scalar_channel(const peak::TagTree& tags,std::size_t index,bool old_style,std::uint8_t key_tag=0) {
    Channel channel;channel.property=5;
    const auto scan=[&](auto&& self,std::size_t at)->void {
        const auto& node=tags.nodes[at];
        if(tag(node,0x0c,key_tag)) {
            Keyframe key;key.value={0};
            const auto fields=[&](auto&& visit,std::size_t i)->void {
                const auto& n=tags.nodes[i];
                if(tag(n,0x0c,1)) key.value[0]=f32(n.raw);
                if(tag(n,0x0c,2)) key.time=f32(n.raw);
                if(tag(n,0x0c,0x1f)) key.name=leaf_string(n);
                if(tag(n,0x0e,0)) {key.shape=read_handle(tags,i);key.has_easing=true;return;}
                for(auto child:n.children) visit(visit,child);
            };
            fields(fields,at);
            if(old_style) key.value[0]*=100.0f;
            channel.keys.push_back(std::move(key));return;
        }
        if(tag(node,0x0c,0x26) && !node.raw.empty()) channel.swing=node.raw[0]!=0;
        if(tag(node,0x0c,0x27) && !node.raw.empty()) channel.loop=node.raw[0]!=0;
        if(tag(node,0x0c,0x28)) channel.loop_count=le32(node.raw);
        for(auto child:node.children) self(self,child);
    };
    scan(scan,index);channel.runtime_fed=channel.keys.empty();return channel;
}

// 4:3 scaling track: the animated scaling channel uses its own grammar
// (0C:2C -> 0C:2A -> 0C:2B key records), not the 0C:11 position-channel
// wrapper. Each 0C:2B key carries a 4:3 Vec3 value, an E:0 Bezier shape,
// a 0C:2 time and a 0C:1F name. Keys fully express the scale, including
// the components of the static Vec3 (measured on IntroPage: the mask bar's
// keys end at its exact static 0.997/0.671/1.521).
//
// The animated rotation channel uses the same shape with its own tag ids:
// 0C:33 wrapper -> 0C:32 list -> 0C:31 key records, each carrying a 4:2 Euler
// Vec3, an E:0 Bezier shape, a 0C:2 time and a 0C:34/35/1F name. Measured on
// Azul Main NowWeatherAnimation: the info tiles' rotation X is keyed 0 -> 180
// over 2.0167..2.3167 s beside their alpha fade (the static 4:2 Vec3 stores only
// the final 180 pose), so the unparsed lane rendered every tile upside down.
void read_vec3_channel(const peak::TagTree& tags, std::size_t track, Container& out,
                       std::uint8_t wrapper_subtype, std::uint8_t list_subtype,
                       std::uint8_t key_subtype, std::uint8_t value_subtype, std::uint8_t property) {
    for (const auto wrapper_index : tags.nodes[track].children) {
        if (!tag(tags.nodes[wrapper_index], 0x0c, wrapper_subtype)) continue;
        for (const auto list_index : tags.nodes[wrapper_index].children) {
            if (!tag(tags.nodes[list_index], 0x0c, list_subtype)) continue;
            Channel channel;
            channel.property = property;
            for (const auto item_index : tags.nodes[list_index].children) {
                const auto& item = tags.nodes[item_index];
                if (tag(item, 0x0c, 0x26) && !item.raw.empty()) channel.swing = item.raw[0] != 0;
                else if (tag(item, 0x0c, 0x27) && !item.raw.empty()) channel.loop = item.raw[0] != 0;
                else if (tag(item, 0x0c, 0x28) && item.raw.size() >= 4) channel.loop_count = le32(item.raw);
                else if (tag(item, 0x0c, key_subtype)) {
                    Keyframe key;
                    bool has_value = false, has_time = false;
                    for (const auto field_index : item.children) {
                        const auto& field = tags.nodes[field_index];
                        if (field.group == 0x04 && field.subtype == value_subtype && field.raw.size() >= 12) {
                            key.value = {f32(field.raw), f32(field.raw, 4), f32(field.raw, 8)};
                            has_value = true;
                        } else if (tag(field, 0x0c, 0x02) && field.raw.size() >= 4) {
                            key.time = f32(field.raw);
                            has_time = true;
                        } else if (tag(field, 0x0c, 0x1f)) {
                            key.name = leaf_string(field);
                        } else if (tag(field, 0x0c, 0x34) && field.raw.size() >= 4) {
                            // AN_KEY_ROTATE::Save 0044EE00: 0C:34 extra spins, then 0C:35 interpolation (1 = QUATERNION), which the tag tree nests below 0C:34
                            key.extra_spins = le32(field.raw);
                            for (const auto next : field.children)
                                if (tag(tags.nodes[next], 0x0c, 0x35) && tags.nodes[next].raw.size() >= 4) key.interpolation = le32(tags.nodes[next].raw);
                        } else if (tag(field, 0x0c, 0x35) && field.raw.size() >= 4) {
                            key.interpolation = le32(field.raw);
                        } else if (tag(field, 0x0e, 0x00)) {
                            key.shape = read_handle(tags, field_index);
                            key.has_easing = true;
                        }
                    }
                    if (has_value && has_time) channel.keys.push_back(std::move(key));
                }
            }
            std::stable_sort(channel.keys.begin(), channel.keys.end(),
                             [](const Keyframe& a, const Keyframe& b) { return a.time < b.time; });
            channel.runtime_fed = channel.keys.empty();
            out.channels.push_back(std::move(channel));
        }
    }
}

void read_transform(const peak::TagTree& tags, std::size_t index,
                    Container& out) {
    for (const auto child_index : tags.nodes[index].children) {
        const auto& child = tags.nodes[child_index];
        if (child.group != 0x04) continue;
        switch (child.subtype) {
            case 0x01: out.transform.position = vec3(child.raw); break;
            case 0x02: out.transform.rotation = vec3(child.raw); break;
            case 0x03: out.transform.scaling = vec3(child.raw); break;
            case 0x04: out.transform.center = vec3(child.raw); break;
            case 0x08: out.transform.geometry_slot = le32(child.raw); break;
            case 0x09: out.transform.material_slot = le32(child.raw); break;
            default: break;
        }
        if (child.subtype == 1 || child.subtype == 2 || child.subtype == 3) {
            if (auto channel = read_channel(tags, child_index)) {
                out.channels.push_back(std::move(*channel));
            }
        }
        if (child.subtype == 3) read_vec3_channel(tags, child_index, out, 0x2c, 0x2a, 0x2b, 0x03, 3);
        if (child.subtype == 2) read_vec3_channel(tags, child_index, out, 0x33, 0x32, 0x31, 0x02, 2);
    }
}

void read_event_keys(const peak::TagTree& tags,std::size_t index,std::vector<EventKey>& out) {
    const auto& node=tags.nodes[index];
    if(tag(node,0x0c,0x1b)) {
        EventKey key;
        const auto fields=[&](auto&& self,std::size_t at)->void {
            const auto& n=tags.nodes[at];
            if(tag(n,0x0c,1)) {
                const double value=f32(n.raw);
                if(!std::isfinite(value) || value<std::numeric_limits<std::int32_t>::min() || value>std::numeric_limits<std::int32_t>::max())
                    throw std::runtime_error("invalid event type");
                key.value=static_cast<std::int32_t>(value);
            }
            if(tag(n,0x0c,2)) key.time=f32(n.raw);
            if(tag(n,0x0c,0x1f)) key.name=leaf_string(n);
            if(tag(n,0x0c,0x6e)) key.direction=std::bit_cast<std::int32_t>(le32(n.raw));
            if(tag(n,0x0c,0x71)) key.pause_length=f32(n.raw);
            for(auto child:n.children) self(self,child);
        };
        fields(fields,index);out.push_back(std::move(key));return;
    }
    for(auto child:node.children) read_event_keys(tags,child,out);
}

// AN_SOUND_CHANNEL::Load 45BE60 / AN_CHANNEL_SOUND::Load 42C760 /
// AN_KEY_SOUND::Load 450E40. Recovered tag trees nest later leaves under
// earlier ones, so key fields are searched per key subtree. The 1709
// director name follows the SOUND block as its next sibling (corpus: e.g.
// 7DayForecastHigh 51008 SOUND, 51046 1709 "Audio", same parent).
void read_sound_tracks(const peak::TagTree& tags,Scene& out) {
    for(std::size_t index=0;index<tags.nodes.size();++index) {
        const auto& node=tags.nodes[index];
        if(!tag(node,0x17,0x20)) continue;
        SoundTrack track;
        for(std::size_t next=index+1;next<tags.nodes.size();++next) {
            const auto& candidate=tags.nodes[next];
            if(tag(candidate,0x17,0x20)) break;
            if(tag(candidate,0x17,0x09) && candidate.parent==node.parent && candidate.raw.size()>=4) {
                track.director=pstr(candidate.raw);break;
            }
        }
        const auto field=[&](auto&& self,std::size_t at,auto&& visit)->void {
            visit(at);
            for(auto child:tags.nodes[at].children) if(!tag(tags.nodes[child],0x0c,0x70)) self(self,child,visit);
        };
        for(auto child:node.children) {
            const auto& part=tags.nodes[child];
            if(tag(part,0x17,0x21)) track.channel=le32(part.raw);
            else if(tag(part,0x17,0x23)) track.balance=read_scalar_channel(tags,child,false,0x00);
            else if(tag(part,0x17,0x24)) track.volume=read_scalar_channel(tags,child,false,0x00);
            else if(tag(part,0x17,0x02)) {
                const auto keys=[&](auto&& self,std::size_t at)->void {
                    const auto& item=tags.nodes[at];
                    if(tag(item,0x0c,0x70)) {
                        SoundClipKey key;
                        field(field,at,[&](std::size_t i) {
                            const auto& n=tags.nodes[i];
                            if(tag(n,0x0c,0x02)) key.time=f32(n.raw);
                            else if(tag(n,0x0c,0x1f)) key.name=leaf_string(n);
                            else if(tag(n,0x17,0x05)) key.clipname=pstr(n.raw);
                            else if(tag(n,0x17,0x06)) key.start=f32(n.raw);
                            else if(tag(n,0x17,0x07)) key.end=f32(n.raw);
                        });
                        track.clips.push_back(std::move(key));
                    }
                    for(auto c:item.children) self(self,c);
                };
                keys(keys,child);
            }
        }
        std::stable_sort(track.clips.begin(),track.clips.end(),[](const auto& a,const auto& b){return a.time<b.time;});
        out.sound_tracks.push_back(std::move(track));
    }
}

void read_parameter_channels(const peak::TagTree& tags,std::size_t index,std::vector<ParameterChannel>& out) {
    const auto& binding=tags.nodes[index];
    if(tag(binding,2,0x1f) && !binding.raw.empty()) {
        const auto name=pstr(binding.raw);
        for(auto child:binding.children) if(tag(tags.nodes[child],0x0c,8) || tag(tags.nodes[child],0x0c,3)) {
            const auto kind=tags.nodes[child].subtype;
            auto channel=read_scalar_channel(tags,child,false,kind==8?9:0);channel.property=0;
            out.push_back({name,kind,std::move(channel)});
        }
        return;
    }
    for(auto child:binding.children) read_parameter_channels(tags,child,out);
}

// AN_FUNC_PLUGIN::Load 440E40: a 021F name bound to an AN_CHANNEL_EVENT (0C1A) is a push button lane.
void read_push_button_channels(const peak::TagTree& tags,std::size_t index,std::vector<FunctionPlugin::PushButtonChannel>& out) {
    const auto& binding=tags.nodes[index];
    if(tag(binding,2,0x1f) && !binding.raw.empty()) {
        for(auto child:binding.children) if(tag(tags.nodes[child],0x0c,0x1a)) {
            FunctionPlugin::PushButtonChannel lane{pstr(binding.raw),{}};
            read_event_keys(tags,child,lane.keys);
            out.push_back(std::move(lane));
        }
        return;
    }
    for(auto child:binding.children) read_push_button_channels(tags,child,out);
}

void read_plugins(const peak::TagTree& tags, std::size_t index,
                  Container& out) {
    for (const auto child : tags.nodes[index].children) {
        if (tag(tags.nodes[child], 0x02, 0x15)) out.geometry_kind = le32(tags.nodes[child].raw);
        if (tag(tags.nodes[child], 0x02, 0x1c)) out.geometry_detail_setting = le32(tags.nodes[child].raw);
        if (tag(tags.nodes[child], 0x02, 0x72)) out.geometry_lod_scale = f32(tags.nodes[child].raw);
        if (tag(tags.nodes[child], 0x0c, 0x1c))
            read_parameter_channels(tags,child,out.geometry_parameter_channels);
    }
    for(const auto child:tags.nodes[index].children) {
        if(tag(tags.nodes[child],0x1b,0)) {
            out.polygon.emplace();auto& polygon=*out.polygon;
            Container::Polygon::Spline* spline=nullptr;
            Container::Polygon::Point* point=nullptr;
            Container::Polygon::Handle* handle=nullptr;
            const auto state16=[](const auto& raw) {
                if(raw.size()!=2) throw std::runtime_error("invalid polygon state length");
                return std::uint16_t(unsigned(raw[0]) | unsigned(raw[1])<<8);
            };
            const auto scan=[&](auto&& self,std::size_t i)->void {
                const auto& n=tags.nodes[i];
                if(n.group==0x0c) {polygon.has_animation=true;return;}
                if(tag(n,0x1b,1)) polygon.max_splines=std::max(1,std::bit_cast<std::int32_t>(le32(n.raw)));
                if(tag(n,0x1b,2)) polygon.declared_splines=std::bit_cast<std::int32_t>(le32(n.raw));
                if(tag(n,0x16,0x50)) {polygon.splines.emplace_back();spline=&polygon.splines.back();point=nullptr;handle=nullptr;}
                if(n.group==0x16 && spline) {
                    switch(n.subtype) {
                        case 0x51:spline->points.emplace_back();point=&spline->points.back();handle=nullptr;break;
                        case 0x52:for(unsigned j=0;j<4;++j) spline->range[j]=f32(n.raw,j*4);break;
                        case 0x53:
                            if(n.raw.size()!=8) throw std::runtime_error("invalid polygon closeness length");
                            spline->closeness=std::bit_cast<double>(std::uint64_t(le32(n.raw)) | std::uint64_t(le32(n.raw,4))<<32);break;
                        case 0x54:spline->style=std::bit_cast<std::int32_t>(le32(n.raw));break;
                        case 0x55:spline->state=state16(n.raw);break;
                        case 0x56:if(point) point->state=state16(n.raw)&0xf8fb;break;
                        case 0x57:if(point) point->position={f32(n.raw),f32(n.raw,4)};break;
                        case 0x58:if(point) {point->handles.emplace_back();handle=&point->handles.back();}break;
                        case 0x59:if(handle) handle->length=f32(n.raw);break;
                        case 0x60:if(handle) handle->default_angle=f32(n.raw);break;
                        case 0x61:if(handle) handle->weight=f32(n.raw);break;
                        case 0x62:if(handle) handle->angle=f32(n.raw);break;
                        case 0x63:if(handle) handle->position={f32(n.raw),f32(n.raw,4)};break;
                    }
                }
                for(auto nested:n.children) self(self,nested);
            };
            scan(scan,child);
        }
        if(!tag(tags.nodes[child],2,0x16)) continue;
        out.text_state.emplace();auto& text=*out.text_state;
        const auto scan=[&](auto&& self,std::size_t i)->void {
            const auto& n=tags.nodes[i];
            // Do not interpret per-character or animation payload as global defaults.
            if(tag(n,2,0x41)) {
                text.has_character_properties=true;
                Container::TextState::CharacterProperties prop;
                const auto properties=[&](auto&& visit,std::size_t j)->void {
                    const auto& field=tags.nodes[j];
                    if(field.group==0x0c) {prop.has_animation=true;return;}
                    if(field.group==2) {
                        const auto flag=[&]() -> std::uint32_t {
                            if(field.raw.size()==1) return field.raw[0];
                            return le32(field.raw);
                        };
                        const auto vector=[&]() -> Vec3 {return {f32(field.raw),f32(field.raw,4),f32(field.raw,8)};};
                        switch(field.subtype) {
                            case 0x42:prop.kerning=f32(field.raw);break;
                            case 0x5d:prop.use_position=flag();break;
                            case 0x5f:prop.use_rotation=flag();break;
                            case 0x61:prop.use_scaling=flag();break;
                            case 0x63:prop.use_center=flag();break;
                            case 0x65:prop.position=vector();break;
                            case 0x66:prop.rotation=vector();break;
                            case 0x67:prop.scaling=vector();break;
                            case 0x68:prop.center=vector();break;
                            case 0x69:prop.center_updates_position=flag()!=0;break;
                            case 0x6a:prop.alpha=f32(field.raw);break;
                            case 0x6b:prop.use_alpha=flag();break;
                            case 0x6d:prop.color=vector();break;
                            case 0x6e:prop.use_color=flag();break;
                        }
                    }
                    for(auto child:field.children) visit(visit,child);
                };
                properties(properties,i);text.character_properties.push_back(prop);return;
            }
            if(tag(n,5,0)) {
                std::array<float,4> color{1,1,1,1};
                const auto shadow_material=[&](auto&& visit,std::size_t j)->void {
                    const auto& field=tags.nodes[j];
                    if(field.group==0x0c) return;
                    if(tag(field,5,6)) for(unsigned k=0;k<3;++k) color[k]=f32(field.raw,k*4);
                    if(tag(field,5,7)) color[3]=f32(field.raw);
                    for(auto child:field.children) visit(visit,child);
                };
                shadow_material(shadow_material,i);text.shadow_color=color;return;
            }
            if(n.group==0x0c) return;
            if(n.group==2 && n.subtype!=0x16) {
                text.stored_fields[n.subtype]=n.raw;
                const auto flag=[&] {if(n.raw.empty()) throw std::runtime_error("empty text flag");return n.raw[0]!=0;};
                switch(n.subtype) {
                    case 0x17:text.text=pstr(n.raw);break;
                    case 0x18:text.font_reference=pstr(n.raw);break;
                    case 0x19:text.kerning=f32(n.raw);break;
                    case 0x1a:text.line_spacing=f32(n.raw);break;
                    case 0x1b:text.orientation=le32(n.raw);break;
                    case 0x37:text.vertical_orientation=le32(n.raw);break;
                    case 0x2c:text.drop_shadow=flag();break;
                    case 0x2d:text.shadow_direction=f32(n.raw);break;
                    case 0x2e:text.shadow_distance=f32(n.raw);break;
                    case 0x2f:text.shadow_z=f32(n.raw);break;
                    case 0x38:text.use_soft_shadow=flag();break;
                    case 0x39:text.soft_shadow_level=le32(n.raw);break;
                    case 0x4d:text.word_spacing=f32(n.raw);break;
                    case 0x50:text.box_width=f32(n.raw);break;
                    case 0x51:text.box_height=f32(n.raw);break;
                    case 0x52:text.box_active=flag();break;
                    case 0x53:text.text_quality=std::bit_cast<std::int32_t>(le32(n.raw));break;
                    case 0x54:text.font_style=std::bit_cast<std::int32_t>(le32(n.raw));break;
                    case 0x55:text.sharpen=f32(n.raw);break;
                    case 0x76:text.bounds_method=std::bit_cast<std::int32_t>(le32(n.raw));break;
                    case 0x5b:text.fixed_kerning=flag();break;
                    case 0x77:text.wrap_any_character=flag();break;
                    case 0x78:text.wrap_height=flag();break;
                }
            }
            for(auto nested:n.children) self(self,nested);
        };
        scan(scan,child);
    }
    for (const auto plugin_index : tags.nodes[index].children) {
        if (!tag(tags.nodes[plugin_index], 0x02, 0x1d)) continue;
        for (const auto child_index : tags.nodes[plugin_index].children) {
            const auto& child = tags.nodes[child_index];
            if (tag(child, 0x02, 0x1e)) {
                out.plugin_names.push_back(leaf_string(child));
                break;
            }
        }
        std::string parameter;
        std::optional<std::uint32_t> parameter_type;
        const auto scan = [&](auto&& self, std::size_t i) -> void {
            const auto& n = tags.nodes[i];
            if (tag(n,2,0x20)) {parameter = leaf_string(n);parameter_type.reset();}
            else if(tag(n,2,0x21)) parameter_type=le32(n.raw);
            else if (tag(n,2,0x22) && !parameter.empty()) out.geometry_parameters[parameter] = f32(n.raw);
            else if (tag(n,2,0x23) && !parameter.empty()) out.geometry_parameters[parameter] = static_cast<float>(std::bit_cast<std::int32_t>(le32(n.raw)));
            else if (tag(n,2,0x24) && !parameter.empty() && !n.raw.empty()) out.geometry_parameters[parameter] = n.raw[0];
            else if (tag(n,2,0x25) && !parameter.empty()) out.geometry_colors[parameter] = le32(n.raw);
            else if(!parameter.empty() && parameter_type && n.group==2 &&
                    ((*parameter_type==8 && n.subtype==0x3e) ||
                     (*parameter_type==7 && n.subtype==0x3f) ||
                     (*parameter_type==9 && n.subtype==0x40) ||
                     (*parameter_type==11 && n.subtype==0x57) ||
                     (*parameter_type==13 && n.subtype==0x58) ||
                     (*parameter_type==14 && n.subtype==0x59) ||
                     (*parameter_type==16 && n.subtype==0x5c))) {
                out.geometry_strings[parameter]=n.subtype==0x3e?leaf_string(n):pstr(n.raw);
                parameter_type.reset();
            }
            else if(tag(n,2,0x71) && !parameter.empty() && parameter_type==17) {
                out.geometry_data[parameter]=n.raw;
                parameter_type.reset();
            }
            for (auto child : n.children) self(self,child);
        };
        scan(scan,plugin_index);
    }
}

void read_texture(const peak::TagTree& tags, std::size_t index,
                  Container& out) {
    out.texture_load_order=index;
    Container::TextureState state;
    const auto scan=[&](auto&& self,std::size_t i)->void {
        const auto& n=tags.nodes[i];
        if(tag(n,7,0)) {
            peak::TagTree image;image.nodes.emplace_back();
            const auto copy=[&](auto&& clone,std::size_t from,std::size_t parent)->void {
                const auto to=image.nodes.size();
                const auto& original=tags.nodes[from];
                image.nodes.push_back({original.group,original.subtype,parent,{},original.raw});
                image.nodes[parent].children.push_back(to);
                for(auto child:original.children) clone(clone,child,to);
            };
            copy(copy,i,0);out.embedded_image=std::move(image);return;
        }
        if(n.group==0x0a) {
            switch(n.subtype) {
                case 1: state.type=le32(n.raw);break;
                case 2: state.environment=le32(n.raw);break;
                case 3:
                    if(n.raw.size()!=32) throw std::runtime_error("invalid texture mapping block");
                    state.x=f32(n.raw);state.y=f32(n.raw,4);state.rotation=f32(n.raw,8);
                    state.scale_x=f32(n.raw,12);state.scale_y=f32(n.raw,16);
                    state.center_x=f32(n.raw,20);state.center_y=f32(n.raw,24);state.wrap=le32(n.raw,28);break;
                case 7: state.rotation_x=f32(n.raw);break;
                case 6: state.quality=le32(n.raw);break;
                case 8: state.rotation_y=f32(n.raw);break;
                case 10: state.rotation=f32(n.raw);break;
                case 0x0c: state.secondary_image=leaf_string(n);break;
                case 0x0d: state.combine=le32(n.raw);break;
                case 0x0e: state.blend_factor=f32(n.raw);break;
                case 0x10: state.resolution=f32(n.raw);break;
                case 0x11: state.resolution_type=le32(n.raw);break;
                case 0x12: state.sharpen=f32(n.raw);break;
                case 0x13: state.color_quality=std::bit_cast<std::int32_t>(le32(n.raw));break;
                case 0x14: state.optimize=std::bit_cast<std::int32_t>(le32(n.raw));break;
                case 0x15: state.compression=std::bit_cast<std::int32_t>(le32(n.raw));break;
            }
        }
        for(auto child:n.children) if(!tag(tags.nodes[child],0x0a,0)) self(self,child);
    };
    scan(scan,index);out.texture_state=state;
    // AN_TEXTURE::Load 463280: 0C36 holds one float/flag lane per token.
    out.texture_channels.clear();
    for(const auto child_index:tags.nodes[index].children) {
        if(!tag(tags.nodes[child_index],0x0c,0x36)) continue;
        for(const auto lane_index:tags.nodes[child_index].children) {
            const auto& lane=tags.nodes[lane_index];
            if(lane.group!=0x0c) continue;
            auto channel=read_scalar_channel(tags,lane_index,false,0);
            if(channel.keys.empty()) continue;
            switch(lane.subtype) {
                case 0x37:case 0x38:case 0x39:case 0x3a:case 0x3b:case 0x3c:case 0x3d:case 0x49:case 0x4b:
                    channel.property=lane.subtype;
                    out.texture_channels.push_back(std::move(channel));
                    break;
                default:
                    throw std::runtime_error("keyed texture animation lane not reconstructed");
            }
        }
    }
    for (const auto child_index : tags.nodes[index].children) {
        const auto& child = tags.nodes[child_index];
        if (tag(child, 0x0a, 0x05)) {
            out.texture_refs.push_back(leaf_string(child));
            return;
        }
    }
}

Material read_material_group(const peak::TagTree& tags,std::size_t index) {
    Material material;
    const auto scan=[&](auto&& self,std::size_t i)->void {
        const auto& n=tags.nodes[i];
        if(n.group==0x0c) {material.animated=true;return;}
        if(n.group==5 && n.subtype>=1 && n.subtype<=4) {
            if(n.raw.size()!=12) throw std::runtime_error("invalid material coefficient RGB");
            auto& rgb=n.subtype==1?material.coefficients.ambient:n.subtype==2?material.coefficients.diffuse:
                      n.subtype==3?material.coefficients.specular:material.coefficients.emission;
            for(std::size_t k=0;k<3;++k) rgb[k]=f32(n.raw,k*4);
        }
        if(tag(n,5,5)) material.coefficients.shininess=f32(n.raw);
        if(tag(n,5,6)) {
            if(n.raw.size()!=12) throw std::runtime_error("invalid RGB material color");
            for(std::size_t k=0;k<3;++k) material.color[k]=f32(n.raw,k*4);
        }
        if(tag(n,5,7)) {const auto a=f32(n.raw);material.color[3]=a<0 || a>1?1:a;}
        if(tag(n,5,8)) {
            if(n.raw.size()!=1) throw std::runtime_error("invalid material lighting flag");
            material.lit=n.raw[0]!=0;
        }
        for(auto child:n.children) self(self,child);
    };
    scan(scan,index);return material;
}

void read_properties(const peak::TagTree& tags, std::size_t index,
                     Container& out) {
    std::optional<bool> pending_lighting;
    for (const auto child_index : tags.nodes[index].children) {
        const auto& child = tags.nodes[child_index];
        if (tag(child, 0x03, 0x04)) out.name = pstr(child.raw);
        else if (tag(child, 0x03, 0x12)) out.director_name = pstr(child.raw);
        else if (tag(child, 0x03, 0x4e)) out.reverse_rotation_order = le32(child.raw)!=0;
        else if (tag(child, 0x03, 0x1f)) out.priority_active = le32(child.raw)!=0;
        else if (tag(child, 0x03, 0x05)) {
            const auto value=le32(child.raw);
            if(value==0xffffffffu) pending_lighting.reset();
            else pending_lighting=value!=0;
        }
        else if (tag(child, 0x03, 0x10)) out.visible = le32(child.raw) != 0;
        else if (tag(child, 0x0c, 0x07)) {  // AN_CONTAINER::Save 0042ECE0: the offset (0C29) that AN_CONTAINER::Animate 004322E0 takes off the time of every group
            out.animation_block = true;
            for (auto nested : child.children)
                if (tag(tags.nodes[nested], 0x0c, 0x29) && tags.nodes[nested].raw.size() >= 4) out.animation_offset = f32(tags.nodes[nested].raw);
        }
        else if (tag(child, 0x03, 0x06)) out.geometry_active = le32(child.raw) != 0;
        else if (tag(child, 0x03, 0x07)) out.texture_active = le32(child.raw) != 0;
        else if (tag(child, 0x03, 0x0c)) out.alpha_active = le32(child.raw)!=0;
        else if (tag(child, 0x09, 0x00)) {
            out.transform.alpha=f32(child.raw);
            out.alpha_animated=false;
            for(auto nested:child.children)
                if(tag(tags.nodes[nested],0x0c,0x19) || tag(tags.nodes[nested],0x0c,0x48)) {
                    out.alpha_animated=true;
                    std::erase_if(out.channels,[](const auto& channel){return channel.property==5;});
                    out.channels.push_back(read_scalar_channel(tags,nested,tags.nodes[nested].subtype==0x19));
                }
        }
        else if (tag(child, 0x03, 0x09)) {
            // CONTAINER::Load 578FF0 case 0x309: before(5) != "GEOM*" -> "GEOM*" + location.
            auto location=pstr(child.raw);
            if(location.size()<5 || location.compare(0,5,"GEOM*")!=0) location="GEOM*"+location;
            out.pool_geometry_reference=std::move(location);
        }
        else if (tag(child, 0x03, 0x08)) {
            out.material_reference=pstr(child.raw);
            out.material_enabled=true;out.color.reset();out.material_state.reset();
        }
        else if (tag(child, 0x03, 0x15)) out.cache_source_active = le32(child.raw) != 0;
        else if (tag(child,3,0x4d)) out.window_mask_active=le32(child.raw)!=0;
        else if (tag(child,3,0x56)) out.shader_active=le32(child.raw)!=0; // 0x356
        else if (tag(child,0x2b,0)) {
            // CONTAINER::Load 578FF0 (11008) -> SHADER::Load; 2B02 SHADER_PLUGIN::Load
            // 478A50: 021E name, 021F parameters, 2B03 AN_SHADER_PLUGIN channels.
            out.shader.emplace();
            auto& shader=*out.shader;
            for(auto record:child.children) {
                if(!tag(tags.nodes[record],0x2b,2)) continue;
                for(auto field:tags.nodes[record].children) {
                    const auto& n=tags.nodes[field];
                    if(tag(n,2,0x1e)) shader.plugin=leaf_string(n);
                    else if(tag(n,2,0x1f)) {
                        std::string name;std::uint32_t type=0;
                        for(auto p:n.children) {
                            const auto& v=tags.nodes[p];
                            if(tag(v,2,0x20)) {name=leaf_string(v);type=0;}
                            else if(tag(v,2,0x21)) type=le32(v.raw);
                            else if(tag(v,2,0x22) && type==1) shader.floats[name]=f32(v.raw);
                            else if(tag(v,2,0x23) && type==2) shader.integers[name]=std::int32_t(le32(v.raw));
                            else if(tag(v,2,0x24) && type==3) {
                                if(v.raw.size()!=1) throw std::runtime_error("invalid shader boolean");
                                shader.bools[name]=v.raw[0]!=0;
                            }
                        }
                    } else if(tag(n,0x2b,3)) read_parameter_channels(tags,field,shader.parameter_channels);
                }
            }
        }
        else if (tag(child,0x26,0)) {
            out.window_mask.emplace();
            auto& mask=*out.window_mask;
            const auto scan=[&](auto&& self,std::size_t at,bool animation)->void {
                const auto& field=tags.nodes[at];
                animation=animation||tag(field,0x26,0x20);
                if(animation) {
                    if(tag(field,0x0c,0)) mask.animated=true;
                    if(field.group==0x26 && field.subtype>=0x21 && field.subtype<=0x24)
                        for(auto channel:field.children) if(tag(tags.nodes[channel],0x0c,3))
                            mask.channels[field.subtype-0x21]=read_scalar_channel(tags,channel,false);
                } else if(field.group==0x26) switch(field.subtype) {
                    case 1:mask.x=f32(field.raw);mask.y=f32(field.raw,4);break;
                    case 2:mask.width=f32(field.raw);mask.height=f32(field.raw,4);break;
                    case 3:mask.inherit=le32(field.raw)!=0;break;
                    case 4:mask.track_container=pstr(field.raw);break;
                    case 5:
                        if(field.raw.size()!=1) throw std::runtime_error("invalid window-mask tracking flag");
                        mask.tracking=field.raw[0]!=0;break;
                }
                for(auto nested:field.children) self(self,nested,animation);
            };
            scan(scan,child_index,false);
        }
        else if (tag(child,0x23,0)) out.georeference=read_georeference(tags,child_index);
        else if (tag(child,3,0x54)) out.georeference_active=le32(child.raw)!=0;
        else if (tag(child, 0x03, 0x0d)) out.key_active = le32(child.raw) != 0;
        else if (tag(child, 0x09, 0x01)) {
            out.key.emplace();out.key->render_mode=0; // KEY::Load 5B05E0 compatibility default.
            // KEY::Load 005B05E0 reads a flat token stream (0904 use_rgb, 0905 use_key, 0906 automatic_alpha, 0907 alpha, 0908 aako,
            // 090A render_mode, 0C4C animation; render_mode starts at 0). KEY::Save 005AF5A0 leaves the fixed-grammar marks 0904..090A
            // unclosed, so a real scene stores the record as a chain 9:4 > 9:5 > 9:6 > 9:7 > 9:8 > 9:a (> 0c:4c animation), not as
            // siblings (the same nesting as EXPERT, see docs/EXPERT_RECORD_CHAIN.md); walk every descendant of the 9:1 node.
            const auto read_key_fields=[&](auto&& self,std::size_t node_index)->void {
                for(auto field_index:tags.nodes[node_index].children) {
                    const auto& field=tags.nodes[field_index];
                    if(tag(field,0x0c,0x4c)) {out.key->has_animation=true;continue;}
                    if(field.group==9) {
                        if(field.subtype==4 || field.subtype==5 || field.subtype==6 || field.subtype==8) {
                            if(field.raw.size()!=1) throw std::runtime_error("invalid key flag length");
                            const bool value=field.raw[0]!=0;
                            if(field.subtype==4) out.key->draw_rgb=value;
                            else if(field.subtype==5) out.key->draw_key=value;
                            else if(field.subtype==6) out.key->automatic_alpha=value;
                            else out.key->alpha_as_key_only=value;
                        } else if(field.subtype==7) {
                            if(field.raw.size()!=4) throw std::runtime_error("invalid key alpha length");
                            out.key->alpha=f32(field.raw);
                        } else if(field.subtype==0x0a) {
                            if(field.raw.size()!=4) throw std::runtime_error("invalid key render mode length");
                            out.key->render_mode=le32(field.raw);
                        }
                        self(self,field_index);
                    }
                }
            };
            read_key_fields(read_key_fields,child_index);
        }
        else if (tag(child, 0x03, 0x16)) out.cache_target_active = le32(child.raw) != 0;
        else if (tag(child, 0x09, 0x02)) out.cache_source_layer=le32(child.raw);
        else if (tag(child, 0x09, 0x03)) out.cache_target_layer=le32(child.raw);
        else if (tag(child, 0x03, 0x1b)) out.expert_active = le32(child.raw) != 0;
        else if (tag(child, 0x03, 0x20)) out.extrusion_active = le32(child.raw) != 0;
        else if (tag(child, 0x14, 0x00)) {out.has_extrusion = true;out.extrusion=read_extrusion(tags,child_index);}
        else if (tag(child, 0x10, 0x00)) {
            out.expert.emplace();
            // EXPERT::Load 5C2BA0 reads its fields as one flat stream (1003 animation
            // is separate). Fixed-grammar leaves that the writer leaves unclosed nest the
            // following field, so a real scene stores the whole record as a chain
            // 10:1 > 10:8 > 10:b > ... rather than siblings; walk every group-0x10 descendant.
            std::vector<std::size_t> expert_fields;
            const auto collect_expert_fields=[&](auto&& self,std::size_t node_index)->void {
                for(const auto field_index:tags.nodes[node_index].children) {
                    const auto& candidate=tags.nodes[field_index];
                    // Payload-less group-0x10 nodes with children are real containers
                    // (10:3 animation, 10:5/10:7 groups elsewhere), not chained leaves.
                    // A childless payload-less node is a truncated leaf and still fails below.
                    if(candidate.group!=0x10 || (candidate.raw.empty() && !candidate.children.empty())) continue;
                    expert_fields.push_back(field_index);
                    self(self,field_index);
                }
            };
            collect_expert_fields(collect_expert_fields,child_index);
            for(const auto field_index:expert_fields) {
                const auto& field=tags.nodes[field_index];
                if(field.group!=0x10) continue;
                if(field.subtype==1 || field.subtype==2 || field.subtype==7 || field.subtype==0x0f || field.subtype==0x0b || field.subtype==0x0c || field.subtype==0x11) {
                    if(field.raw.size()!=1) throw std::runtime_error("invalid expert flag length");
                    const bool value=field.raw[0]!=0;
                    if(field.subtype==1) out.expert->wireframe=value;
                    else if(field.subtype==2) out.expert->backside=value;
                    else if(field.subtype==7) out.expert->twosided_lighting=value;
                    else if(field.subtype==0x11) out.expert->separate_specular=value;
                    else if(field.subtype==0x0f) out.expert->line_antialias=value;
                    else if(field.subtype==0x0c) out.expert->zbuffer_draw=value;
                    else out.expert->outline=value;
                } else if(field.subtype==0x12) {
                    if(field.raw.size()!=4) throw std::runtime_error("invalid expert transparency mode length");
                    out.expert->transparency_mode=le32(field.raw);
                } else if(field.subtype==0x10) {
                    if(field.raw.size()!=4) throw std::runtime_error("invalid expert render mode length");
                    out.expert->render_mode=le32(field.raw);
                } else if(field.subtype==0x13) {
                    if(field.raw.size()!=4) throw std::runtime_error("invalid expert shade model length");
                    out.expert->shade_model=le32(field.raw);
                } else if(field.subtype==0x0a) {
                    if(field.raw.size()!=4) throw std::runtime_error("invalid expert mirror length");
                    out.expert->mirror=std::bit_cast<std::int32_t>(le32(field.raw));
                } else if(field.subtype==8) {
                    if(field.raw.size()!=4) throw std::runtime_error("invalid expert width length");
                    out.expert->wireframe_width=f32(field.raw);
                }
            }
        }
        else if (tag(child, 0x04, 0x00)) read_transform(tags, child_index, out);
        else if (tag(child, 0x06, 0x00)) read_plugins(tags, child_index, out);
        else if (tag(child, 0x0a, 0x00)) read_texture(tags, child_index, out);
        else if (tag(child, 0x05, 0x00)) {
            // 034E belongs to container rotation order, not material activation.
            out.material_enabled=true;
            out.material_reference.reset();
            const auto material=read_material_group(tags,child_index);
            out.material_state=material.coefficients;
            out.material_lit=material.lit;
            if(pending_lighting) out.material_lit=*pending_lighting;
            pending_lighting.reset();
            out.color=material.color;
        }
    }
}

void read_list(const peak::TagTree& tags, std::size_t list_index,
               std::optional<std::size_t> parent, Scene& out,
               std::map<std::size_t,std::size_t>& owners) {
    std::optional<std::size_t> current;
    for (const auto child_index : tags.nodes[list_index].children) {
        const auto& child = tags.nodes[child_index];
        if (tag(child, 0x03, 0x01)) {
            const auto index = out.containers.size();
            out.containers.emplace_back();
            owners.emplace(child_index,index);
            out.containers[index].parent = parent;
            if (parent) out.containers[*parent].children.push_back(index);
            else out.roots.push_back(index);
            read_properties(tags, child_index, out.containers[index]);
            current = index;
        } else if (tag(child, 0x03, 0x03)) {
            read_list(tags, child_index, current ? current : parent, out,owners);
        } else if (tag(child, 0x0a, 0x00) && current) {
            read_texture(tags, child_index, out.containers[*current]);
        }
    }
}

void read_function_plugins(const peak::TagTree& tags, Scene& out,
                           const std::map<std::size_t,std::size_t>& owners) {
    for(std::size_t index=1;index<tags.nodes.size();++index) {
        if(!tag(tags.nodes[index],0x15,1)) continue;
        FunctionPlugin plugin;
        for(auto parent=tags.nodes[index].parent;parent;parent=tags.nodes[parent].parent) {
            if(auto found=owners.find(parent);found!=owners.end()) {plugin.container=found->second;break;}
        }
        std::string parameter;
        PluginParameter* pending=nullptr;
        const auto scan=[&](auto&& self,std::size_t i)->void {
            const auto& n=tags.nodes[i];
            if(i!=index && tag(n,0x15,1)) return;
            if(tag(n,0x15,3)) {
                plugin.has_animation=true;
                // AN_FUNC_PLUGIN::Load 440E40 binds a length-prefixed name in
                // 021F to its following channel. 0C08 is AN_CHANNEL_INT.
                read_parameter_channels(tags,i,plugin.parameter_channels);
                read_push_button_channels(tags,i,plugin.push_button_channels);return;
            }
            if(tag(n,2,0x1e)) plugin.name=leaf_string(n);
            if(tag(n,0x15,2)) {
                if(n.raw.size()!=1) throw std::runtime_error("invalid function plugin flag");
                plugin.stored_flag=n.raw[0];
            }
            if(tag(n,2,0x20)) {parameter=leaf_string(n);pending=nullptr;}
            if(tag(n,2,0x21)) {
                plugin.parameters.push_back({parameter,le32(n.raw),{}});
                pending=&plugin.parameters.back();
            } else if(pending && n.group==2) {
                unsigned expected=0;
                switch(pending->type) {
                    case 1:expected=0x22;break;
                    case 2:case 5:case 12:case 15:expected=0x23;break;
                    case 3:expected=0x24;break;case 4:expected=0x25;break;
                    case 7:expected=0x3f;break;case 8:expected=0x3e;break;
                    case 9:expected=0x40;break;case 11:expected=0x57;break;
                    case 13:expected=0x58;break;case 14:expected=0x59;break;
                    case 16:expected=0x5c;break;case 17:expected=0x71;break;
                    case 25:expected=0x79;break;
                }
                if(expected && n.subtype==expected) {
                    if(expected==0x22) pending->value=f32(n.raw);
                    else if(expected==0x23 || expected==0x25 || expected==0x79) pending->value=le32(n.raw);
                    else if(expected==0x24) {
                        if(n.raw.size()!=1) throw std::runtime_error("invalid plugin boolean");
                        pending->value=n.raw[0]!=0;
                    } else if(expected==0x3e) pending->value=leaf_string(n);
                    else if(expected==0x71) {
                        const auto length=le32(n.raw);
                        if(length>n.raw.size()-4) throw std::runtime_error("truncated plugin blob");
                        pending->value=std::vector<std::uint8_t>(n.raw.begin()+4,n.raw.begin()+4+length);
                    } else pending->value=pstr(n.raw);
                    pending=nullptr;
                }
            }
            for(auto child:n.children) self(self,child);
        };
        scan(scan,index);
        out.function_plugins.push_back(std::move(plugin));
    }
}

}  // namespace

Material read_material(const peak::File& file,const peak::TagTree& tags) {
    if(file.header.type_id!=5) throw std::runtime_error("pooled material is not a PEAK material file");
    for(auto child:tags.nodes.at(0).children)
        if(tag(tags.nodes[child],5,0)) return read_material_group(tags,child);
    throw std::runtime_error("PEAK material group missing");
}

Scene read(const peak::File& file, const peak::TagTree& tags, bool allow_empty) {
    if (file.header.kind != "Peak_Scene") {
        throw std::runtime_error("scene reader requires Peak_Scene");
    }
    Scene out;
    out.enable_shadows=0; // SCENE::Load resets this independently of constructor defaults.
    for(const auto& node:tags.nodes) {
        if(!tag(node,3,0)) continue;
        // Some scalar scene tokens omit closes and therefore wrap following
        // records in the recovered tag tree. SCENE::Load consumes those tokens
        // sequentially. Traverse scene-setting wrappers, but never steal fields
        // from containers or separately owned camera/light/material objects.
        std::vector<std::size_t> settings;
        const auto collect_settings=[&](auto&& self,std::size_t index)->void {
            const auto& field=tags.nodes[index];
            settings.push_back(index);
            if(field.group!=3) return;
            switch(field.subtype) {
                case 0:case 1:case 2:case 3:case 0x0b:case 0x11:
                case 0x1c:return;
            }
            for(auto child:field.children) self(self,child);
        };
        for(auto child:node.children) collect_settings(collect_settings,child);
        for(auto child:settings) {
            const auto& n=tags.nodes[child];
            if(tag(n,3,0x4f)) out.camera_aspect=le32(n.raw);
            if(tag(n,3,0x60)) out.custom_camera_aspect=f32(n.raw);
            if(tag(n,3,0x14)) out.default_camera=le32(n.raw);
            if(tag(n,3,0x44)) out.key_mode=le32(n.raw);
            if(tag(n,3,0x23)) {
                out.background_image_block=true;
                // The TEXTURE block's first IMAGE reference (group 0a subtype 05 leaf) is the background picture; SCENE::Load TEXTURE::Load
                // activates the pool image under its path even while the background is inactive (IMAGE*<path>*NAME GET answers after load).
                const auto find_image=[&](auto&& self,std::size_t index)->bool {
                    for(auto child:tags.nodes[index].children) {
                        if(tag(tags.nodes[child],0x0a,0x05)) {out.background_image=leaf_string(tags.nodes[child]);return true;}
                        if(self(self,child)) return true;
                    }
                    return false;
                };
                (void)find_image(find_image,child);
            }
            if(tag(n,3,0x24)) out.background_image_active=n.raw.size()==1?n.raw[0]!=0:le32(n.raw)!=0;
            if(tag(n,3,0x28)) {
                if(n.raw.size()!=1) throw std::runtime_error("invalid scene auto-key boolean");
                out.use_auto_key=n.raw[0]!=0;
            }
            if(tag(n,3,0x29)) {
                for(auto position_index:n.children) {
                    const auto& position=tags.nodes[position_index];
                    if(!tag(position,4,1)) continue;
                    out.auto_key_position=vec3(position.raw);
                    for(auto animation:position.children)
                        if(tag(tags.nodes[animation],0x0c,0x11)) out.auto_key_position_animated=true;
                }
            }
            if(tag(n,3,0x18)) {
                for(auto material_index:n.children) if(tag(tags.nodes[material_index],5,0)) {
                    const auto material=read_material_group(tags,material_index);
                    out.background=material.color;out.background_animated=material.animated;
                }
            }
            if(tag(n,3,0x22)) {
                if(n.raw.size()!=1) throw std::runtime_error("invalid scene culling boolean");
                out.culling=n.raw[0]!=0;
            }
            if(tag(n,3,0x45)) {out.zsort=le32(n.raw);if(out.zsort==1) out.zsort=0x10002;}
            if(tag(n,3,0x25)) out.mask_invert=le32(n.raw);
            if(tag(n,3,0x39)) out.enable_shadows=le32(n.raw);
            if(tag(n,3,0x46)) {
                if(n.raw.size()!=1) throw std::runtime_error("invalid scene depth-buffer boolean");
                out.depth_buffer_enabled=n.raw[0]!=0;
            }
            if(tag(n,3,0x47)) {
                out.sort_priority.clear();
                for(std::size_t i=0;i<6;++i) {
                    const auto priority=le32(n.raw,i*4);out.sort_priority.push_back(priority);
                    if(priority==5) break;
                }
            }
            if(tag(n,3,0x58)) out.zsort_order_tolerance=f32(n.raw);
            if(tag(n,3,0x0b)) {
                const auto slot=le32(n.raw);
                if(slot>=out.lights.size()) throw std::runtime_error("invalid scene light slot");
                auto& light=out.lights[slot];
                const auto scan=[&](auto&& self,std::size_t index)->void {
                    const auto& field=tags.nodes[index];
                    if(field.group==0x0c) {light.has_animation=true;return;}
                    if(tag(field,4,1)) light.position=vec3(field.raw);
                    if(tag(field,4,2)) light.direction=vec3(field.raw);
                    if(tag(field,5,6)) {
                        auto rgb=vec3(field.raw);light.color={rgb.x,rgb.y,rgb.z};
                    }
                    if(field.group==8) switch(field.subtype) {
                        case 1: light.type=le32(field.raw);break;
                        case 2: light.active=le32(field.raw);break;
                        case 3: (void)f32(field.raw);light.cutoff=90;break;
                        case 4: light.exponent=f32(field.raw);break;
                        case 5: light.name=pstr(field.raw);break;
                        case 7: light.position_tracking=le32(field.raw)!=0;break;
                        case 9: light.rotation_tracking=le32(field.raw)!=0;break;
                        case 11: light.constant_attenuation=f32(field.raw);break;
                        case 12: light.linear_attenuation=f32(field.raw);break;
                        case 13: light.quadratic_attenuation=f32(field.raw);break;
                    }
                    for(auto nested:field.children) self(self,nested);
                };
                for(auto nested:n.children) scan(scan,nested);
            }
        }
    }
    for (const auto& node : tags.nodes) {
        if (!tag(node,0x0d,0)) continue;
        std::size_t slot=out.cameras.size();
        auto owner=node.parent;
        while(owner && !tag(tags.nodes[owner],3,0x1c) && !tag(tags.nodes[owner],3,0x11) && !tag(tags.nodes[owner],3,0)) owner=tags.nodes[owner].parent;
        if(owner && tag(tags.nodes[owner],3,0x11)) continue; // legacy four-camera path, not 031C render-camera records
        if(owner && tag(tags.nodes[owner],3,0x1c)) slot=le32(tags.nodes[owner].raw);
        if(slot>=16) throw std::runtime_error("invalid render camera slot");
        if(out.cameras.size()<=slot) out.cameras.resize(slot+1);
        auto& camera=out.cameras[slot];
        // Rendercamera::Load 00627D30 reads a flat token stream (D0E/D11/D12/D14/D19..D1F after D0D included; D08 reads the next
        // token 0401 into the direction). Rendercamera::Save 0061EB00 leaves the fixed-grammar mark D0D (and the optional D0B)
        // unclosed, so D0E, D11, D12 and D19..D1F nest below it in the tag tree (docs/EXPERT_RECORD_CHAIN.md describes the same
        // defect for EXPERT): walk every group-0x0d descendant. The position (4:1) is only a direct child; the D08 direction block
        // holds its own 4:1.
        const auto read_camera_fields=[&](auto&& self,std::size_t parent_index,bool top)->void {
        for (auto child : tags.nodes[parent_index].children) {
            const auto& n = tags.nodes[child];
            if (top && tag(n,4,1)) camera.position = vec3(n.raw);
            if (n.group != 0x0d) continue;
            if (n.subtype==0x08) continue; // direction block (own 4:1 payload)
            switch(n.subtype) {
                case 1: camera.pan = f32(n.raw); break;
                case 2: camera.tilt = f32(n.raw); break;
                case 3:
                    camera.fovy = f32(n.raw);
                    // Rendercamera::Load 627D30 resets out-of-range values;
                    // it does not clamp to the closest endpoint.
                    if(camera.fovy<0.001 || camera.fovy>179.999) camera.fovy=45;
                    break;
                case 7: camera.twist = f32(n.raw); break;
                case 0x0d: camera.projection = le32(n.raw); break;
                case 0x0e:
                    if(n.raw.empty()) throw std::runtime_error("empty external camera flag");
                    camera.use_external=n.raw[0]!=0;break;
                case 0x0f: camera.center_x_percent = f32(n.raw); break;
                case 0x10: camera.center_y_percent = f32(n.raw); break;
                case 0x19:
                    for(std::size_t i=0;i<4;++i) camera.ortho_bounds[i]=f32(n.raw,i*4);
                    break;
            }
            self(self,child,false);
        }
        };
        read_camera_fields(read_camera_fields,static_cast<std::size_t>(&node-tags.nodes.data()),true);
    }
    for (const auto& node : tags.nodes) {
        if (tag(node, 0x0c, 0x18)) ++out.stage_count;
    }
    for (const auto& node : tags.nodes) {
        if (!tag(node, 0x0c, 0x15) || node.raw.size() < 12) continue;
        const auto length = le32(node.raw, 8);
        if (length > node.raw.size() - 12) {
            throw std::runtime_error("truncated timeline name");
        }
        out.timelines.push_back({
            std::string(reinterpret_cast<const char*>(node.raw.data() + 12), length),
            f32(node.raw, 0), f32(node.raw, 4),false,false,{},
        });
        // Leaf wrappers may nest in recovered trees; find the owning director.
        auto owner = node.parent;
        while (owner && !tag(tags.nodes[owner], 0x0c, 0x14)) owner = tags.nodes[owner].parent;
        if (owner) {
            const auto scan = [&](auto&& self, std::size_t index) -> void {
                const auto& item = tags.nodes[index];
                if(tag(item,0x0c,0x16)) {
                    read_event_keys(tags,index,out.timelines.back().events);return;
                }
                if(tag(item,0x0c,0x52)) {
                    // AN_ACTION::Load 40F210 / AN_CHANNEL_ACTION::Load / AN_KEY_ACTION::Load 447E40; the 1201 name is an ancestor in the nested leaf tree
                    scene::ActionChannel channel;
                    for(auto up=item.parent;up;up=tags.nodes[up].parent) {
                        if(tag(tags.nodes[up],0x12,0x01)) {channel.name=pstr(tags.nodes[up].raw);break;}
                        if(tag(tags.nodes[up],0x0c,0x14)) break;
                    }
                    for(const auto key_index:item.children) {
                        if(!tag(tags.nodes[key_index],0x0c,0x53)) continue;
                        scene::ActionKey key;
                        const auto fields=[&](auto&& next,std::size_t at)->void {
                            const auto& n=tags.nodes[at];
                            if(tag(n,0x0c,0x01)) key.text=pstr(n.raw);
                            else if(tag(n,0x0c,0x02) && n.raw.size()>=4) key.time=f32(n.raw);
                            else if(tag(n,0x0c,0x1f)) key.name=leaf_string(n);
                            else if(tag(n,0x0c,0x54) && n.raw.size()>=4) key.mode=std::bit_cast<std::int32_t>(le32(n.raw));
                            else if(tag(n,0x0c,0x6c) && n.raw.size()>=4) key.direction=std::bit_cast<std::int32_t>(le32(n.raw));
                            else if(tag(n,0x0c,0x74) && !n.raw.empty()) key.use_count_down=n.raw[0]!=0;
                            else if(tag(n,0x0c,0x75) && n.raw.size()>=4) key.count_down_value=std::bit_cast<std::int32_t>(le32(n.raw));
                            for(auto child:n.children) if(!tag(tags.nodes[child],0x0c,0x53)) next(next,child);
                        };
                        fields(fields,key_index);
                        channel.keys.push_back(std::move(key));
                    }
                    out.timelines.back().actions.push_back(std::move(channel));
                }
                if (tag(item, 0x0c, 0x30) || tag(item, 0x0c, 0x6d)) {
                    if (item.raw.size() != 1) throw std::runtime_error("invalid director flag");
                    if (item.subtype == 0x30) out.timelines.back().open = item.raw[0] != 0;
                    else out.timelines.back().auto_start = item.raw[0] != 0;
                }
                for (auto child : item.children) {
                    if (!tag(tags.nodes[child], 0x0c, 0x14)) self(self, child);
                }
            };
            scan(scan, owner);
        }
    }
    read_sound_tracks(tags,out);
    for (std::size_t index = 0; index < tags.nodes.size(); ++index) {
        if (tag(tags.nodes[index], 0x03, 0x02)) {
            std::map<std::size_t,std::size_t> owners;
            read_list(tags, index, std::nullopt, out,owners);
            if (out.containers.empty() && !allow_empty) {
                throw std::runtime_error("scene container list is empty");
            }
            read_function_plugins(tags,out,owners);
            return out;
        }
    }
    throw std::runtime_error("scene container list not found");
}

Scene read_group_geometry(const peak::File& file,const peak::TagTree& tags) {
    if(file.header.kind!="Peak_Geom") throw std::runtime_error("geometry reader requires Peak_Geom");
    for(const auto root:tags.nodes.at(0).children) {
        if(!tag(tags.nodes[root],6,0)) continue;
        std::optional<std::uint32_t> type;
        std::optional<std::size_t> list;
        for(const auto child:tags.nodes[root].children) {
            if(tag(tags.nodes[child],2,0x15)) type=le32(tags.nodes[child].raw);
            if(tag(tags.nodes[child],3,2)) list=child;
        }
        if(!type) throw std::runtime_error("pooled geometry has no type");
        // GEOMETRY::operator= 4B1020: type 0 has no GEOM_BASE data and copies its SCENETREE.
        if(*type!=0) throw std::runtime_error("pooled geometry type "+std::to_string(*type)+" not reconstructed");
        if(!list) throw std::runtime_error("group geometry has no container tree");
        Scene out;
        std::map<std::size_t,std::size_t> owners;
        read_list(tags,*list,std::nullopt,out,owners);
        if(out.containers.empty()) throw std::runtime_error("group geometry container tree is empty");
        read_function_plugins(tags,out,owners);
        return out;
    }
    throw std::runtime_error("Peak_Geom geometry record not found");
}

std::optional<DynamicImage> read_dynamic_image(const peak::TagTree& tags) {
    for(std::size_t root=0;root<tags.nodes.size();++root) {
        if(!tag(tags.nodes[root],7,0)) continue;
        DynamicImage result;
        const auto scan=[&](auto&& self,std::size_t at)->void {
            const auto& n=tags.nodes.at(at);
            if(at!=root && (tag(n,7,0) || tag(n,7,0x48))) return;
            if(tag(n,7,0x62)) {
                if(n.raw.size()!=1) throw std::runtime_error("invalid picture force-free flag");
                result.force_free_image_data_after_define=n.raw[0]!=0;
            }
            if(n.group==7 && (n.subtype==0x13 || n.subtype==0x14) && n.raw.size()==4) (n.subtype==0x13?result.width:result.height)=le32(n.raw);
            if(n.group==7 && (n.subtype==0x12 || (n.subtype>=0x15 && n.subtype<=0x17))) {
                if(n.raw.size()!=4) throw std::runtime_error("invalid dynamic picture integer");
                const auto value=le32(n.raw);
                switch(n.subtype) {
                    case 0x12:result.type=value;break;
                    case 0x15:result.format=value;break;
                    case 0x16:result.width_mode=value;break;
                    case 0x17:result.height_mode=value;break;
                }
            }
            for(auto child:n.children) self(self,child);
        };
        scan(scan,root);
        if(result.type) return result;
        return std::nullopt;
    }
    return std::nullopt;
}

std::optional<SubsceneImage> read_subscene_image(const peak::TagTree& tags) {
    for(std::size_t index=0;index<tags.nodes.size();++index) {
        if(!tag(tags.nodes[index],7,0x48)) continue;
        SubsceneImage result;
        const auto scan=[&](auto&& self,std::size_t at)->void {
            const auto& n=tags.nodes.at(at);
            const auto integer=[&]() {
                if(n.raw.size()!=4) throw std::runtime_error("invalid subscene image integer");
                return le32(n.raw);
            };
            const auto flag=[&]() {
                if(n.raw.size()!=1) throw std::runtime_error("invalid subscene image flag");
                return n.raw[0]!=0;
            };
            const auto number=[&]() {return std::bit_cast<float>(integer());};
            if(n.group==7) switch(n.subtype) {
                case 0x49:result.scene_type=integer();break;
                case 0x4a:result.viewer=integer();break;
                case 0x4b:result.camera=integer();break;
                case 0x4c:result.light=integer();break;
                case 0x4f:result.update_mode=integer();break;
                case 0x50:result.always_visible=flag();break;
                case 0x52:result.draw_me=flag();break;
                case 0x53:result.crop_mode=integer();break;
                case 0x54:result.crop_width=number();break;
                case 0x55:result.crop_height=number();break;
                case 0x56:result.crop_x=number();break;
                case 0x57:result.crop_y=number();break;
                case 0x4e:  // a counted string: length, then the characters
                    if(n.raw.size()<4 || n.raw.size()<4+std::size_t(le32(n.raw))) throw std::runtime_error("invalid subscene scene name");
                    result.scene_name.assign(reinterpret_cast<const char*>(n.raw.data()+4),le32(n.raw));
                    break;
            }
            for(auto child:n.children) self(self,child);
        };
        scan(scan,index);return result;
    }
    return std::nullopt;
}

Georeference read_georeference(const peak::TagTree& tags,std::size_t index) {
    const auto& root=tags.nodes.at(index);
    if(!tag(root,0x23,0)) throw std::invalid_argument("expected georeference record");
    Georeference result;result.serialized.nodes.emplace_back();
    // GeoRef::Load 4C7040 selects the last recognized direct subtype. Other
    // payloads remain intact for the corresponding projection-specific loader.
    for(auto child:root.children) {
        const auto& n=tags.nodes.at(child);
        const auto token=(unsigned(n.group)<<8)|n.subtype;
        switch(token) {
            case 0x2a01:result.type=1;break;
            case 0x2a00:result.type=2;break;
            case 0x2500:result.type=3;break;
            case 0x2400:result.type=4;break;
            case 0x2700:result.type=5;break;
            case 0x2a0c:result.type=6;break;
            case 0x2a10:result.type=7;break;
            case 0x2a1c:result.type=8;break;
        }
    }
    const auto copy=[&](auto&& self,std::size_t from,std::size_t parent)->void {
        const auto& original=tags.nodes.at(from);const auto to=result.serialized.nodes.size();
        result.serialized.nodes.push_back({original.group,original.subtype,parent,{},original.raw});
        result.serialized.nodes[parent].children.push_back(to);
        for(auto child:original.children) self(self,child,to);
    };
    copy(copy,index,0);return result;
}

}  // namespace videlicet::scene

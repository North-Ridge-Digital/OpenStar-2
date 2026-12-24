#include "videlicet/text_effect.hpp"
#include "text_effect_random.hpp"
#include "text_effect_order.hpp"
#include "videlicet/text.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace videlicet::render {
namespace {
// TextFxAlpha.evp 100010A0. Retain its unusual outside-interval results.
double transition(float a,float b,float x,bool smooth) {
    if(b<a) std::swap(a,b);
    if(smooth) {
        if(x<a) return 0;
        if(x>b || a==b) return 1;
        return (std::sin((double(x)-a)*std::numbers::pi/(double(b)-a)+std::numbers::pi/2)+1)*0.5;
    }
    if(x<a) return 1;
    if(x>b || a==b) return 0;
    return 1-(double(x)-a)/(double(b)-a);
}
// GEOM_TEXT::get_character_position 5FAB70 (api__get_text_property 601830 mask 0x80): the records the plain rebuild 4AE870
// writes after vertical alignment and before the character-property transforms, indexed like plain_text_codes. The rebuild
// walks the character containers: a newline before another placed glyph gets a zero record (not a line-end cursor), and
// the walk ends after the last placed glyph, so the records from there on (the trailing line feed's) keep the values of
// the instance's earlier texts, zero when never written (Instance::character_position_records).
std::vector<std::array<float,2>> character_positions(const runtime::Instance& instance,std::size_t container,const Font& font,
                                                     const scene::Container::TextState& state,const std::string& text,const std::vector<unsigned>& codes,
                                                     const std::vector<scene::Container::TextState::CharacterProperties>& properties) {
    const auto count=codes.size();
    PlainTextOptions options;
    options.horizontal=*state.orientation;options.vertical=state.vertical_orientation;
    options.kerning=state.kerning;options.line_spacing=state.line_spacing;
    options.word_spacing=state.word_spacing;options.fixed_kerning=state.fixed_kerning;
    for(const auto& p:properties) options.character_kerning.push_back(p.kerning);
    if(const auto it=state.stored_fields.find(0x5a);it!=state.stored_fields.end()) {
        if(it->second.size()!=1) throw std::runtime_error("invalid text alignment character");
        options.alignment_character=it->second[0];
    }
    std::vector<std::array<float,2>> positions(count);
    for(const auto& placed:layout_plain_text(font,text,options))
        positions.at(placed.index)={placed.x,placed.y};
    std::size_t written=0;
    for(std::size_t k=0;k<count;++k) if(codes[k]!=10) written=k+1;
    auto& records=instance.character_position_records(container);
    if(records.size()<count) records.resize(count);
    for(std::size_t k=0;k<written;++k) records[k]=codes[k]==10?std::array<float,2>{}:positions[k];
    return {records.begin(),records.begin()+std::ptrdiff_t(count)};
}

// TextFxArrange.evp's 4x4 float matrix (identity 10002810) and its three rotations; each rotates two rows by an angle in
// degrees, skipped when the angle is 0. The mixed float / double arithmetic is the SSE code's.
struct ArrangeMatrix {
    float m[16]{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    // 10002BB0: rows 0 and 1 (about z)
    void rotate_z(float degrees) {
        if(degrees==0) return;
        const float angle=float(degrees*0.0174532925199433);
        const float c=float(std::cos(double(angle))),s=float(std::sin(double(angle)));
        for(int k=0;k<4;++k) {
            const double a=m[k],b=m[4+k];
            m[k]=float(a*c+b*s);
            m[4+k]=float(b*c-a*s);
        }
    }
    // 10002A10: rows 0 and 2 (about y)
    void rotate_y(float degrees) {
        if(degrees==0) return;
        const float angle=float(degrees*0.0174532925199433);
        const float c=float(std::cos(double(angle))),s=float(std::sin(double(angle)));
        for(int k=0;k<4;++k) {
            const double a=m[k],b=m[8+k];
            m[k]=float(a*c-b*s);
            m[8+k]=float(b*c+a*s);
        }
    }
    // 10002870: rows 1 and 2 (about x)
    void rotate_x(float degrees) {
        if(degrees==0) return;
        const float angle=float(degrees*0.0174532925199433);
        const float c=float(std::cos(double(angle))),s=float(std::sin(double(angle)));
        for(int k=0;k<4;++k) {
            const double a=m[4+k],b=m[8+k];
            m[4+k]=float(a*c+b*s);
            m[8+k]=float(b*c-a*s);
        }
    }
    // 10002D50: Euler angles in degrees (x, y, z); left at their incoming values (0) when a row is degenerate
    scene::Vec3 euler() const {
        float x=0,y=0,z=0;
        const double m00=double(m[0]*m[0]);
        const float row0=float(double(m[1]*m[1])+m00+double(m[2]*m[2]));
        const float row1=m[4]*m[4]+m[5]*m[5]+m[6]*m[6];
        const float row2=m[8]*m[8]+m[9]*m[9]+m[10]*m[10];
        if(row0>0.00000011920929f && row1>0.00000011920929f && row2>0.00000011920929f) {
            const float cy=float(std::sqrt(double(float(m[4]*m[4]/row1+m00/row0))));
            if(cy<=0.0000019073486f) {
                x=float(std::atan2(double(m[1]/float(std::sqrt(double(row0)))),double(m[5]/float(std::sqrt(double(row1))))));
                y=float(std::atan2(double(m[8]/float(std::sqrt(double(row2)))),double(cy)));
                z=0;
            } else {
                x=float(std::atan2(double(-m[9]),double(m[10])));
                y=float(std::atan2(double(m[8]/float(std::sqrt(double(row2)))),double(cy)));
                z=float(std::atan2(double(-m[4]/float(std::sqrt(double(row1)))),double(m[0]/float(std::sqrt(double(row0))))));
            }
        }
        return {float(x*57.29578018188477),float(y*57.29578018188477),float(z*57.29578018188477)};
    }
};

// TextFxArrange.evp (HD unit; Vizrt TextFx) PLUGIN_EXEC_PER_FIELD 10001F70 -> 100014D0. Parameters in registration order
// (PLUGIN_INIT 10001090): offset, scale, shape (Circle / Wave), diameter, wave_length, wave_width, wave_height, shift,
// damping, positioning (Relative / Absolute), direction (Clockwise / Counterclockwise), rotation, align, justify.
// Per field it reads each character's layout position (mask 0x80) for i < number_of_characters, takes the x range, adds the
// width (font bbox urx - llx, api__get_font_char_width 5EF8F0) of the last text byte with a nonzero width, and writes
// position (mask 1) plus, with align or a nonzero rotation, rotation and the anchor code 7 with
// center_updates_position (mask 2|8). The text bytes are indexed by character number, as the plugin does. The plugin skips
// a field whose parameters, orientation and text are unchanged; the result is the same, so every field is computed here.
void arrange(const runtime::Instance& instance,std::size_t id,const Font& font,const scene::Container::TextState& state,const std::string& text,
             std::size_t count,const std::vector<std::array<float,2>>& positions,
             std::vector<scene::Container::TextState::CharacterProperties>& properties) {
    const auto real=[&](const char* name,float fallback) {
        const float value=instance.function_float(id,name).value_or(fallback);
        if(!std::isfinite(value)) throw std::runtime_error("nonfinite TFxArrange parameter");
        return value;
    };
    const auto integer=[&](const char* name,int fallback) {return instance.function_integer(id,name).value_or(fallback);};
    const auto flag=[&](const char* name,bool fallback) {
        if(const auto b=instance.function_bool(id,name)) return *b;
        return instance.function_integer(id,name).value_or(fallback?1:0)!=0;
    };
    const float offset=real("offset",0),scale=real("scale",100),diameter=real("diameter",500),wave_length=real("wave_length",300);
    const float wave_width=real("wave_width",100),wave_height=real("wave_height",100),shift=real("shift",0),damping=real("damping",0);
    const float rotation=real("rotation",0);
    const int shape=integer("shape",0),positioning=integer("positioning",0),direction=integer("direction",0);
    const bool align=flag("align",true),justify=flag("justify",false);
    const int orientation=int(*state.orientation);
    const auto width=[&](std::size_t index) {
        // the text string's byte, sign-extended (char) as the plugin passes it
        if(index>text.size()) throw std::runtime_error("TFxArrange character beyond the text");
        const int code=index<text.size()?int(static_cast<signed char>(text[index])):0;
        const auto box=font_character_bbox(font,code);
        return float(double(box[2])-double(box[0]));
    };
    std::vector<float> xs(count);
    float low=100000000.0f,high=-100000000.0f;
    for(std::size_t n=0;n<count;++n) {
        xs[n]=positions[n][0];
        if(double(low)>double(xs[n])) low=xs[n];
        if(double(high)<double(xs[n])) high=xs[n];
    }
    for(std::size_t n=count;n-->0;) {
        const float w=width(n);
        if(w!=0) {high=w+high;break;}
    }
    const bool rotating=align || rotation!=0;
    properties.resize(std::max(properties.size(),count));
    const auto write=[&](std::size_t n,float x,float y,ArrangeMatrix* matrix,double angle_degrees) {
        auto& p=properties[n];
        p.use_position=1;p.position={x,y,0};
        if(!rotating) return;
        if(matrix) {
            *matrix=ArrangeMatrix{};
            matrix->rotate_z(float(angle_degrees));
            if(direction==1) matrix->rotate_y(180);
            matrix->rotate_x(rotation);
            p.rotation=matrix->euler();
        } else p.rotation={rotation,0,0};
        p.use_rotation=1;
        p.use_center=7;p.center={};p.center_updates_position=true;
    };
    ArrangeMatrix matrix;
    if(shape==1) {
        const double total=double(high)-double(low);
        const double radius=total/(double(wave_length+wave_length)*3.141592653589793/100.0);
        const double step_scale=double(scale)/100.0;
        double travelled=0,previous_y=0;
        for(std::size_t n=0;n<count;++n) {
            double arc;
            if(n!=0) arc=(double(xs[n])-double(xs[n-1]))*step_scale;
            else {
                const double first=double(wave_width)*double(offset)/100.0;
                arc=(first+first)*3.141592653589793;
            }
            double step=arc/radius;
            double t=step+travelled;
            const double phase=(double(shift)/100.0+double(shift)/100.0)*3.141592653589793;
            const double amplitude=double(wave_height)/100.0;
            const auto curve=[&](double at,double frequency) {
                return std::sin(frequency*((at+phase)/double(wave_width)))*((1.0-double(damping)*at/total)*amplitude)*radius;
            };
            double y=curve(t,100.0);
            const double length=std::sqrt(radius*step*(radius*step)+(y-previous_y)*(y-previous_y));
            double corrected=step*arc/length;
            const double tolerance=arc/100.0;
            if(std::abs(length-arc)>tolerance) {
                for(int tries=0;tries<100;) {
                    t=corrected+travelled;
                    y=curve(t,100.0);
                    const double measured=std::sqrt(radius*corrected*(radius*corrected)+(y-previous_y)*(y-previous_y));
                    ++tries;
                    corrected=arc/measured*corrected;
                    if(std::abs(measured-arc)<=tolerance) break;
                }
            }
            const double ahead=t+0.0001745329251994329;
            const double x=t*radius;
            const double dx=radius*ahead-x;
            const double dy=curve(ahead,100.0)-y;
            const double norm=std::sqrt(dy*dy+dx*dx);
            double angle=std::acos(-(dy/norm));
            if(dx/norm<0.0) angle=-angle;
            angle=angle-1.570796326794897;
            travelled=t;
            previous_y=y;
            write(n,float(x),float(y),align?&matrix:nullptr,double(float(angle*180.0/3.141592653589793)));
        }
        return;
    }
    if(shape!=0) return;
    const double span=positioning!=0?double(high)-double(low):double(diameter)*6.283185307179586*0.5;
    const double per_unit=6.283185307179586/span*double(scale)/100.0;
    double start=6.283185307179586*double(offset)/100.0;
    if(positioning==0 && justify) {
        if(orientation==3) start=start-(double(high)-double(low))*(per_unit*0.5);
        else if(orientation==2) start=start-per_unit*(double(high)-double(low));
    }
    const float radius=float(0.5*double(diameter));
    for(std::size_t n=0;n<count;++n) {
        const float w=width(n);
        double angle=(double(xs[n])-double(low))*per_unit+start;
        if(direction==1) angle=-angle;
        const double half=double(w)*per_unit*0.5;
        const double facing=direction!=0?angle-half:half+angle;
        write(n,float(std::sin(angle)*radius),float(std::cos(angle)*radius),align?&matrix:nullptr,double(float(facing*-180.0/3.141592653589793)));
    }
}
}
std::vector<scene::Container::TextState::CharacterProperties>
text_effect_properties(const runtime::Instance& instance,std::size_t container,const Font* font) {
    const auto& source=instance.source();
    const auto& state=source.containers.at(container).text_state;
    if(!state) return {};
    auto properties=state->character_properties;
    for(std::size_t id=0;id<source.function_plugins.size();++id) {
        const auto& plugin=source.function_plugins[id];
        const bool is_alpha=plugin.name=="TFxAlpha",is_scale=plugin.name=="TFxScale",is_rotate=plugin.name=="TFxRotate";
        if(plugin.container==container && plugin.name=="TFxArrange" && plugin.stored_flag) {
            if(!font || !state->orientation || state->box_active)
                throw std::runtime_error("TFxArrange requires unboxed text and stored font metrics");
            const auto text=effective_text(instance,container);
            const auto codes=plain_text_codes(text);
            arrange(instance,id,*font,*state,text,codes.size(),character_positions(instance,container,*font,*state,text,codes,properties),properties);
            continue;
        }
        if(plugin.container!=container || !(is_alpha || is_scale || is_rotate)) continue;
        const auto real=[&](const char* name,float fallback) {
            const float value=instance.function_float(id,name).value_or(fallback);
            if(!std::isfinite(value)) throw std::runtime_error("nonfinite TFxAlpha parameter");
            return value;
        };
        const auto integer=[&](const char* name,int fallback) {
            return instance.function_integer(id,name).value_or(fallback);
        };
        const auto boolean=[&](const char* name,bool fallback) {
            return instance.function_bool(id,name).value_or(fallback);
        };
        const int text_order=integer("iTextOrder",0);
        const int direction=integer("direction",0),mode=integer("progress_type",0);
        if(direction<0 || direction>6 || mode<0 || mode>1) throw std::runtime_error("unsupported TFxAlpha mode");
        const bool ignore_space=boolean("ignore_space",true),ignore_newline=boolean("ignore_newline",true);
        const auto included=[&](unsigned c) {
            return !(ignore_space && c==' ') && !(ignore_newline && (c=='\n' || c=='\r'));
        };
        // 4A9F40 writes the filtered font-code count to TEXT+DC, returned by
        // 5FAB60. Match layout's control filtering and set_text's trailing LF.
        const auto text=effective_text(instance,container);
        const auto codes=plain_text_codes(text);
        std::vector<std::size_t> order(codes.size());
        std::iota(order.begin(),order.end(),0);
        if(text_order>0) {
            if(text_order>2 || !font || !font->outline_done || !state->orientation || state->box_active)
                throw std::runtime_error("TFxAlpha sorted order requires unboxed text and stored font metrics");
            const auto positions=character_positions(instance,container,*font,*state,text,codes,properties);
            std::array<float,4> m{};
            if(font->first_character<=77 && font->last_character>=77) m=font->characters[77].bounds;
            else if(font->which_font>0) {
                if(const auto* glyph=find_font_character(*font,77);glyph && glyph->code!=0) m=glyph->bounds;
            }
            const int dir=integer(text_order==1?"text_dir_ltr":"text_dir_utd",text_order==1?1:0);
            if(dir<0 || dir>1) throw std::runtime_error("invalid TFxAlpha text direction");
            order=detail::textfx_position_order(positions,(m[2]-m[0])*0.5f,(m[3]-m[1])*0.5f,
                                                unsigned(text_order==1?dir:dir+2));
        }
        const auto count=std::count_if(codes.begin(),codes.end(),included);
        std::vector<std::size_t> random_order;
        if(direction==2) {
            // Rebuild-equivalent evaluation for diagnostic frames. The future
            // callback scheduler must retain/share CRT thread state and only
            // seed/consume it when the original rank cache is rebuilt.
            auto random_state=std::bit_cast<std::uint32_t>(std::int32_t(integer("random_seed_base",1)));
            random_order=detail::textfx_random_order(std::size_t(count),random_state);
        }
        const double step=mode==0 && count>0?99.9999/double(count):9.9999;
        const float total=mode==1?float(count)*float(step):100.0f;
        float progress=real("progress",0);
        if(mode==0 && progress>100) progress=100;
        const float range=real("effect_range",1);
        const float begin=is_alpha?real("alpha_begin",0):0,end=is_alpha?real("alpha_end",100):0;
        const bool smooth=integer("interpolate",1)!=0;
        const float wave_width=total/(float(count)+range);
        const float wave_outer=wave_width*range*0.5f;
        const float wave_inner=range*real("wave_center_size",25)*0.01f*wave_width*0.5f;
        float wave_position=wave_outer;
        float span=std::min(range,float(count))*float(step);
        if(mode==1 && total!=0) span=span/total*100.0f;
        const float compression=total!=0?(total-span)/total:0;
        properties.resize(std::max(properties.size(),codes.size()));
        std::size_t rank=0;
        for(std::size_t i=0;i<codes.size();++i) {
            double amount=1;
            if(included(codes[order[i]])) {
                if(direction==3) amount=progress>100?1:double(progress*0.01f);
                else if(direction==4) {
                    const float distance=std::abs(wave_position-progress);
                    amount=distance>=wave_outer?0:distance<wave_inner?1:transition(wave_inner,wave_outer,distance,smooth);
                    wave_position=wave_width+wave_position;
                } else {
                    double threshold=0;
                    if(direction==0) threshold=double(rank+1)*step;
                    if(direction==1) threshold=(double(count)-rank)*step;
                    if(direction==2) threshold=double(random_order[rank]+1)*step;
                    if(direction==5 || direction==6) {
                        threshold=std::abs(double(count)*0.5-double(rank))*step*2;
                        if(direction==6) threshold=99.9999-threshold;
                    }
                    const float edge=total-(total-float(threshold))*compression;
                    amount=edge>span+progress?0:progress>edge?1:transition(0,span,edge-progress,smooth);
                }
                ++rank;
            }
            // 100024C0 sets use_alpha=2/mask=0x20; 100018D0 writes
            // begin/end interpolation. api__set_text_property 601690 replaces
            // just use_alpha/alpha under this mask, preserving other fields.
            // Static mode passes the loop index rather than the sort-map entry.
            const auto target=direction==3?i:order[i];
            if(is_alpha) {
                properties[target].use_alpha=2;
                properties[target].alpha=float(((double(end)-begin)*amount+begin)*0.01);
                continue;
            }
            // TextFxScale.evp 10001B20 / TextFxRotate.evp 10001930: the per-character
            // virtual writes scaling (mask 4) or rotation (mask 2) with mode 1, plus
            // the anchor as center (mask 8) with the 4x3 anchor code table at
            // 1000605C indexed [3*anchor_v+anchor_h] (PLUGIN_EXEC_PER_FIELD).
            // api__set_text_property 601690 replaces only the masked fields.
            const auto lerp=[&](float from,float to){return float((double(to)-double(from))*amount+double(from));};
            auto& target_property=properties[target];
            if(is_scale) {
                const int axis=integer("use_axis",1);
                if(axis<0 || axis>6) throw std::runtime_error("invalid TFxScale axis");
                const bool x_on=axis==0 || axis==3 || axis==4 || axis==6;
                const bool y_on=axis==1 || axis==3 || axis==5 || axis==6;
                const bool z_on=axis==2 || axis==4 || axis==5 || axis==6;
                scene::Vec3 scale{1,1,1};
                if(boolean("lock_axis",true)) {
                    const float value=lerp(real("begin",0),real("end",1));
                    if(x_on) scale.x=value;
                    if(y_on) scale.y=value;
                    if(z_on) scale.z=value;
                } else {
                    if(x_on) scale.x=lerp(real("begin_x",0),real("end_x",1));
                    if(y_on) scale.y=lerp(real("begin_y",0),real("end_y",1));
                    if(z_on) scale.z=lerp(real("begin_z",0),real("end_z",1));
                }
                target_property.use_scaling=1;
                target_property.scaling=scale;
            } else {
                const int axis=integer("use_axis",1);
                if(axis<0 || axis>2) throw std::runtime_error("invalid TFxRotate axis");
                scene::Vec3 rotation{};
                const float value=lerp(real("begin",-90),real("end",0));
                (axis==0?rotation.x:axis==1?rotation.y:rotation.z)=value;
                target_property.use_rotation=1;
                target_property.rotation=rotation;
            }
            static constexpr int anchor_codes[12]{3,4,5,9,10,11,6,7,8,12,13,14};
            const int anchor_h=integer("anchor_h",1),anchor_v=integer("anchor_v",2);
            if(anchor_h<0 || anchor_h>2 || anchor_v<0 || anchor_v>3) throw std::runtime_error("invalid TextFx anchor");
            target_property.use_center=anchor_codes[3*anchor_v+anchor_h];
            target_property.center=scene::Vec3{};
            target_property.center_updates_position=false;
        }
    }
    return properties;
}
std::optional<std::string> text_write_output(const runtime::Instance& instance,std::size_t container) {
    const auto& source=instance.source();
    for(std::size_t id=0;id<source.function_plugins.size();++id) {
        const auto& plugin=source.function_plugins[id];
        if(plugin.container!=container || plugin.name!="TFxWrite") continue;
        const auto real=[&](const char* name,float fallback) {
            const float value=instance.function_float(id,name).value_or(fallback);
            if(!std::isfinite(value)) throw std::runtime_error("nonfinite TFxWrite parameter");
            return value;
        };
        const auto integer=[&](const char* name,int fallback) {return instance.function_integer(id,name).value_or(fallback);};
        const auto boolean=[&](const char* name,bool fallback) {return instance.function_bool(id,name).value_or(fallback);};
        std::string text=instance.function_multiline(id,"Text").value_or(instance.function_string(id,"Text").value_or(""));
        // PLUGIN_EXEC_PER_FIELD: an empty Text writes an empty string.
        if(text.empty()) return std::string{};
        const int direction=integer("direction",0),mode=integer("progress_type",0),effect=integer("effect",0);
        if(direction<0 || direction>6 || mode<0 || mode>1 || effect<0 || effect>3) throw std::runtime_error("unsupported TFxWrite mode");
        if(integer("iTextOrder",0)!=0) throw std::runtime_error("TFxWrite sorted text order not reconstructed");
        const bool ignore_space=boolean("ignore_space",true),ignore_newline=boolean("ignore_newline",true);
        const auto valid=[&](unsigned char c) { // 10001DF0
            return !(ignore_newline && (c==13 || c==10)) && !(ignore_space && c==32);
        };
        const std::size_t length=text.size();
        std::size_t count=0;
        for(const unsigned char c:text) if(valid(c)) ++count;
        std::vector<std::size_t> random_order;
        std::uint32_t rand_state=1; // MSVCR71 rand(), unseeded thread state
        if(direction==2) {
            // 10001FA0: srand(random_seed_base) and the shuffle leave the CRT state the Random effect continues from.
            rand_state=std::bit_cast<std::uint32_t>(std::int32_t(integer("random_seed_base",1)));
            random_order=detail::textfx_random_order(count,rand_state);
        }
        // 10001FA0: the same progression as TFxAlpha's direction/progress_type/effect_range parameters.
        const double step=mode==0 && count>0?99.9999/double(count):9.9999;
        const float total=mode==1?float(count)*float(step):100.0f;
        float progress=real("progress",0);
        if(mode==0 && progress>100) progress=100;
        const float range=real("effect_range",1);
        const bool smooth=integer("interpolate",1)!=0;
        const float wave_width=total/(float(count)+range);
        const float wave_outer=wave_width*range*0.5f;
        const float wave_inner=range*real("wave_center_size",25)*0.01f*wave_width*0.5f;
        float wave_position=wave_outer;
        float span=std::min(range,float(count))*float(step);
        if(mode==1 && total!=0) span=span/total*100.0f;
        const float compression=total!=0?(total-span)/total:0;
        const bool fill=boolean("fill_with_space",true);
        const float speed=real("effect_speed",90); // registered default 0x42B40000
        const int selection=integer("selection",0);
        const auto cursor=instance.function_string(id,"cursor").value_or("");
        const auto rand_scaled=[&](float scale) {return double(detail::textfx_random_next(rand_state))*scale*0.000030518509;};
        std::string out;std::size_t cursor_at=0,rank=0;
        for(std::size_t i=0;i<length;++i) {
            const unsigned char ch=static_cast<unsigned char>(text[i]);
            double amount=1;
            if(valid(ch)) {
                if(direction==3) amount=progress>100?1:double(progress*0.01f);
                else if(direction==4) {
                    const float distance=std::abs(wave_position-progress);
                    amount=distance>=wave_outer?0:distance<wave_inner?1:transition(wave_inner,wave_outer,distance,smooth);
                    wave_position=wave_width+wave_position;
                } else {
                    double threshold=0;
                    if(direction==0) threshold=double(rank+1)*step;
                    if(direction==1) threshold=(double(count)-rank)*step;
                    if(direction==2) threshold=double(random_order[rank]+1)*step;
                    if(direction==5 || direction==6) {
                        threshold=std::abs(double(count)*0.5-double(rank))*step*2;
                        if(direction==6) threshold=99.9999-threshold;
                    }
                    const float edge=total-(total-float(threshold))*compression;
                    amount=edge>span+progress?0:progress>edge?1:transition(0,span,edge-progress,smooth);
                }
                ++rank;
            }
            // 10001A80 per-character writer.
            if(amount>=1) {out+=char(ch);continue;}
            if(amount<=0 && effect!=0) {if(fill) out+=' ';continue;}
            switch(effect) {
            case 0: if(fill) out+=' ';break;
            case 1: { // Count: ascending through the character codes toward the real one (signed char: bytes >= 0x80 start at 0)
                int code=int(static_cast<signed char>(ch))-32;if(code<0) code=0;
                out+=char(static_cast<unsigned char>(std::int64_t(double(code)*amount)+32));
                break;
            }
            case 2: { // Random character from the selected set
                std::uint8_t value=0;
                switch(selection) {
                case 0: value=std::uint8_t(std::uint64_t(rand_scaled(10.0f)+48.0));break;
                case 1: value=std::uint8_t(std::uint64_t(rand_scaled(26.0f)+97.0));break;
                case 2: value=std::uint8_t(std::uint64_t(rand_scaled(26.0f)+65.0));break;
                case 3: case 4: {
                    value=std::uint8_t(std::uint64_t(rand_scaled(selection==3?52.0f:62.0f)));
                    if(selection==4 && value>0x33u) value=std::uint8_t(value-4);
                    else value=value<=0x19u?std::uint8_t(value+97):std::uint8_t(value+39);
                    break;
                }
                default: break;
                }
                out+=char(value);
                break;
            }
            case 3: // Cursor characters cycle through the cursor string; an empty cursor writes its NUL, which ends the text
                out+=cursor.empty()?'\0':cursor[cursor_at];
                if(++cursor_at>=cursor.size()) cursor_at=0;
                break;
            default: break;
            }
            if(effect==1 || effect==2) {
                // 10001A80 then sets the character's hold counter with one more rand() (fresh counters are never > 0 here).
                const float hold=float(1.0-double(speed)*0.01);
                (void)rand_scaled(float(hold*10.0));
            }
        }
        if(const auto nul=out.find('\0');nul!=std::string::npos) out.resize(nul);
        return out;
    }
    return std::nullopt;
}
std::string effective_text(const runtime::Instance& instance,std::size_t container) {
    if(auto written=text_write_output(instance,container)) return std::move(*written);
    return instance.text(container);
}
}

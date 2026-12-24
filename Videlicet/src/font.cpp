#include "videlicet/font.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <stdexcept>
namespace videlicet::render {
namespace {
using Bytes=std::vector<std::uint8_t>;
std::uint32_t integer(const Bytes& b,std::size_t pos=0,std::size_t width=4) {
    if(pos>b.size() || width>b.size()-pos) throw std::runtime_error("truncated font field");
    std::uint32_t value=0;
    for(std::size_t i=0;i<width;++i) value|=std::uint32_t(b[pos+i])<<(8*i);
    return value;
}
float number(const Bytes& b,std::size_t pos=0) {return std::bit_cast<float>(integer(b,pos));}
std::string string(const Bytes& b) {
    const auto size=integer(b);
    if(size>b.size()-4) throw std::runtime_error("truncated font string");
    return {reinterpret_cast<const char*>(b.data()+4),size};
}
CachedFontGeometry cached_geometry(const peak::TagTree& tree,const peak::TagNode& root) {
    CachedFontGeometry result;
    const auto metadata=[&](auto&& self,const peak::TagNode& parent)->void {
        for(auto child:parent.children) {
            const auto& n=tree.nodes[child];
            if(n.group!=2 || n.subtype==1 || n.subtype==2 || n.subtype==0x12 || n.subtype==0x31 || n.subtype==0x30) continue;
            if(n.subtype>=0x73 && n.subtype<=0x75) {
                if(n.raw.size()!=1) throw std::runtime_error("invalid font bounds override flag");
                result.bounds_override[n.subtype-0x73]=n.raw[0]!=0;
            }
            if(n.subtype==0x35 || n.subtype==0x36) {
                auto& bound=n.subtype==0x35?result.bounds_low:result.bounds_high;
                for(unsigned k=0;k<3;++k) bound[k]=number(n.raw,4*k);
                // 4B77F0's old-format fallback enables Y at the time 0235
                // is read, only when no axis flag is already enabled.
                if(n.subtype==0x35 && !result.bounds_override[0] && !result.bounds_override[1] && !result.bounds_override[2])
                    result.bounds_override[1]=true;
            }
            self(self,n);
        }
    };
    metadata(metadata,root);
    const auto descendants=[&](const peak::TagNode& parent) {
        std::vector<std::size_t> indices;
        const auto walk=[&](auto&& self,const peak::TagNode& n)->void {
            for(auto index:n.children) {indices.push_back(index);self(self,tree.nodes[index]);}
        };
        walk(walk,parent);return indices;
    };
    for(auto lane_index:root.children) {
        const auto& lane=tree.nodes[lane_index];
        if(lane.group!=2 || (lane.subtype!=1 && lane.subtype!=2 && lane.subtype!=0x12)) continue;
        unsigned lod=0;
        for(auto child:descendants(lane)) {
            const auto& node=tree.nodes[child];
            if(node.group!=2) continue;
            if(node.subtype==0x10) {lod=integer(node.raw);if(lod>=7) throw std::runtime_error("invalid cached font LOD");}
            if(node.subtype!=0x31) continue;
            CachedFontSubgeometry sub;
            std::uint32_t words=0;
            const Bytes* data=nullptr;
            for(auto field:descendants(node)) {
                const auto& n=tree.nodes[field];
                if(n.group!=2) continue;
                if(n.subtype==8) for(std::size_t i=0;i<3;++i)
                    sub.normal[i]=std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(integer(n.raw,i*2,2)));
                if(n.subtype==0x32) sub.draw_mode=static_cast<std::uint8_t>(integer(n.raw,0,1));
                if(n.subtype==0x33) words=integer(n.raw);
                if(n.subtype==0x34) data=&n.raw;
            }
            if(sub.draw_mode>7) throw std::runtime_error("invalid cached font draw mode");
            sub.word_count=words;
            if((!data && words) || (data && data->size()!=std::size_t(words)*4)) throw std::runtime_error("invalid cached font data size");
            if(data) {
                const bool texture=sub.draw_mode==2 || sub.draw_mode==3 || sub.draw_mode>=6;
                const bool color=sub.draw_mode>=4,normal=(sub.draw_mode&1)!=0;
                const std::size_t stride=12+(texture?4:0)+(color?4:0)+(normal?8:0);
                std::size_t offset=0;
                while(offset<data->size()) {
                    CachedFontBatch batch;batch.primitive=integer(*data,offset);
                    const auto count=integer(*data,offset+4);offset+=8;
                    if(count>(data->size()-offset)/stride) throw std::runtime_error("truncated cached font vertices");
                    batch.vertices.reserve(count);
                    const auto short_value=[&]() {
                        const auto v=std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(integer(*data,offset,2)));
                        offset+=2;return v;
                    };
                    for(std::size_t i=0;i<count;++i) {
                        CachedFontVertex v;
                        if(texture) for(auto& value:v.texture) value=short_value();
                        if(color) {v.color=integer(*data,offset);offset+=4;}
                        if(normal) for(auto& value:v.normal) value=short_value();
                        for(auto& value:v.position) {value=number(*data,offset);offset+=4;}
                        batch.vertices.push_back(v);
                    }
                    sub.batches.push_back(std::move(batch));
                }
            }
            result.subgeometry[{lane.subtype,lane.subtype==0x12?0:lod}]=std::move(sub);
        }
    }
    return result;
}
}
const CachedFontSubgeometry* select_font_subgeometry(const CachedFontGeometry& geometry,unsigned lane,unsigned lod) {
    if(lane!=1 && lane!=2 && lane!=0x12) throw std::runtime_error("invalid font geometry lane");
    if(lod>=7) throw std::runtime_error("invalid font detail level");
    if(lane==0x12) lod=0;
    for(;;) {
        const auto it=geometry.subgeometry.find({lane,lod});
        if(it!=geometry.subgeometry.end() && (it->second.word_count || lod==0 || lane==0x12)) return &it->second;
        if(lod==0 || lane==0x12) return nullptr;
        --lod;
    }
}
std::pair<std::array<float,3>,std::array<float,3>> font_geometry_bounds(const CachedFontGeometry& geometry,unsigned lod) {
    std::array<float,3> low{},high{};bool first=true;
    if(const auto* sub=select_font_subgeometry(geometry,2,lod))
        for(const auto& batch:sub->batches) for(const auto& v:batch.vertices) {
            if(first) {low=high=v.position;first=false;}
            for(unsigned k=0;k<3;++k) {low[k]=std::min(low[k],v.position[k]);high[k]=std::max(high[k],v.position[k]);}
        }
    for(unsigned k=0;k<3;++k) if(geometry.bounds_override[k]) {
        low[k]=geometry.bounds_low[k];high[k]=geometry.bounds_high[k];
    }
    return {low,high};
}
Font decode_font(const peak::File& file) {
    if(file.header.kind!="Peak_Font") throw std::runtime_error("font decoder requires Peak_Font");
    const auto tree=peak::parse_tags(file.payload);
    Font result;std::size_t glyph=0,contour=0,character=0;
    for(const auto& n:tree.nodes) {
        if(n.group==2 && n.subtype==0x30) {
            result.characters[character].geometry=cached_geometry(tree,n);
            result.characters[character].geometry.present=true;
        }
        if(n.group!=11) continue;
        const auto& b=n.raw;
        if((n.subtype>=0x12 && n.subtype<=0x16) || n.subtype==0x25) {
            const auto slot=n.subtype==0x25?0:n.subtype-0x12;
            if(n.subtype==0x12 && !result.atlases[0].alpha.empty()) continue;
            Font::Atlas atlas;unsigned format=0;
            const auto scan=[&](auto&& self,const peak::TagNode& node)->void {
                // PEAK's token tree may nest subsequent font fields beneath
                // this one. They are separate loader records, not part of
                // this picture; otherwise the final shadow overwrites all slots.
                // Repeated same-tag wrappers belong to the current picture.
                if(node.group==11 && node.subtype!=n.subtype) return;
                if(node.group==7) {
                    if(node.subtype==1) {atlas.width=integer(node.raw);atlas.height=integer(node.raw,4);}
                    if(node.subtype==2) format=integer(node.raw);
                    if(node.subtype==6) atlas.alpha=node.raw;
                }
                for(auto child:node.children) self(self,tree.nodes[child]);
            };
            scan(scan,n);
            if(!atlas.width || !atlas.height || atlas.width>8192 || atlas.height>8192 ||
               format!=0x1906 || atlas.alpha.size()!=std::size_t(atlas.width)*atlas.height)
                throw std::runtime_error("unsupported or malformed font alpha atlas");
            result.atlases[slot]=std::move(atlas);
        }
        if(n.subtype==1) result.family=string(b);
        if(n.subtype==2) result.name=string(b);
        if(n.subtype==3) result.outline_done=integer(b)!=0;
        if(n.subtype==0x2a) result.texture_flags=integer(b);
        if(n.subtype==7) result.first_character=integer(b,0,2);
        if(n.subtype==8) result.last_character=integer(b,0,2);
        if(n.subtype==0xa) for(std::size_t i=0;i<4;++i) result.bounds[i]=number(b,4*i);
        if(n.subtype==0xc) {
            character=integer(b);
            if(character>=256) throw std::runtime_error("invalid font character metrics index");
        }
        if(n.subtype==0xd) result.characters[character].used=integer(b,0,1)!=0;
        if(n.subtype==0xe) result.characters[character].name=string(b);  // Fonts::Load 0B0E: character_description[].name
        if(n.subtype==0xf) for(std::size_t i=0;i<2;++i) result.characters[character].advance[i]=number(b,4*i);
        if(n.subtype==0x10) for(std::size_t i=0;i<4;++i) result.characters[character].bounds[i]=number(b,4*i);
        if(n.subtype==0x11) {
            if(b.size()!=65536*4) throw std::runtime_error("invalid font pair-advance table size");
            result.pair_advances.resize(65536);
            for(std::size_t i=0;i<65536;++i) result.pair_advances[i]=number(b,4*i);
        }
        if(n.subtype==0x17) result.which_font=std::bit_cast<std::int32_t>(integer(b));
        if(n.subtype==0x1a) {
            const auto count=integer(b);
            if(count>65536) throw std::runtime_error("font glyph count exceeds limit");
            result.glyphs.resize(count+1); // original allocates tt_num_chars + 1
        }
        if(n.subtype==0x28) result.units_per_em=integer(b);
        if(n.subtype==0x29) result.scale=number(b);
        if(n.subtype==0x27) {
            const auto count=integer(b,0,2);
            if(b.size()!=2+4*count) throw std::runtime_error("invalid font character-map size");
            for(std::size_t i=0;i<count;++i)
                result.glyph_index_map.emplace(integer(b,2+4*i,2),integer(b,4+4*i,2));
        }
        if(n.subtype==0x23) {glyph=integer(b);if(glyph>=result.glyphs.size()) throw std::runtime_error("invalid font glyph index");}
        if(n.subtype<0x1b || n.subtype>0x24) continue;
        if(result.glyphs.empty()) throw std::runtime_error("font glyph data before allocation");
        auto& g=result.glyphs.at(glyph);
        switch(n.subtype) {
            case 0x1b:g.code=std::bit_cast<std::int32_t>(integer(b));break;
            case 0x1c: {
                const auto count=integer(b);if(count>65536) throw std::runtime_error("invalid font contour count");
                g.contours.resize(count);break;
            }
            case 0x1d:g.advance=number(b);break;
            case 0x1e:for(std::size_t i=0;i<4;++i) g.bounds[i]=number(b,i*4);break;
            case 0x24:contour=integer(b);if(contour>=g.contours.size()) throw std::runtime_error("invalid font contour index");break;
            case 0x1f: {
                auto& c=g.contours.at(contour);const auto count=integer(b,0,2);
                c.x.resize(count);c.y.resize(count);c.flags.resize(count);break;
            }
            case 0x20:case 0x21:case 0x22: {
                auto& c=g.contours.at(contour);
                if(b.size()!=c.x.size()*2) throw std::runtime_error("invalid font contour payload size");
                for(std::size_t i=0;i<c.x.size();++i) {
                    const auto value=static_cast<std::uint16_t>(integer(b,i*2,2));
                    if(n.subtype==0x22) c.flags[i]=value;
                    else (n.subtype==0x20?c.x:c.y)[i]=std::bit_cast<std::int16_t>(value);
                }
                break;
            }
        }
    }
    for(const auto& [code,index]:result.glyph_index_map)
        if(index>=result.glyphs.size()) throw std::runtime_error("font character-map glyph out of range");
    return result;
}
std::shared_ptr<const Font> load_font_file(const std::filesystem::path& path) {
    struct Entry {
        std::mutex mutex;
        std::uintmax_t size=0;
        std::filesystem::file_time_type modified{};
        std::shared_ptr<const Font> font;
    };
    static std::mutex index_mutex;
    static std::map<std::string,std::shared_ptr<Entry>> index;
    static constexpr std::size_t limit=48; // distinct font files held at once
    std::error_code error;
    const auto size=std::filesystem::file_size(path,error);
    const auto modified=std::filesystem::last_write_time(path,error);
    std::shared_ptr<Entry> entry;
    {
        std::lock_guard<std::mutex> lock(index_mutex);
        const auto key=path.generic_string();
        auto& slot=index[key];
        if(!slot) slot=std::make_shared<Entry>();
        entry=slot;
        if(index.size()>limit) // keep the cache bounded: drop entries nobody holds right now
            for(auto it=index.begin();it!=index.end();)
                if(it->first!=key && it->second.use_count()==1) it=index.erase(it);else ++it;
    }
    std::lock_guard<std::mutex> lock(entry->mutex);
    if(entry->font && entry->size==size && entry->modified==modified) return entry->font;
    auto font=std::make_shared<const Font>(decode_font(peak::load(path)));
    entry->font=font;entry->size=size;entry->modified=modified;
    return font;
}
std::optional<FontAtlasQuad> font_atlas_quad(const CachedFontSubgeometry& geometry) {
    // GetTextureFontsVertices 4B5A20 reads only the first primitive.
    if(geometry.draw_mode!=3 || geometry.batches.empty()) return std::nullopt;
    const auto& batch=geometry.batches.front();
    if(batch.primitive!=9 || batch.vertices.size()!=4) return std::nullopt;
    FontAtlasQuad result;
    for(std::size_t i=0;i<4;++i) {
        result.positions[i]=batch.vertices[i].position;
        result.texture_coordinates[i]={float(batch.vertices[i].texture[0]),float(batch.vertices[i].texture[1])};
    }
    return result;
}
const FontGlyph* find_font_character(const Font& font,std::int32_t code) {
    // find_character_code 487780 excludes the extra allocation slot.
    std::ptrdiff_t low=0,high=static_cast<std::ptrdiff_t>(font.glyphs.size())-2;
    while(low<=high) {
        const auto mid=(low+high)/2;
        const auto& glyph=font.glyphs[mid];
        if(glyph.code==code) return &glyph;
        if(glyph.code<=code) low=mid+1;else high=mid-1;
    }
    return nullptr;
}
float font_character_advance(const Font& font,std::int32_t code) {
    if(!font.outline_done) return 0;
    if(code>=font.first_character && code<=font.last_character) {
        if(code<0 || code>=256) throw std::runtime_error("font metrics character outside byte range");
        return font.characters[code].advance[0];
    }
    if(font.which_font<=0) return 0;
    const auto* glyph=find_font_character(font,code);
    return glyph && glyph->code!=0 ? glyph->advance : 0;
}
std::array<float,4> font_character_bbox(const Font& font,std::int32_t code) {
    if(!font.outline_done) return {};
    if(code>=font.first_character && code<=font.last_character) {
        if(code<0 || code>=256) throw std::runtime_error("font metrics character outside byte range");
        return font.characters[code].bounds;
    }
    if(font.which_font<=0) return {};
    const auto* glyph=find_font_character(font,code);
    return glyph && glyph->code!=0 ? glyph->bounds : std::array<float,4>{};
}
float font_pair_advance(const Font& font,std::int32_t first,std::int32_t second) {
    if(!font.outline_done) return 0;
    if(first>=font.first_character && first<=font.last_character &&
       second>=font.first_character && second<=font.last_character) {
        if(first<0 || first>=256 || second<0 || second>=256) throw std::runtime_error("font pair outside byte range");
        if(font.pair_advances.size()!=65536) throw std::runtime_error("font pair-advance table unavailable");
        return font.pair_advances[first*256+second];
    }
    return font_character_advance(font,first);
}
FontOutline flatten_font_contour(const FontContour& contour,float tolerance) {
    if(!std::isfinite(tolerance) || tolerance<=0) throw std::runtime_error("invalid font curve tolerance");
    if(contour.x.size()!=contour.y.size() || contour.x.size()!=contour.flags.size())
        throw std::runtime_error("mismatched font contour arrays");
    using Point=std::array<float,2>;
    std::vector<Point> points;
    auto flags=contour.flags;
    for(std::size_t i=0;i<flags.size();++i) {
        points.push_back({float(contour.x[i]),float(contour.y[i])});
    }
    FontOutline output;
    const auto line=[&](Point a,Point b) {
        if(output.size()>=1048576) throw std::runtime_error("font outline exceeds vertex limit");
        if(output.empty()) output.push_back({a[0]/10.0f,a[1]/10.0f});
        output.push_back({b[0]/10.0f,b[1]/10.0f});
    };
    const auto midpoint=[](Point a,Point b) -> Point {return {(a[0]+b[0])*0.5f,(a[1]+b[1])*0.5f};};
    std::function<void(Point,Point,Point,unsigned)> quadratic;
    quadratic=[&](Point a,Point b,Point c,unsigned depth) {
        Point mid{a[0]*0.25f+b[0]*0.5f+c[0]*0.25f,a[1]*0.25f+b[1]*0.5f+c[1]*0.25f};
        const auto chord=midpoint(a,c);
        const float dx=mid[0]-chord[0],dy=mid[1]-chord[1];
        if(double(tolerance)*tolerance<=dx*dx+dy*dy) {
            if(depth>=32) throw std::runtime_error("font curve subdivision exceeds limit");
            quadratic(a,midpoint(a,b),mid,depth+1);
            quadratic(mid,midpoint(b,c),c,depth+1);
        } else line(a,c);
    };
    std::function<void(Point,Point,Point,Point,unsigned)> cubic;
    cubic=[&](Point a,Point b,Point c,Point d,unsigned depth) {
        Point mid{(b[0]*3+a[0]+c[0]*3+d[0])*0.125f,(b[1]*3+a[1]+c[1]*3+d[1])*0.125f};
        const auto chord=midpoint(a,d);
        const float dx=mid[0]-chord[0],dy=mid[1]-chord[1];
        if(double(tolerance)*tolerance<=dx*dx+dy*dy) {
            if(depth>=32) throw std::runtime_error("font curve subdivision exceeds limit");
            Point left{(b[0]*2+a[0]+c[0])*0.25f,(b[1]*2+a[1]+c[1])*0.25f};
            Point right{(c[0]*2+b[0]+d[0])*0.25f,(c[1]*2+b[1]+d[1])*0.25f};
            cubic(a,midpoint(a,b),left,mid,depth+1);
            cubic(mid,right,midpoint(c,d),d,depth+1);
        } else line(a,d);
    };
    for(std::ptrdiff_t i=static_cast<std::ptrdiff_t>(points.size())-2;i>=0;--i) {
        if((flags[i]&3)==1) {
            if((flags[i+1]&3)==1) line(points[i+1],points[i]);
            else if((flags[i+1]&3)==0) {
                if(static_cast<std::size_t>(i+2)<points.size()) quadratic(points[i+2],points[i+1],points[i],0);
            } else if(static_cast<std::size_t>(i+3)<points.size()) cubic(points[i+3],points[i+2],points[i+1],points[i],0);
        } else if((flags[i+1]&3)==0) {
            if(static_cast<std::size_t>(i+2)>=points.size()) throw std::runtime_error("invalid font contour endpoint");
            const auto mid=midpoint(points[i+1],points[i]);
            quadratic(points[i+2],points[i+1],mid,0);
            points[i+1]=mid;flags[i+1]=1;
        }
    }
    return output;
}
}

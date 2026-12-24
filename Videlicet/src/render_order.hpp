#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <optional>
#include <limits>
#include <stdexcept>
#include <vector>

namespace videlicet::render::detail {
using Point3=std::array<float,3>;
// 58AD60/58A2D0: union transformed local-box corners, not transformed
// vertices or only the two endpoints. Negative scaling is valid here.
struct TreeBounds {
    Point3 low{100000,100000,100000},high{-100000,-100000,-100000};
    bool any=false;
    void add(Point3 from,Point3 to,const std::array<float,16>& matrix) {
        for(unsigned corner=0;corner<8;++corner) {
            Point3 p{};for(unsigned k=0;k<3;++k) p[k]=(corner&(1u<<k))?to[k]:from[k];
            for(unsigned row=0;row<3;++row) {
                const float value=matrix[row]*p[0]+matrix[4+row]*p[1]+matrix[8+row]*p[2]+matrix[12+row];
                low[row]=std::min(low[row],value);high[row]=std::max(high[row],value);
            }
        }
        any=true;
    }
};
// 4C4300 receives integer HALF viewport dimensions, including odd-size
// truncation. It rejects W<=0 but does not clip by projected Z.
inline std::optional<Point3> project_point(const std::array<float,16>& combined,Point3 point,
                                         unsigned width,unsigned height) {
    std::array<float,4> clip{};
    for(unsigned row=0;row<4;++row)
        clip[row]=combined[row]*point[0]+combined[4+row]*point[1]+combined[8+row]*point[2]+combined[12+row];
    if(!(clip[3]>0)) return std::nullopt;
    for(float value:clip) if(!std::isfinite(value)) return std::nullopt;
    const float half_x=static_cast<float>(width/2),half_y=static_cast<float>(height/2);
    return Point3{clip[0]/clip[3]*half_x+half_x,clip[1]/clip[3]*half_y+half_y,
                  static_cast<float>((double(clip[2])/clip[3]+1)*0.5)};
}
struct ProjectedBounds {
    Point3 low{std::numeric_limits<float>::max(),std::numeric_limits<float>::max(),std::numeric_limits<float>::max()};
    Point3 high{-std::numeric_limits<float>::max(),-std::numeric_limits<float>::max(),-std::numeric_limits<float>::max()};
    bool visible=false;
    unsigned failed_corners=0;
};
// CONTAINER::project_bounding_box 589710. This computes visibility/extents,
// not a replacement sort-node depth. A box crossing W=0 remains visible
// with ZERO extents; all-failed boxes retain the initial sentinel extents.
inline ProjectedBounds project_bounds(const std::array<float,16>& combined,Point3 low,Point3 high,
                                      unsigned width,unsigned height,bool expensive) {
    const std::array<Point3,8> corners{{high,{low[0],high[1],high[2]},
        {low[0],low[1],high[2]},{high[0],low[1],high[2]},
        {high[0],low[1],low[2]},low,{low[0],high[1],low[2]},{high[0],high[1],low[2]}}};
    const unsigned count=low[2]==high[2]?4:8;
    ProjectedBounds out;
    for(unsigned i=0;i<count;++i) {
        const auto p=project_point(combined,corners[i],width,height);
        if(!p) {++out.failed_corners;continue;}
        for(unsigned k=0;k<(expensive?3u:2u);++k) {
            out.low[k]=std::min(out.low[k],(*p)[k]);out.high[k]=std::max(out.high[k],(*p)[k]);
        }
    }
    if(out.failed_corners>0 && out.failed_corners<count) {
        out.low={};out.high={};out.visible=true;return out;
    }
    out.visible=out.low[0]<=float(width) && out.high[0]>=0 && out.low[1]<=float(height) && out.high[1]>=0;
    return out;
}
// Vertex3D::project 4C4300, specialized to local origin. The renderer's
// projection already contains the camera view; model is scene-only.
inline std::optional<float> projected_origin_depth(const std::array<float,16>& projection,
                                                  const std::array<float,16>& model) {
    float z=0,w=0;
    for(unsigned k=0;k<4;++k) {
        z+=projection[k*4+2]*model[12+k];
        w+=projection[k*4+3]*model[12+k];
    }
    if(!(w>0) || !std::isfinite(z) || !std::isfinite(w)) return std::nullopt;
    return static_cast<float>((double(z)/w+1)*0.5);
}
// TEXTURE::get_is_transparent 6697E0 uses format, not pixel alpha values.
inline bool alpha_pixel_format(unsigned format) {
    return format==0x1906 || format==0x190a || format==0x1908;
}
struct DepthNode {std::size_t container;float depth;};
// ZSortUtils 4764C0/476010: the 3-element swap network is not stable.
// Preserve it and the recursive split/merge order, rather than std::sort.
inline void depth_sort_impl(std::span<DepthNode> nodes,std::span<DepthNode> scratch,bool transparent) {
    const auto should_swap=[&](float a,float b){return transparent?b>a:a>b;};
    if(nodes.size()<=3) {
        if(nodes.size()>=2 && should_swap(nodes[0].depth,nodes[1].depth)) std::swap(nodes[0],nodes[1]);
        if(nodes.size()==3) {
            if(should_swap(nodes[0].depth,nodes[2].depth)) std::swap(nodes[0],nodes[2]);
            if(should_swap(nodes[1].depth,nodes[2].depth)) std::swap(nodes[1],nodes[2]);
        }
        return;
    }
    const auto mid=nodes.size()/2;
    depth_sort_impl(nodes.first(mid),scratch,transparent);
    depth_sort_impl(nodes.subspan(mid),scratch,transparent);
    std::size_t left=0,right=mid,out=0;
    while(left<mid && right<nodes.size()) {
        const bool take_left=transparent?nodes[right].depth<=nodes[left].depth:nodes[left].depth<=nodes[right].depth;
        scratch[out++]=take_left?nodes[left++]:nodes[right++];
    }
    while(left<mid) scratch[out++]=nodes[left++];
    while(right<nodes.size()) scratch[out++]=nodes[right++];
    std::copy_n(scratch.begin(),nodes.size(),nodes.begin());
}
inline void depth_sort(std::vector<DepthNode>& nodes,bool transparent) {
    std::vector<DepthNode> scratch(nodes.size());depth_sort_impl(nodes,scratch,transparent);
}

// 475830 stores a separate sublist and a boolean sort marker; that marker
// controls the child list, not where the group sorts in its parent list.
class TransparentLists {
    struct Node {
        std::size_t item=0;
        float depth=0;
        std::optional<std::size_t> sublist;
        bool sort_children=false;
    };
    std::vector<std::vector<Node>> lists_{1};
    void flatten_into(std::size_t list,bool active,bool depth_mode,std::vector<std::size_t>& out) const {
        const auto& nodes=lists_.at(list);
        std::vector<DepthNode> order;
        for(std::size_t i=0;i<nodes.size();++i) order.push_back({i,nodes[i].depth});
        if(active && depth_mode) depth_sort(order,true);
        for(const auto& index:order) {
            const auto& node=nodes[index.container];
            if(node.sublist) flatten_into(*node.sublist,node.sort_children,depth_mode,out);
            else out.push_back(node.item);
        }
    }
public:
    static constexpr std::size_t root=0;
    void add(std::size_t list,std::size_t item,float depth) {
        lists_.at(list).push_back({item,depth,std::nullopt,false});
    }
    std::size_t push(std::size_t parent,float depth,bool sort_children) {
        if(parent>=lists_.size()) throw std::out_of_range("invalid transparent parent list");
        const auto index=lists_.size();
        lists_.emplace_back();
        lists_[parent].push_back({0,depth,index,sort_children});
        return index;
    }
    // Full mode word follows ZSort::sort: legacy 1 normalizes to 0x10002.
    // Order/group-order comparison kernels are not implemented yet.
    std::vector<std::size_t> flatten(unsigned mode=0x10002) const {
        if(mode==1) mode=0x10002;
        const auto high=mode&0xffff0000u;
        if(high!=0 && high!=0x10000) throw std::invalid_argument("transparent order-aware mode not reconstructed");
        std::vector<std::size_t> result;
        flatten_into(root,true,high==0x10000,result);
        return result;
    }
};
}

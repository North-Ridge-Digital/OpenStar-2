#include "videlicet/road_labels.hpp"
#include "videlicet/msvc_sort.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <list>
#include <stdexcept>

namespace videlicet::road_labels {

// ---- Cut ---------------------------------------------------------------------
namespace {
struct Normalizer {
    Window w;
    // sub_10004A50
    double x(double v) const {return (v-w.west)/(w.east-w.west);}
    double y(double v) const {return (v-w.south)/(w.north-w.south);}
    // sub_10004CC0: the normalized box lies strictly inside the open unit square's extent.
    bool overlaps(double xmin,double xmax,double ymin,double ymax) const {
        return x(xmax)>0.0 && x(xmin)<1.0 && y(ymax)>0.0 && y(ymin)<1.0;
    }
    // sub_10004EB0: order the segment's corners first.
    bool segment_overlaps(std::array<double,2> a,std::array<double,2> b) const {
        return overlaps(std::min(a[0],b[0]),std::max(a[0],b[0]),std::min(a[1],b[1]),std::max(a[1],b[1]));
    }
};
// sub_100013B0.
Road make_road(char type,const std::string& label,const std::vector<std::int32_t>& starts,
               const std::vector<std::array<double,2>>& source,const CutParameters& p,const Normalizer& n) {
    Road road;
    road.type=type;
    // strncpy(label,src,6) then label[5]=0 (road.h Road ctor, VizTwcPlugins): at most 5 characters.
    road.label=label.substr(0,5);
    road.part_starts=starts;
    road.vertices.resize(source.size());
    road.cumulative.resize(source.size());
    double run=0;
    bool previous=false;
    std::size_t part=0;
    for(std::size_t i=0;i<source.size();++i) {
        road.vertices[i]={n.x(source[i][0]),n.y(source[i][1])};
        if(part<starts.size() && starts[part]==std::int32_t(i)) {previous=false;++part;}
        if(previous) {
            const double dx=(road.vertices[i][0]-road.vertices[i-1][0])*double(p.image_width);
            const double dy=(road.vertices[i][1]-road.vertices[i-1][1])*double(p.image_height);
            run=std::sqrt(dx*dx+dy*dy)+run;
        }
        road.cumulative[i]=std::int32_t(run);
        previous=true;
    }
    return road;
}
int type_priority(char type) {
    switch(type) {case 'I':return 4;case 'O':return 1;case 'S':return 2;case 'U':return 3;default:return 0;}
}
}

std::vector<Road> cut(const shapefile::File& shp,const shapefile::Table& dbf,const CutParameters& p,CutSummary* summary) {
    std::vector<Road> roads;
    CutSummary local;
    CutSummary& stats=summary?*summary:local;
    if(shp.shape_type!=3) return roads;
    const Normalizer n{p.window};
    const auto cell=[&](std::size_t row,std::size_t column)->std::string {
        if(row>=dbf.rows.size() || column>=dbf.rows[row].size()) return {};
        return dbf.rows[row][column];
    };
    for(std::size_t index=0;index<shp.records.size();++index) {
        const auto& record=shp.records[index];
        ++stats.records;
        if(record.parts.empty()) continue; // SHPObject.nParts <= 0
        const auto type_text=cell(index,p.type_column);
        const char type=type_text.empty()?'\0':type_text[0];
        const auto label=cell(index,p.label_column);
        // The record header's own box, normalized (sub_10004A50 on dfXMin/dfYMin, dfXMax/dfYMax).
        const double nxmin=n.x(record.bounds[0]),nymin=n.y(record.bounds[1]);
        const double nxmax=n.x(record.bounds[2]),nymax=n.y(record.bounds[3]);
        if(!(nxmax>0.0 && 1.0>nxmin) || !(nymax>0.0 && 1.0>nymin)) {++stats.ignored;continue;}
        std::vector<std::int32_t> starts;
        std::vector<std::array<double,2>> vertices;
        for(const auto& part:record.parts) {
            starts.push_back(std::int32_t(vertices.size()));
            vertices.insert(vertices.end(),part.begin(),part.end());
        }
        if(nxmin>=0.0 && nymin>=0.0 && nxmax<=1.0 && nymax<=1.0) {
            ++stats.full;
            roads.push_back(make_road(type,label,starts,vertices,p,n));
            continue;
        }
        ++stats.cut;
        // Segment-level cut: keep whole segments whose own box overlaps the window;
        // a gap or a part boundary starts a new part. No geometric clipping.
        std::vector<std::int32_t> kept_starts;
        std::vector<std::array<double,2>> kept;
        std::array<double,2> previous=vertices[0];
        bool new_part=true,have_previous=false;
        std::size_t part=1;
        for(std::size_t i=1;i<vertices.size();++i) {
            if(part<starts.size() && starts[part]==std::int32_t(i)) {have_previous=false;++part;}
            const auto current=vertices[i];
            if(have_previous && n.segment_overlaps(previous,current)) {
                if(new_part) {
                    kept_starts.push_back(std::int32_t(kept.size()));
                    kept.push_back(previous);
                    new_part=false;
                }
                kept.push_back(current);
            } else new_part=true;
            previous=current;
            have_previous=true;
        }
        if(!kept.empty()) roads.push_back(make_road(type,label,kept_starts,kept,p,n));
    }
    return roads;
}

bool road_before(const Road& a,const Road& b) {
    if(a.type==b.type) return a.length()>b.length();
    return type_priority(a.type)>type_priority(b.type);
}

void order(std::vector<Road>& roads) {
    // The worker sorts a vector of Road pointers; sorting pointers keeps the
    // exchange pattern (and so the tie order) identical.
    std::vector<const Road*> pointers;
    pointers.reserve(roads.size());
    for(const auto& road:roads) pointers.push_back(&road);
    msvc::sort(pointers.begin(),pointers.end(),[](const Road* a,const Road* b){return road_before(*a,*b);});
    std::vector<Road> sorted;
    sorted.reserve(roads.size());
    for(const auto* road:pointers) sorted.push_back(*road);
    roads=std::move(sorted);
}

// ---- Place -------------------------------------------------------------------
std::vector<PlaceStep> plan_place(const std::vector<Road>& sorted,int max_labels,const std::vector<std::string>& design_types) {
    std::vector<PlaceStep> steps;
    const long limit=std::min<long>(long(sorted.size()),2L*max_labels);
    long remaining=limit;
    for(std::size_t i=0;remaining>0 && i<sorted.size();++i) {
        for(std::size_t d=0;d<design_types.size();++d) {
            if(design_types[d].empty() || design_types[d][0]==sorted[i].type) {
                steps.push_back({i,d});
                --remaining;
                break;
            }
        }
    }
    return steps;
}

// ---- Candidates --------------------------------------------------------------
void apply_clip(DesignView& v,const ClipPercent& clip) {
    const float width=v.view_max_x-v.view_min_x;
    const float height=v.view_max_y-v.view_min_y;
    v.view_min_x=float(double(width)*double(clip.left)/100.0+double(v.view_min_x));
    v.view_max_x=float(double(v.view_max_x)-double(width)*double(clip.right)/100.0);
    v.view_max_y=float(double(v.view_max_y)-double(height)*double(clip.top)/100.0);
    v.view_min_y=float(double(height)*double(clip.bottom)/100.0+double(v.view_min_y));
}

float edge_distance(const DesignView& v,float x,float y) {
    const float top_gap=v.max_y-y;      // v9
    const float bottom_gap=y-v.min_y;   // v8
    const float left_gap=x-v.min_x;     // v10
    const float right_gap=v.max_x-x;    // v11
    const float vertical=bottom_gap<=top_gap?bottom_gap:top_gap;     // v7
    const float horizontal=right_gap<=left_gap?right_gap:left_gap;   // v6
    if(horizontal<=vertical) return right_gap<=left_gap?right_gap:left_gap;
    return bottom_gap<=top_gap?bottom_gap:top_gap;
}

const std::array<double,2>* vertex_before(const Road& road,std::int32_t distance) {
    const std::array<double,2>* previous=nullptr;
    for(std::size_t i=0;i<road.cumulative.size();++i) {
        if(road.cumulative[i]>=distance) return previous;
        previous=&road.vertices[i];
    }
    return nullptr;
}

std::vector<Candidate> candidates(const Road& road,int step,int margin,const DesignView& v) {
    std::vector<Candidate> result;
    if(step<=0 || road.vertices.empty()) return result;
    const std::int32_t total=road.length();
    const int wanted=(total+step-1)/step;
    std::int32_t at=margin;
    int count=0;
    while(count<wanted) {
        if(at>total-margin) break;
        if(const auto* p=vertex_before(road,at)) {
            const float x=float((double(v.max_x)-double(v.min_x))*(*p)[0]+double(v.min_x));
            const float y=float((double(v.max_y)-double(v.min_y))*(*p)[1]+double(v.min_y));
            const float left=float(double(x)-double(v.label_width)*0.5);
            const float bottom=float(double(y)-double(v.label_height)*0.5);
            const float right=float(double(v.label_width)*0.5+double(x));
            const float top=float(double(v.label_height)*0.5+double(y));
            if(double(v.view_min_x)<=double(left) && double(v.view_max_y)>=double(top) &&
               double(v.view_max_x)>=double(right) && double(v.view_min_y)<=double(bottom)) {
                result.push_back({x,y,v.z});
                ++count;
            }
        }
        at+=step;
    }
    // sub_100067B0: a before b when b is farther from the map edge.
    msvc::sort(result.begin(),result.end(),[&](const Candidate& a,const Candidate& b){
        return double(edge_distance(v,b.x,b.y))>double(edge_distance(v,a.x,a.y));
    });
    return result;
}

// ---- Solver ------------------------------------------------------------------
bool rect_rect_intersection(const Rect& a,const Rect& b,float* overlap) {
    // evVertex2D[4]: [0]=(left,bottom) [1]=(right,bottom) [2]=(right,top) [3]=(left,top).
    const float width1=a.right-a.left;             // height1 in the decompile: rect1[1].x-rect1->x
    const float height1=a.top-a.bottom;            // width2: rect1[3].y-rect1->y
    const float width2=b.right-b.left;             // v18
    const float height2=b.top-b.bottom;            // width1
    float over_a=b.right-a.left;                   // overlapWidtha
    float over_b=a.right-b.left;                   // height2
    double horizontal=over_a;
    if(double(over_b)>double(over_a)) horizontal=over_b;
    float top_gap=b.top-a.bottom;                  // maxHeight
    const float top_gap_b=a.top-b.bottom;
    if(double(top_gap_b)>double(top_gap)) top_gap=top_gap_b;
    if(width1==0.0f || height1==0.0f || width2==0.0f || height2==0.0f) {
        if(overlap) *overlap=0.0f;
        return true;
    }
    if(double(width2)+double(width1)>=horizontal) {
        const double vertical=double(height2)+double(height1);
        if(double(top_gap)<=vertical) {
            if(overlap) {
                float overlap_width=float(double(width2)+double(width1)-horizontal);
                if(double(overlap_width)>double(width1)) overlap_width=width1;
                if(double(overlap_width)>double(width2)) overlap_width=width2;
                float overlap_height=float(vertical-double(top_gap));
                if(double(overlap_height)>double(height1)) overlap_height=height1;
                if(double(height2)<double(overlap_height)) overlap_height=height2;
                *overlap=float((double(overlap_height)+double(overlap_width))/(double(width1)+double(height1)));
            }
            return true;
        }
    }
    if(overlap) *overlap=0.0f;
    return false;
}

namespace {
Rect label_rect(const Preset& p) {return {p.left,p.bottom,p.right,p.top};}
Rect caption_rect(const Preset& p) {return {p.caption_left,p.caption_bottom,p.caption_right,p.caption_top};}
Point tip_of(const Preset& p) {return {p.tip_x,p.tip_y};}
Point joint_of(const Preset& p) {return {p.joint_x,p.joint_y};}
}

bool rect_rect_intersection(const Preset& a,const Preset& b,float* overlap) {
    return rect_rect_intersection(label_rect(a),label_rect(b),overlap);
}

bool point_rect_intersection(const Point& point,const Rect& rect) {
    // rect[0].x < p.x, rect[1].x > p.x, rect[0].y < p.y, rect[3].y > p.y (floats compared as doubles).
    return double(rect.left)<double(point.x) && double(rect.right)>double(point.x) &&
           double(rect.bottom)<double(point.y) && double(rect.top)>double(point.y);
}

bool segment_segment_intersection(const Point& a1,const Point& a2,const Point& b1,const Point& b2) {
    const double x1=a1.x,y1=a1.y,x2=a2.x,y2=a2.y,x3=b1.x,y3=b1.y,x4=b2.x,y4=b2.y;
    const double dy12=y2-y1;
    const double dx12=x1-x2;
    const double c12=x2*y1-x1*y2;
    const double side3=dx12*y3+dy12*x3+c12;     // line 1 evaluated at the third point (r3)
    const double side4=c12+dx12*y4+dy12*x4;     // and at the fourth
    if(0.0!=side3 && 0.0!=side4 && ((side3>=0.0 && side4>=0.0) || (side3<0.0 && side4<0.0))) return false;
    const double dx34=x3-x4;
    const double dy34=y4-y3;
    const double c34=x4*y3-y4*x3;
    const double side1=y1*dx34+dy34*x1+c34;      // line 2 at the first point
    const double side2=c34+(y2*dx34+dy34*x2);    // line 2 at the second
    if(!(0.0==side1 || 0.0==side2)) {
        if(side1>=0.0) {if(side2>=0.0) return false;}
        else if(side2<0.0) return false;
    }
    return 0.0!=dx34*dy12-dy34*dx12;
}

bool segment_rect_intersection(const Point& p1,const Point& p2,const Rect& r) {
    const Point lb{r.left,r.bottom},rb{r.right,r.bottom},rt{r.right,r.top},lt{r.left,r.top};
    return segment_segment_intersection(p1,p2,lb,rb) || segment_segment_intersection(p1,p2,rb,rt) ||
           segment_segment_intersection(p1,p2,rt,lt) || segment_segment_intersection(p1,p2,lt,lb);
}

bool presets_intersect(const Preset& a,const Preset& b,float* overlap) {
    return presets_intersect(a,1,b,1,overlap);
}

bool presets_intersect(const Preset& a,int mode_a,const Preset& b,int mode_b,float* overlap) {
    if(overlap) *overlap=0.0f;
    if(mode_a==0 && mode_b==0) {
        if(rect_rect_intersection(caption_rect(a),caption_rect(b),overlap)) return true;
        if(point_rect_intersection(tip_of(a),caption_rect(b))) return true;
        if(point_rect_intersection(tip_of(b),caption_rect(a))) return true;
        if(segment_rect_intersection(tip_of(a),joint_of(a),caption_rect(b))) return true;
        if(segment_rect_intersection(tip_of(b),joint_of(b),caption_rect(a))) return true;
        return segment_segment_intersection(tip_of(a),joint_of(a),tip_of(b),joint_of(b));
    }
    if(mode_a==1 && mode_b==0) {
        if(rect_rect_intersection(label_rect(a),caption_rect(b),overlap)) return true;
        if(point_rect_intersection(tip_of(b),label_rect(a))) return true;
        return segment_rect_intersection(tip_of(b),joint_of(b),label_rect(a));
    }
    if(mode_a==0 && mode_b==1) {
        if(rect_rect_intersection(caption_rect(a),label_rect(b),overlap)) return true;
        if(point_rect_intersection(tip_of(a),label_rect(b))) return true;
        return segment_rect_intersection(tip_of(a),joint_of(a),label_rect(b));
    }
    return rect_rect_intersection(label_rect(a),label_rect(b),overlap);
}

namespace {
constexpr float impossible=3.4e38f; // CLabelIntersection.m_fOverlap between presets of one label
struct P {
    int label=0,id=0;
    Preset data;
    std::vector<std::pair<int,float>> intersections; // (preset, overlap) in insertion order
    float full_overlap=0;
    bool selected=false,removed=false;
    std::list<int>::iterator node;
    bool listed=false;
};
struct L {
    std::vector<int> presets;
    int in_matrix=0;
    bool selected=false;
    int selected_preset=-1;   // CLabelData.m_pSelectedPreset, set by SetLabelPreset at the end of the label's subset
};
float add(float a,float b) {return float(double(a)+double(b));}

// The CLabelManager state Init works on: every label's presets, and the per-subset passes over them.
class Solver {
public:
    explicit Solver(const std::vector<SolverLabel>& labels):labels_(labels),data_(labels.size()) {
        for(std::size_t li=0;li<labels.size();++li)
            for(std::size_t k=0;k<labels[li].presets.size();++k) {
                P p;
                p.label=int(li);p.id=int(k);p.data=labels[li].presets[k];
                data_[li].presets.push_back(int(presets_.size()));
                presets_.push_back(std::move(p));
            }
    }
    // FALP_BuildAdjacencyMatrix 1000E1A0 for one subset. `earlier` lists the labels of the earlier subsets that
    // qualify as obstacles (same hop, higher priority or a covering view distance range), in subset order.
    void adjacency(const std::vector<int>& subset,const std::vector<int>& earlier) {
        for(std::size_t ii=0;ii<subset.size();++ii) {
            const int i=subset[ii];
            const auto& own=data_[std::size_t(i)].presets;
            if(own.empty()) continue;
            for(std::size_t k=0;k<own.size();++k)
                for(std::size_t j=0;j<own.size();++j) if(j!=k) presets_[std::size_t(own[k])].intersections.push_back({own[j],impossible});
            for(std::size_t jj=ii+1;jj<subset.size();++jj) {
                const int j=subset[jj];
                for(const int a:own) for(const int b:data_[std::size_t(j)].presets) {
                    float overlap=0;
                    if(intersects(a,b,&overlap)) {
                        presets_[std::size_t(b)].intersections.push_back({a,overlap});
                        presets_[std::size_t(a)].intersections.push_back({b,overlap});
                        presets_[std::size_t(b)].full_overlap=add(presets_[std::size_t(b)].full_overlap,overlap);
                        presets_[std::size_t(a)].full_overlap=add(presets_[std::size_t(a)].full_overlap,overlap);
                    }
                }
            }
            // The presets already placed by earlier subsets: the placed preset's list is emptied (for every label of
            // this subset in turn, as the loop does) and refilled with this label's presets that touch it; each of
            // those presets records the placed one with the overlap, and only its own full overlap grows.
            for(const int other:earlier) {
                const int placed=data_[std::size_t(other)].selected_preset;
                if(placed<0) continue;
                auto& target=presets_[std::size_t(placed)];
                target.intersections.clear();
                for(const int a:own) {
                    float overlap=0;
                    if(intersects(a,placed,&overlap)) {
                        target.intersections.push_back({a,overlap});
                        presets_[std::size_t(a)].intersections.push_back({placed,overlap});
                        presets_[std::size_t(a)].full_overlap=add(presets_[std::size_t(a)].full_overlap,overlap);
                    }
                }
            }
        }
    }
    // FALP_BuildMaximumNonconflictList 100073B0 for one subset, then SetLabelPreset for each chosen preset.
    void choose(const std::vector<int>& subset,SolveResult& result) {
        std::list<int> candidates,chosen;
        std::vector<int> unplaced; // listSS: labels needing the first-preset fallback
        for(const int li:subset) {
            auto& label=data_[std::size_t(li)];
            if(label.presets.empty()) continue;
            label.selected=false;label.in_matrix=0;
            for(const int pi:label.presets) {
                // A preset that touches a label an earlier subset already placed is dropped.
                bool blocked=false;
                for(const auto& e:presets_[std::size_t(pi)].intersections)
                    if(data_[std::size_t(presets_[std::size_t(e.first)].label)].selected_preset!=-1) {blocked=true;break;}
                if(!blocked) {
                    candidates.push_back(pi);
                    presets_[std::size_t(pi)].node=std::prev(candidates.end());
                    presets_[std::size_t(pi)].listed=true;
                    presets_[std::size_t(pi)].selected=false;presets_[std::size_t(pi)].removed=false;
                    ++label.in_matrix;
                } else {presets_[std::size_t(pi)].removed=true;presets_[std::size_t(pi)].selected=false;}
            }
            if(label.in_matrix==0) unplaced.push_back(li);
        }
        const auto remove_from_list=[&](P& p) {
            if(p.listed) {candidates.erase(p.node);p.listed=false;}
        };
        while(!candidates.empty()) {
            int best=candidates.front();
            for(auto it=std::next(candidates.begin());it!=candidates.end();++it) {
                const P& c=presets_[std::size_t(*it)];const P& b=presets_[std::size_t(best)];
                const std::size_t cs=c.intersections.size(),bs=b.intersections.size();
                const int cm=data_[std::size_t(c.label)].in_matrix,bm=data_[std::size_t(b.label)].in_matrix;
                bool take=false;
                if(cs<bs) take=true;
                else if(cs==bs && cm<bm) take=true;
                else if(cs==bs && cm==bm && double(b.full_overlap)>double(c.full_overlap)) take=true;
                else if(cs==bs && cm==bm) {
                    const double difference=double(c.full_overlap)-double(b.full_overlap);
                    if(difference<0.00001 && difference>-0.00001 && c.id<b.id) take=true;
                }
                if(take) best=*it;
            }
            P& b=presets_[std::size_t(best)];
            remove_from_list(b);
            b.removed=true;
            --data_[std::size_t(b.label)].in_matrix;
            b.selected=true;
            data_[std::size_t(b.label)].selected=true;
            chosen.push_back(best);
            for(const auto& e:b.intersections) {
                P& q=presets_[std::size_t(e.first)];
                if(!q.removed) {
                    remove_from_list(q);
                    q.removed=true;
                    --data_[std::size_t(q.label)].in_matrix;
                    if(data_[std::size_t(q.label)].in_matrix==0 && !data_[std::size_t(q.label)].selected) unplaced.push_back(q.label);
                }
                if(q.selected && q.label!=b.label) unplaced.push_back(q.label);
            }
        }
        // Labels left without a preset take the one overlapping the placed set least,
        // which is always their first preset: selecting it first makes every sibling
        // "conflict" with a selected preset at the impossible overlap.
        for(const int li:unplaced) {
            auto& label=data_[std::size_t(li)];
            if(label.presets.empty()) continue;
            int minimum=label.presets.front();
            presets_[std::size_t(minimum)].selected=true;
            label.selected=true;
            float least=impossible;
            for(const int pi:label.presets) {
                float sum=0;
                for(const auto& e:presets_[std::size_t(pi)].intersections) if(presets_[std::size_t(e.first)].selected) sum=add(e.second,sum);
                if(double(least)<=double(sum)) continue;
                least=sum;minimum=pi;
            }
            chosen.push_back(minimum);
            presets_[std::size_t(minimum)].selected=true;
            label.selected=true;
        }
        // Swap refinement: each chosen preset moves to the sibling that collides least with
        // the other labels' chosen presets, until a pass changes nothing.
        bool stable=false;
        while(!stable) {
            stable=true;
            ++result.refinement_passes;
            for(auto& node:chosen) {
                const int current=node;
                const int li=presets_[std::size_t(current)].label;
                int best=-1;
                for(const int pi:data_[std::size_t(li)].presets) {
                    P& p=presets_[std::size_t(pi)];
                    p.full_overlap=0;
                    for(const auto& e:p.intersections) {
                        const P& q=presets_[std::size_t(e.first)];
                        if(q.label!=li && q.selected && double(p.full_overlap)<double(e.second)) p.full_overlap=e.second;
                    }
                    const bool first=best<0;
                    if(first || double(presets_[std::size_t(best)].full_overlap)>double(p.full_overlap)) best=pi;
                    else {
                        const double difference=double(p.full_overlap)-double(presets_[std::size_t(best)].full_overlap);
                        if(difference<0.00001 && difference>-0.00001 && p.id<presets_[std::size_t(best)].id) best=pi;
                    }
                }
                if(best!=current) {
                    presets_[std::size_t(current)].selected=false;
                    presets_[std::size_t(best)].selected=true;
                    node=best;
                    stable=false;
                }
            }
        }
        // SetLabelPreset 10002C60 for each chosen preset in list order.
        for(const int pi:chosen) {
            const auto& p=presets_[std::size_t(pi)];
            data_[std::size_t(p.label)].selected_preset=pi;
            result.set_calls.push_back({p.label,p.id});
            result.selected[std::size_t(p.label)]=p.id;
        }
    }
private:
    bool intersects(int a,int b,float* overlap) const {
        const P& pa=presets_[std::size_t(a)];const P& pb=presets_[std::size_t(b)];
        return presets_intersect(pa.data,labels_[std::size_t(pa.label)].collision_mode,pb.data,labels_[std::size_t(pb.label)].collision_mode,overlap);
    }
    const std::vector<SolverLabel>& labels_;
    std::vector<P> presets_;
    std::vector<L> data_;
};
}

SolveResult solve(const std::vector<SolverLabel>& labels) {
    SolveResult result;
    result.selected.assign(labels.size(),-1);
    Solver solver(labels);
    std::vector<int> all;
    for(std::size_t i=0;i<labels.size();++i) all.push_back(int(i));
    solver.adjacency(all,{});
    solver.choose(all,result);
    return result;
}

// ---- Subsets -------------------------------------------------------------------
SubsetKey subset_key(const SolverLabel& label,const SubsetOptions& options) {
    SubsetKey key;
    key.priority=label.priority;
    key.view_distance_mode=label.view_distance_mode;
    key.hop=label.hop;
    // SearchLabels: a mode above 0x82 (unsigned compare) becomes 0; a FocusOnMap scene zeroes mode and hop.
    if(static_cast<unsigned>(key.view_distance_mode)>0x82u) key.view_distance_mode=0;
    if(options.focus_on_map) {key.view_distance_mode=0;key.hop=0;}
    return key;
}

SubsetSolveResult solve_subsets(const std::vector<SolverLabel>& labels,const SubsetOptions& options) {
    SubsetSolveResult result;
    result.selected.assign(labels.size(),-1);
    result.subset_of.assign(labels.size(),0);
    // GetSubset / AddSubset: match on all three keys; a new subset goes before the first existing one with a smaller
    // view distance mode (so the list is ordered by descending mode, equal modes in creation order).
    std::vector<std::vector<int>> members;
    for(std::size_t i=0;i<labels.size();++i) {
        const auto key=subset_key(labels[i],options);
        std::size_t at=0;
        bool found=false;
        for(std::size_t s=0;s<result.subsets.size();++s)
            if(result.subsets[s].view_distance_mode==key.view_distance_mode && result.subsets[s].priority==key.priority && result.subsets[s].hop==key.hop) {at=s;found=true;break;}
        if(!found) {
            std::size_t position=0;
            while(position<result.subsets.size() && !(key.view_distance_mode>result.subsets[position].view_distance_mode)) ++position;
            result.subsets.insert(result.subsets.begin()+std::ptrdiff_t(position),key);
            members.insert(members.begin()+std::ptrdiff_t(position),std::vector<int>{});
            at=position;
        }
        members[at].push_back(int(i));
    }
    const auto range=[&](int mode)->ViewDistanceRange {
        return mode>=0 && std::size_t(mode)<options.ranges.size()?options.ranges[std::size_t(mode)]:ViewDistanceRange{};
    };
    Solver solver(labels);
    for(std::size_t s=0;s<members.size();++s) {
        // FALP_BuildAdjacencyMatrix: the earlier subsets whose placed presets obstruct this one.
        std::vector<int> earlier;
        for(std::size_t k=0;k<s;++k) {
            const auto& before=result.subsets[k];
            const auto& now=result.subsets[s];
            if(before.hop!=now.hop) continue;
            const auto before_range=range(before.view_distance_mode),now_range=range(now.view_distance_mode);
            const bool obstructs=before.priority>now.priority ||
                (double(before_range.min)<=double(now_range.max) && double(before_range.max)>=double(now_range.max));
            if(!obstructs) continue;
            earlier.insert(earlier.end(),members[k].begin(),members[k].end());
        }
        solver.adjacency(members[s],earlier);
        solver.choose(members[s],result);
        for(const int label:members[s]) {result.label_order.push_back(std::size_t(label));result.subset_of[std::size_t(label)]=s;}
    }
    return result;
}

// ---- Show / hide -------------------------------------------------------------
namespace {
bool labels_intersect(const ShownLabel& a,const ShownLabel& b) {
    // LabelsIntersected 10003340 (label form): 30 degree latitude / longitude prefilter.
    if(std::fabs(double(a.lat)-double(b.lat))>30.0) return false;
    const double longitude=std::fabs(double(a.lon)-double(b.lon));
    if(longitude>30.0 && 360.0-double(b.lon)+double(a.lon)>30.0 && 360.0-double(a.lon)+double(b.lon)>30.0) return false;
    return presets_intersect(a.box,a.collision_mode,b.box,b.collision_mode,nullptr);
}
// The rectangle culling looks at: the caption box of a tip based (mode 0) label, else the label box.
Rect culling_rect(const ShownLabel& label) {return label.collision_mode==0?caption_rect(label.box):label_rect(label.box);}
}

std::vector<int> visibility(const std::vector<ShownLabel>& labels,ScreenCulling culling,const ScreenWindow& window,const Projector& project) {
    std::vector<int> mode(labels.size(),0);
    for(std::size_t i=0;i<labels.size();++i) {
        const auto& label=labels[i];
        if(!label.has_presets) {mode[i]=0;continue;}
        const auto visible=[&]{mode[i]=mode[i]==0?1:mode[i];};
        if(culling==ScreenCulling::none) {visible();continue;}
        const Rect rect=culling_rect(label);
        if(culling==ScreenCulling::center) {
            const double x=double(rect.right-rect.left)*0.5+double(rect.left);
            const double y=0.5*double(rect.top-rect.bottom)+double(rect.bottom);
            const auto p=project(x,y);
            if(window.left<=p[0] && window.right>=p[0] && window.bottom<=p[1] && window.top>=p[1]) visible();
            else mode[i]=0;
            continue;
        }
        // Modes 1 and 2 test the box extended to the tip.
        const double min_x=rect.left<=label.box.tip_x?double(rect.left):double(label.box.tip_x);
        const double min_y=double(rect.bottom)<=double(label.box.tip_y)?double(rect.bottom):double(label.box.tip_y);
        const double max_x=double(rect.right)>=double(label.box.tip_x)?double(rect.right):double(label.box.tip_x);
        const double max_y=double(rect.top)>=double(label.box.tip_y)?double(rect.top):double(label.box.tip_y);
        const auto low=project(min_x,min_y),high=project(max_x,max_y);
        if(culling==ScreenCulling::partial &&
           (window.left>high[0] || window.right<low[0] || window.bottom>high[1] || window.top<low[1])) {mode[i]=0;continue;}
        if(culling==ScreenCulling::inside) {
            if(window.left>low[0] || window.right<high[0] || window.bottom>low[1]) {mode[i]=0;continue;}
            if(window.top>=high[1]) visible();else mode[i]=0;
            continue;
        }
        visible();
    }
    // Earlier labels win: a label that survives culling is shown unless it overlaps an
    // earlier shown label of equal or higher priority (priority 2 always wins).
    for(std::size_t i=0;i<labels.size();++i) {
        if(mode[i]!=1) continue;
        mode[i]=2;
        for(std::size_t j=0;j<i;++j) {
            if(mode[j]!=2 || !labels_intersect(labels[i],labels[j])) continue;
            const int mine=labels[i].priority,theirs=labels[j].priority;
            if(mine>theirs || mine==2) {if(theirs!=2) mode[j]=0;}
            else mode[i]=0;
        }
    }
    for(auto& m:mode) if(m!=2) m=0;
    return mode;
}

FadeStep fade_step(float current,bool shown,float alpha_time) {
    // HideAndShowLabels: an alphaTime of 0 is read as 1; up to 1 the alpha is set at once.
    if(0.0==double(alpha_time)) alpha_time=1.0f;
    FadeStep step;
    step.current=current;
    if(shown) {
        if(double(alpha_time)<=1.0) {step.current=100.0f;step.alpha=100.0f;return step;}
        if(double(current)<100.0) {
            const float next=float(100.0/double(alpha_time)+double(current));
            step.current=next;
            step.alpha=double(next)<=100.0?next:100.0f;
        }
        return step;
    }
    if(double(alpha_time)<=1.0) {step.current=0.0f;step.alpha=0.0f;return step;}
    if(double(current)>0.0) {
        const float next=float(double(current)-100.0/double(alpha_time));
        step.current=next;
        step.alpha=double(next)<0.0?0.0f:next;
    }
    return step;
}

// ---- DesignAutoLayout --------------------------------------------------------
std::vector<bool> hide_inactive_road_labels(const std::vector<LayoutChild>& children,int max_labels) {
    std::vector<bool> active;
    for(const auto& child:children) active.push_back(child.active);
    int count=0;
    for(std::size_t i=0;i<children.size();++i) {
        const auto& child=children[i];
        if(!child.active) continue;
        if(child.alpha && !(*child.alpha>0.0f)) continue;
        ++count;
        if(child.road_design) active[i]=count<=max_labels;
    }
    return active;
}

}

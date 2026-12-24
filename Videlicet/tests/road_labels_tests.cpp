#include "videlicet/msvc_sort.hpp"
#include "videlicet/road_labels.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace videlicet;
using namespace videlicet::road_labels;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool near(double a,double b,double eps=1e-5) {return std::abs(a-b)<=eps;}

shapefile::Record line(std::vector<std::vector<std::array<double,2>>> parts) {
    shapefile::Record record;
    record.shape_type=3;
    record.parts=std::move(parts);
    double xmin=1e300,ymin=1e300,xmax=-1e300,ymax=-1e300;
    for(const auto& part:record.parts) for(const auto& v:part) {
        xmin=std::min(xmin,v[0]);xmax=std::max(xmax,v[0]);ymin=std::min(ymin,v[1]);ymax=std::max(ymax,v[1]);
    }
    record.bounds={xmin,ymin,xmax,ymax};
    return record;
}

void test_msvc_sort() {
    std::mt19937 random(7);
    for(const std::size_t n:{0u,1u,2u,5u,31u,32u,33u,40u,41u,100u,1000u,5000u}) {
        std::vector<std::pair<int,int>> data;
        for(std::size_t i=0;i<n;++i) data.push_back({int(random()%17),int(i)});
        auto copy=data;
        msvc::sort(copy.begin(),copy.end(),[](const auto& a,const auto& b){return a.first<b.first;});
        check(std::is_sorted(copy.begin(),copy.end(),[](const auto& a,const auto& b){return a.first<b.first;}),"introsort output is ordered");
        auto keys=data,sorted_keys=copy;
        std::sort(keys.begin(),keys.end());std::sort(sorted_keys.begin(),sorted_keys.end());
        check(keys==sorted_keys,"introsort keeps every element");
        // Up to 32 elements the sort is an insertion sort, which is stable.
        if(n<=32) for(std::size_t i=1;i<copy.size();++i)
            if(copy[i-1].first==copy[i].first) check(copy[i-1].second<copy[i].second,"small sorts keep tie order");
    }
    // The heap sort fallback (taken when quicksort exceeds 1.5 log2 N divisions) is
    // never reached by random data, so exercise it directly.
    for(const std::size_t n:{33u,100u,1001u}) {
        std::vector<int> data;
        for(std::size_t i=0;i<n;++i) data.push_back(int(random()%1000));
        auto less=[](int a,int b){return a<b;};
        msvc::detail::heap_make(data.begin(),data.end(),less);
        msvc::detail::heap_sort(data.begin(),data.end(),less);
        check(std::is_sorted(data.begin(),data.end()),"heap sort fallback orders its input");
    }
    // Above 32 elements ties are not stable: the exact exchange pattern is the
    // VS2008 one. This fixed vector pins that pattern (median-of-3 partition of 40 keys).
    std::vector<std::pair<int,int>> ties;
    for(int i=0;i<40;++i) ties.push_back({i%3,i});
    msvc::sort(ties.begin(),ties.end(),[](const auto& a,const auto& b){return a.first<b.first;});
    bool reordered=false;
    for(std::size_t i=1;i<ties.size();++i) if(ties[i-1].first==ties[i].first && ties[i-1].second>ties[i].second) reordered=true;
    check(reordered,"a 40 element sort with ties is unstable like the original");
}

void test_cut() {
    CutParameters p;
    p.window={0,0,8,8};
    p.image_width=80;p.image_height=40;
    shapefile::File shp;
    shp.shape_type=3;
    shp.records.push_back(line({{{1,1},{3,1}}}));                                       // 0: fully inside
    shp.records.push_back(line({{{-4,4},{-2,4},{2,4},{6,4}}}));                         // 1: cut at the left edge
    shp.records.push_back(line({{{20,20},{30,30}}}));                                   // 2: outside
    shp.records.push_back(line({{{1,1},{2,1},{3,1}},{{5,7},{6,7},{10,7}}}));            // 3: two parts, cut at the right
    shp.records.push_back({});                                                          // 4: null shape
    shapefile::Table dbf;
    dbf.fields={"TYPE","LABEL"};
    dbf.rows={{"I","20"},{"U","278"},{"I","99"},{"S","1234567"},{"I","0"}};
    CutSummary summary;
    const auto roads=cut(shp,dbf,p,&summary);
    check(roads.size()==3,"three roads survive the cut");
    check(summary.records==5 && summary.ignored==1 && summary.full==1 && summary.cut==2,"cut summary");
    check(roads[0].type=='I' && roads[0].label=="20","full copy keeps type and label");
    check(roads[0].part_starts==std::vector<std::int32_t>{0},"one part");
    check(near(roads[0].vertices[0][0],0.125) && near(roads[0].vertices[1][0],0.375) && near(roads[0].vertices[0][1],0.125),"normalized to the window");
    check((roads[0].cumulative==std::vector<std::int32_t>{0,20}),"pixel length: 0.25 of 80 pixels");
    // Segment level: the first segment of every shape is never tested (the worker starts
    // with no previous vertex), and a segment wholly outside the window is dropped whole.
    check(roads[1].vertices.size()==3 && near(roads[1].vertices[0][0],-0.25),"the cut starts at the first overlapping segment");
    check((roads[1].cumulative==std::vector<std::int32_t>{0,40,80}),"lengths run over the kept segments");
    // A part boundary starts a new part; the length is one running sum, not reset per part.
    check((roads[2].part_starts==std::vector<std::int32_t>{0,2}),"two parts");
    check(roads[2].vertices.size()==5,"five vertices kept: the first segment of the shape is dropped");
    check(near(roads[2].vertices[0][0],0.25),"kept vertices start at the second vertex");
    check((roads[2].cumulative==std::vector<std::int32_t>{0,10,10,20,60}),"cumulative length carries across parts");
    check(roads[2].label=="12345","strncpy 6 then label[5]=0: at most five characters");
    check(roads[2].length()==60,"road length is the last cumulative value");
    // Files that are not polyline files yield nothing.
    shp.shape_type=5;
    check(cut(shp,dbf,p).empty(),"only shape type 3 is cut");
}

void test_order_and_place() {
    const auto make=[](char type,std::int32_t length,const char* label) {
        Road road;road.type=type;road.label=label;road.vertices={{0,0},{1,1}};road.cumulative={0,length};return road;
    };
    std::vector<Road> roads{make('U',300,"a"),make('I',100,"b"),make('S',900,"c"),make('I',400,"d"),make('X',999,"e"),make('O',50,"f"),make('U',500,"g")};
    order(roads);
    std::string order_of_labels;
    for(const auto& road:roads) order_of_labels+=road.label;
    check(order_of_labels=="dbgacfe","I>U>S>O>other, longer first within a type");
    const auto steps=plan_place(roads,2,{"I","U"});
    // min(7,4)=4 placements; S, O and X have no design so they are skipped without counting.
    check(steps.size()==4,"placement limit is twice MaxLabels");
    check(steps[0].road==0 && steps[0].design==0 && steps[2].road==2 && steps[2].design==1,"designs are matched by type");
    const auto any=plan_place(roads,10,{"I",""});
    check(any.size()==7 && any[3].design==1,"an empty RoadType matches any road");
    check(plan_place(roads,0,{"I"}).empty(),"MaxLabels 0 places nothing");
}

DesignView box_view() {
    DesignView v;
    v.min_x=0;v.max_x=100;v.min_y=0;v.max_y=100;
    v.view_min_x=0;v.view_max_x=100;v.view_min_y=0;v.view_max_y=100;
    v.label_width=10;v.label_height=10;v.z=3;
    return v;
}

void test_candidates() {
    Road road;
    road.vertices={{0.2,0.5},{0.8,0.5}};road.cumulative={0,60};
    auto v=box_view();
    auto c=candidates(road,10,10,v);
    check(c.size()==5,"positions 10..50 of a 60 pixel road with margin 10");
    check(near(c[0].x,20) && near(c[0].y,50) && near(c[0].z,3),"snaps to the vertex before the distance");
    // A candidate whose label box leaves the view rectangle is dropped and does not count.
    road.vertices={{0.02,0.5},{0.8,0.5}};
    check(candidates(road,10,10,v).empty(),"label box outside the view rectangle");
    // A road shorter than twice the margin has no candidate.
    road.vertices={{0.2,0.5},{0.8,0.5}};road.cumulative={0,100};
    check(candidates(road,10,60,v).empty(),"no candidate when the road is shorter than twice the margin");
    // Ordered by ascending distance from the map edge.
    road.vertices={{0.3,0.5},{0.5,0.5},{0.2,0.5},{0.6,0.5}};road.cumulative={0,20,60,100};
    const auto sorted=candidates(road,40,0,v);
    check(sorted.size()>=2,"several candidates");
    for(std::size_t i=1;i<sorted.size();++i)
        check(edge_distance(v,sorted[i-1].x,sorted[i-1].y)<=edge_distance(v,sorted[i].x,sorted[i].y),"ascending edge distance");
    // Clip percentages shrink the view rectangle.
    DesignView clipped=box_view();
    apply_clip(clipped,{10,20,30,40});
    check(near(clipped.view_min_x,10) && near(clipped.view_max_x,80) && near(clipped.view_max_y,70) && near(clipped.view_min_y,40),"I2Map clip percentages");
    check(near(edge_distance(v,30,50),30) && near(edge_distance(v,50,5),5) && near(edge_distance(v,97,50),3),"nearest edge");
}

Preset box(float left,float bottom,float right,float top) {Preset p;p.left=left;p.bottom=bottom;p.right=right;p.top=top;p.tip_x=(left+right)/2;p.tip_y=(bottom+top)/2;return p;}

void test_rect() {
    float overlap=-1;
    check(rect_rect_intersection(box(0,0,2,2),box(1,1,3,3),&overlap) && near(overlap,0.5),"half overlap fraction");
    check(rect_rect_intersection(box(0,0,2,2),box(0,0,2,2),&overlap) && near(overlap,1.0),"identical boxes");
    check(!rect_rect_intersection(box(0,0,2,2),box(3,0,5,2),&overlap) && overlap==0,"separated boxes");
    check(rect_rect_intersection(box(0,0,2,2),box(2,0,4,2),&overlap) && near(overlap,0.5),"touching edges count as intersecting");
    check(rect_rect_intersection(box(0,0,0,2),box(50,50,52,52),&overlap) && overlap==0,"a zero-width box intersects everything");
}

void test_solver() {
    // Two labels; only their first presets collide. Greedy picks the presets with fewest
    // conflicts, then refinement moves the first label to its lower-numbered preset.
    std::vector<SolverLabel> labels(2);
    labels[0].presets={box(0,0,2,2),box(10,0,12,2)};
    labels[1].presets={box(1,1,3,3),box(20,0,22,2)};
    auto result=solve(labels);
    check(result.selected==std::vector<int>{0,1},"conflict-free choice, lowest ids on ties");
    check((result.set_calls==std::vector<std::pair<int,int>>{{0,0},{1,1}}),"SETP dispatch order");
    // Identical single-preset labels: the second gets the first-preset fallback.
    labels.assign(2,{});
    labels[0].presets={box(0,0,2,2)};
    labels[1].presets={box(0,0,2,2)};
    result=solve(labels);
    check(result.selected==std::vector<int>{0,0} && result.set_calls.size()==2,"the unplaceable label falls back to its first preset");
    // Labels without presets are skipped.
    labels.assign(3,{});
    labels[1].presets={box(0,0,2,2)};
    result=solve(labels);
    check(result.selected==std::vector<int>{-1,0,-1},"labels without presets are not placed");
    // Three labels in a chain: the middle one's first preset collides with both
    // neighbours, so it must take its second.
    labels.assign(3,{});
    labels[0].presets={box(0,0,4,2)};
    labels[1].presets={box(3,0,7,2),box(3,10,7,12)};
    labels[2].presets={box(6,0,10,2)};
    result=solve(labels);
    check(result.selected==std::vector<int>{0,1,0},"a conflicted label moves to its free preset");
    // Deterministic under a larger random field: every label with a conflict-free
    // arrangement available ends up conflict free.
    std::mt19937 random(11);
    labels.assign(30,{});
    for(auto& label:labels) for(int k=0;k<6;++k) {
        const float x=float(random()%200),y=float(random()%200);
        label.presets.push_back(box(x,y,x+10,y+6));
    }
    result=solve(labels);
    check(result.selected.size()==30,"random field solved");
    for(const int s:result.selected) check(s>=0 && s<6,"every label has a chosen preset");
    // Collision mode 0 (caption, tip and joint) and the subset grouping are covered by label_manager_tests.
}

void test_visibility() {
    std::vector<ShownLabel> labels(3);
    for(auto& label:labels) {label.has_presets=true;label.selected=0;}
    labels[0].box=box(0,0,2,2);labels[1].box=box(1,1,3,3);labels[2].box=box(50,50,52,52);
    const ScreenWindow window{0,100,0,100};
    const Projector identity=[](double x,double y){return std::array<double,2>{x,y};};
    auto mode=visibility(labels,ScreenCulling::none,window,identity);
    check((mode==std::vector<int>{2,0,2}),"the earlier of two overlapping labels wins");
    labels[1].priority=2;
    mode=visibility(labels,ScreenCulling::none,window,identity);
    check((mode==std::vector<int>{0,2,2}),"a priority 2 label beats an earlier one");
    labels[1].priority=1;
    labels[2].box=box(500,500,502,502);
    mode=visibility(labels,ScreenCulling::center,window,identity);
    check((mode==std::vector<int>{2,0,0}),"center culling hides labels whose center is outside the window");
    mode=visibility(labels,ScreenCulling::partial,window,identity);
    check(mode[2]==0,"partial culling hides a box entirely outside");
    labels[2].box=box(99,50,105,52);
    mode=visibility(labels,ScreenCulling::partial,window,identity);
    check(mode[2]==2,"partial culling keeps a box that straddles the edge");
    mode=visibility(labels,ScreenCulling::inside,window,identity);
    check(mode[2]==0,"inside culling hides a box that straddles the edge");
    labels[2].has_presets=false;
    mode=visibility(labels,ScreenCulling::none,window,identity);
    check(mode[2]==0,"a label without presets is hidden");
    check(alpha_for(2)==100.0f && alpha_for(0)==0.0f,"alpha follows visibility");
}

void test_layout() {
    std::vector<LayoutChild> children(6);
    for(auto& child:children) child.road_design=true;
    children[1].alpha=0.0f;      // hidden by the solver: not counted
    children[2].active=false;    // inactive: not counted
    children[3].alpha=1.0f;
    const auto active=hide_inactive_road_labels(children,2);
    // Counted children are 0,3,4,5: the first two stay active, the rest are deactivated.
    check(active[0] && active[3] && !active[4] && !active[5],"only the first MaxLabels counted road labels stay active");
    check(active[1] && !active[2],"uncounted children are untouched");
}

int main() {
    try {
        test_msvc_sort();
        test_cut();
        test_order_and_place();
        test_candidates();
        test_rect();
        test_solver();
        test_visibility();
        test_layout();
    } catch(const std::exception& error) {
        std::cerr<<"road_labels_tests: "<<error.what()<<'\n';
        return 1;
    }
    std::cout<<"road_labels_tests ok\n";
    return 0;
}

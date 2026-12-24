#include "videlicet/label_manager.hpp"
#include "videlicet/road_labels.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace videlicet;
using namespace videlicet::road_labels;
namespace lm=videlicet::label_manager;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool near(double a,double b,double eps=1e-4) {return std::abs(a-b)<=eps;}

// A collision mode 1 preset: the label box only.
Preset box(float left,float bottom,float right,float top) {
    Preset p;p.left=left;p.bottom=bottom;p.right=right;p.top=top;p.tip_x=(left+right)/2;p.tip_y=(bottom+top)/2;return p;
}
// A tip based preset: tip, joint and caption box. The label box is put far away so that a test passes only when
// the caption box (not the label box) is what a mode 0 label is judged by.
Preset tipped(float tip_x,float tip_y,float joint_x,float joint_y,float left,float bottom,float right,float top) {
    Preset p;
    p.tip_x=tip_x;p.tip_y=tip_y;p.joint_x=joint_x;p.joint_y=joint_y;
    p.caption_left=left;p.caption_bottom=bottom;p.caption_right=right;p.caption_top=top;
    p.left=left+5000;p.bottom=bottom+5000;p.right=right+5000;p.top=top+5000;
    return p;
}

// ---- (a) when the solve runs --------------------------------------------------------------------------
void test_trigger() {
    lm::Trigger manager;
    // A new LabelManager (m_bInit false) never re-solves on a field.
    check(!manager.per_field(false) && manager.inits()==0,"nothing pending at construction");
    // DoLayout: INIT, then three synchronous Recalculate commands. Afterwards a field does not solve again.
    manager.init_message();
    check(manager.pending(),"INIT sets m_bInit");
    manager.recalculate();
    check(!manager.pending(),"Init clears m_bInit");
    manager.recalculate();manager.recalculate();
    check(manager.inits()==3,"every Recalculate runs Init");
    check(!manager.per_field(false) && !manager.per_field(false) && manager.inits()==3,"no per-field re-solve after a finished layout");
    // INIT with no Recalculate behind it: the next field runs Init once (and clears the flag).
    manager.init_message();
    check(manager.per_field(false) && manager.inits()==4,"a pending INIT is served by the next field");
    check(!manager.per_field(false) && manager.inits()==4,"and only once");
    // Navigator scenes are driven by TICK instead; PLUGIN_EXEC_PER_FIELD skips them.
    manager.init_message();
    check(!manager.per_field(true) && manager.pending() && manager.inits()==4,"a Navigator scene is not solved per field");
    check(manager.tick_message() && manager.inits()==5 && !manager.pending(),"TICK runs Init while m_bInit is set");
    check(!manager.tick_message() && manager.inits()==5,"TICK with m_bInit clear only fades");
    // A Recalculate command dropped by a background load leaves m_bInit set; the next field then runs Init.
    manager.init_message();
    check(!manager.recalculate_command(true) && manager.pending() && manager.inits()==5,"a dropped Recalculate does not run Init");
    check(manager.per_field(false) && manager.inits()==6 && !manager.pending(),"the next field runs the Init the command missed");
    check(manager.recalculate_command(false) && manager.inits()==7,"a delivered Recalculate command runs Init");
    // The Recalculate button solves whether or not anything is pending.
    check(manager.recalculate() && manager.inits()==8,"Recalculate always runs Init");
}

void test_fade() {
    // HideAndShowLabels(0.0): the alpha is set at once.
    auto step=fade_step(100,true,0.0f);
    check(step.current==100 && step.alpha && *step.alpha==100.0f,"shown label, alphaTime 0: alpha 100 at once");
    step=fade_step(100,false,0.0f);
    check(step.current==0 && step.alpha && *step.alpha==0.0f,"hidden label, alphaTime 0: alpha 0 at once");
    step=fade_step(37,false,1.0f);
    check(step.current==0 && step.alpha && *step.alpha==0.0f,"alphaTime 1 is also immediate");
    // AlphaTime 25 (the saved value): 4 per call.
    step=fade_step(100,false,25.0f);
    check(near(step.current,96) && step.alpha && near(*step.alpha,96),"a hidden label fades out by 100/AlphaTime per call");
    step=fade_step(10,true,25.0f);
    check(near(step.current,14) && step.alpha && near(*step.alpha,14),"a shown label fades in by 100/AlphaTime per call");
    step=fade_step(98,true,25.0f);
    check(near(step.current,102) && step.alpha && *step.alpha==100.0f,"overshoot sets exactly 100 and the stored value is not clamped");
    step=fade_step(102,true,25.0f);
    check(near(step.current,102) && !step.alpha,"a fully shown label is not touched");
    step=fade_step(3,false,25.0f);
    check(near(step.current,-1) && step.alpha && *step.alpha==0.0f,"fade out ends at exactly 0 and the stored value is not clamped");
    step=fade_step(-1,false,25.0f);
    check(near(step.current,-1) && !step.alpha,"a fully hidden label is not touched");
    // Ticking 25 times from 0 shows the label.
    float current=0;
    for(int i=0;i<25;++i) current=fade_step(current,true,25.0f).current;
    check(near(current,100,1e-3),"25 ticks at AlphaTime 25 complete a fade");
}

// ---- (b) collision mode 0 -----------------------------------------------------------------------------
void test_primitives() {
    const Rect rect{0,0,4,2};
    check(point_rect_intersection({2,1},rect),"point inside");
    check(!point_rect_intersection({0,1},rect) && !point_rect_intersection({4,1},rect) && !point_rect_intersection({2,2},rect) && !point_rect_intersection({2,0},rect),
          "PointRectIntersection is strict on every edge");
    check(!point_rect_intersection({5,1},rect),"point outside");
    // Segment against segment.
    check(segment_segment_intersection({0,0},{4,4},{0,4},{4,0}),"crossing segments");
    check(!segment_segment_intersection({0,0},{1,1},{3,0},{4,4}),"disjoint segments");
    check(!segment_segment_intersection({0,0},{4,0},{0,1},{4,1}),"parallel segments never intersect");
    check(!segment_segment_intersection({0,0},{4,0},{1,0},{3,0}),"collinear segments are not reported (zero determinant)");
    check(segment_segment_intersection({0,0},{2,2},{2,2},{4,0}),"segments that meet at an end point intersect");
    check(!segment_segment_intersection({0,0},{2,2},{3,0},{5,5}),"the infinite lines cross but the segments do not");
    // Segment against rectangle edges.
    check(segment_rect_intersection({-1,1},{2,1},rect),"a segment entering the rectangle crosses an edge");
    check(!segment_rect_intersection({1,0.5f},{3,1.5f},rect),"a segment wholly inside crosses no edge");
    check(!segment_rect_intersection({-3,5},{-1,6},rect),"a segment far away");
}

void test_mode0_pairs() {
    // Two tip based labels: caption boxes apart, tips outside the other caption, joints not crossing.
    Preset a=tipped(0,0,1,1,1,1,3,2);
    Preset b=tipped(10,0,9,1,6,1,8,2);
    float overlap=-1;
    check(!presets_intersect(a,0,b,0,&overlap) && overlap==0,"separate tip based labels do not intersect");
    // Caption boxes overlap: the overlap fraction comes from the caption boxes.
    Preset c=tipped(10,0,9,1,2,1,4,2);
    check(presets_intersect(a,0,c,0,&overlap) && near(overlap,(1.0+1.0)/(2.0+1.0)),"overlapping captions");
    // A's tip lies inside B's caption (the strict test).
    Preset d=tipped(7,1.5f,7.2f,1.6f,1,5,2,6); // tip and joint both inside b's caption box
    check(presets_intersect(d,0,b,0,&overlap) && overlap==0,"a tip inside the other label's caption box");
    check(presets_intersect(b,0,d,0,&overlap),"and the same in the other order");
    // Joint segment of one crosses the other's caption box.
    Preset e=tipped(-5,1.5f,6,1.5f,20,20,21,21);
    check(presets_intersect(e,0,a,0,&overlap) && overlap==0,"a joint segment through the other caption box");
    check(presets_intersect(a,0,e,0,&overlap),"in either order");
    // Tip to joint segments crossing, captions and tips all clear.
    Preset f=tipped(0,10,10,0,30,30,31,31);
    Preset g=tipped(0,0,10,10,40,40,41,41);
    check(presets_intersect(f,0,g,0,nullptr),"crossing tip/joint segments");
    // The label box of a mode 1 label against a mode 0 label's caption, tip and joint.
    const Preset label=box(0,0,4,2);
    const Preset cap_hit=tipped(30,30,31,31,3,1,6,3);
    const Preset tip_hit=tipped(2,1,2,1,30,30,31,31);
    const Preset joint_hit=tipped(-5,1,6,1,30,30,31,31);
    const Preset clear=tipped(30,30,31,31,20,20,21,21);
    check(presets_intersect(label,1,cap_hit,0,&overlap) && overlap>0,"mode 1 against a mode 0 caption");
    check(presets_intersect(label,1,tip_hit,0,&overlap),"mode 1 label contains the mode 0 tip");
    check(presets_intersect(label,1,joint_hit,0,&overlap),"mode 1 label crossed by the mode 0 joint");
    check(!presets_intersect(label,1,clear,0,&overlap),"mode 1 against a distant mode 0 label");
    check(presets_intersect(cap_hit,0,label,1,&overlap) && presets_intersect(tip_hit,0,label,1,&overlap) &&
          presets_intersect(joint_hit,0,label,1,&overlap) && !presets_intersect(clear,0,label,1,&overlap),"the mode 0 / mode 1 order");
    // A mode 1 label's own tip and joint play no part against another mode 1 label.
    Preset m1a=box(0,0,2,2),m1b=box(5,0,7,2);
    m1a.tip_x=6;m1a.tip_y=1;m1a.joint_x=6;m1a.joint_y=1;
    check(!presets_intersect(m1a,1,m1b,1,nullptr),"mode 1 compares label boxes only");
    // The label box of a mode 0 label is ignored.
    Preset z=tipped(30,30,31,31,20,20,21,21);
    z.left=0;z.bottom=0;z.right=4;z.top=2;
    check(!presets_intersect(label,1,z,0,nullptr),"a mode 0 label contributes its caption, not its label box");
}

void test_mode0_solver() {
    // Two tip based labels whose first captions overlap: the solver separates them.
    std::vector<SolverLabel> labels(2);
    labels[0].collision_mode=0;labels[1].collision_mode=0;
    labels[0].presets={tipped(0,0,1,1,0,0,4,2),tipped(0,0,1,1,50,50,54,52)};
    labels[1].presets={tipped(9,9,8,8,2,1,6,3),tipped(9,9,8,8,60,60,64,62)};
    const auto result=solve(labels);
    check(result.selected[0]>=0 && result.selected[1]>=0,"both labels are placed");
    check(!(result.selected[0]==0 && result.selected[1]==0),"overlapping captions are a conflict");
    // The same with the captions apart keeps the lowest ids.
    labels[1].presets[0]=tipped(9,9,8,8,20,20,24,22);
    check(solve(labels).selected==std::vector<int>{0,0},"no conflict: lowest ids");
    // A conflict that is only a tip or joint crossing has overlap 0 (RectRectIntersection reports no area): the
    // adjacency matrix counts it, but the refinement pass measures only area and walks back to the lowest ids.
    labels[0].collision_mode=0;labels[1].collision_mode=0;
    labels[0].presets={tipped(0,10,10,0,30,30,31,31),tipped(0,10,0,12,50,50,51,51)};
    labels[1].presets={tipped(0,0,10,10,40,40,41,41),tipped(0,0,0,-2,60,60,61,61)};
    check(solve(labels).selected==std::vector<int>{0,0},"joint-only conflicts carry no overlap area");
    // Mixed modes: a mode 0 caption over a mode 1 label box separates the two.
    std::vector<SolverLabel> mixed(2);
    mixed[0].collision_mode=1;mixed[0].presets={box(0,0,4,2),box(100,100,104,102)};
    mixed[1].collision_mode=0;mixed[1].presets={tipped(9,9,8,8,2,1,6,3),tipped(9,9,8,8,200,200,204,202)};
    const auto mixed_result=solve(mixed);
    check(!(mixed_result.selected[0]==0 && mixed_result.selected[1]==0),"a mode 0 caption over a mode 1 label box is a conflict");
}

void test_mode0_visibility() {
    const ScreenWindow window{0,100,0,100};
    const Projector identity=[](double x,double y){return std::array<double,2>{x,y};};
    std::vector<ShownLabel> labels(1);
    labels[0].has_presets=true;labels[0].selected=0;labels[0].collision_mode=0;
    // Label box far outside the window, caption box inside: a mode 0 label is culled by its caption box.
    labels[0].box=tipped(50,50,50,50,40,40,60,60);
    labels[0].box.left=500;labels[0].box.right=520;labels[0].box.bottom=500;labels[0].box.top=520;
    auto mode=visibility(labels,ScreenCulling::center,window,identity);
    check(mode[0]==2,"center culling of a tip based label looks at the caption box");
    labels[0].collision_mode=1;
    mode=visibility(labels,ScreenCulling::center,window,identity);
    check(mode[0]==0,"a mode 1 label with the same data is culled by its label box");
    // Partial culling: a caption far away is hidden even when the tip is inside; the box is extended to the tip.
    labels[0].collision_mode=0;
    labels[0].box=tipped(50,50,50,50,150,150,160,160);
    mode=visibility(labels,ScreenCulling::partial,window,identity);
    check(mode[0]==2,"partial culling keeps a tip based label whose tip is inside (box extended to the tip)");
    mode=visibility(labels,ScreenCulling::inside,window,identity);
    check(mode[0]==0,"inside culling needs the extended box inside");
    // Overlap between shown labels uses the mode 0 test: tip inside the other's caption.
    std::vector<ShownLabel> pair(2);
    for(auto& label:pair) {label.has_presets=true;label.selected=0;label.collision_mode=0;}
    pair[0].box=tipped(0,0,0,0,10,10,20,20);
    pair[1].box=tipped(15,15,15,15,50,50,60,60);
    mode=visibility(pair,ScreenCulling::none,window,identity);
    check((mode==std::vector<int>{2,0}),"the later tip based label whose tip is inside an earlier caption is hidden");
    pair[1].box=tipped(15,30,15,30,50,50,60,60);
    mode=visibility(pair,ScreenCulling::none,window,identity);
    check((mode==std::vector<int>{2,2}),"clear tip based labels are both shown");
}

// ---- (d) subsets --------------------------------------------------------------------------------------
void test_subset_grouping() {
    SubsetOptions options;
    std::vector<SolverLabel> labels(5);
    labels[0].view_distance_mode=1;labels[0].priority=1;
    labels[1].view_distance_mode=0;labels[1].priority=1;
    labels[2].view_distance_mode=1;labels[2].priority=1;   // joins subset (1,1,0)
    labels[3].view_distance_mode=3;labels[3].priority=0;
    labels[4].view_distance_mode=1;labels[4].priority=2;   // a new subset: priority differs
    for(auto& label:labels) label.presets={box(0,0,1,1)};
    const auto result=solve_subsets(labels,options);
    check(result.subsets.size()==4,"labels group by (view distance mode, priority, hop)");
    // Ordered by descending view distance mode; equal modes keep creation order.
    check(result.subsets[0].view_distance_mode==3 && result.subsets[1].view_distance_mode==1 && result.subsets[1].priority==1 &&
          result.subsets[2].view_distance_mode==1 && result.subsets[2].priority==2 && result.subsets[3].view_distance_mode==0,"subset order");
    check((result.label_order==std::vector<std::size_t>{3,0,2,4,1}),"m_LabelData lists labels subset by subset");
    check(result.subset_of[3]==0 && result.subset_of[0]==1 && result.subset_of[2]==1 && result.subset_of[4]==2 && result.subset_of[1]==3,"subset of each label");
    // A different hop is a different subset.
    labels.assign(2,{});labels[0].hop=0;labels[1].hop=7;
    for(auto& label:labels) label.presets={box(0,0,1,1)};
    check(solve_subsets(labels,options).subsets.size()==2,"hop splits subsets");
    // FocusOnMap: view distance mode and hop are zeroed; the priority still splits.
    options.focus_on_map=true;
    labels.assign(3,{});
    labels[0].view_distance_mode=2;labels[0].hop=4;labels[1].view_distance_mode=5;labels[1].hop=9;labels[2].view_distance_mode=1;labels[2].priority=2;
    for(auto& label:labels) label.presets={box(0,0,1,1)};
    const auto focus=solve_subsets(labels,options);
    check(focus.subsets.size()==2 && focus.subsets[0].view_distance_mode==0 && focus.subsets[0].hop==0,"a FocusOnMap scene zeroes mode and hop");
    check((focus.label_order==std::vector<std::size_t>{0,1,2}),"label order in FocusOnMap");
    // A view distance mode above 0x82 (or negative: the compare is unsigned) becomes 0.
    SolverLabel big;big.view_distance_mode=131;
    check(subset_key(big,SubsetOptions{}).view_distance_mode==0,"mode above 0x82 clamps to 0");
    big.view_distance_mode=130;
    check(subset_key(big,SubsetOptions{}).view_distance_mode==130,"mode 0x82 is kept");
    big.view_distance_mode=-1;
    check(subset_key(big,SubsetOptions{}).view_distance_mode==0,"a negative mode clamps to 0");
}

void test_subset_solve() {
    SubsetOptions options;
    // One subset behaves exactly like solve().
    std::vector<SolverLabel> labels(3);
    labels[0].presets={box(0,0,2,2),box(10,0,12,2)};
    labels[1].presets={box(1,1,3,3),box(20,0,22,2)};
    labels[2].presets={box(50,50,52,52)};
    const auto single=solve(labels);
    const auto grouped=solve_subsets(labels,options);
    check(grouped.selected==single.selected && grouped.set_calls==single.set_calls && grouped.subsets.size()==1,"one subset is the plain solve");
    // Two subsets (priority 1 then 2, a FocusOnMap scene): the first is placed as if alone; presets of the second
    // that touch its placed labels are dropped, even when a joint solve would have chosen differently.
    labels.assign(2,{});
    labels[0].presets={box(0,0,2,2),box(20,0,22,2)};
    labels[1].presets={box(1,1,3,3)};
    labels[1].priority=2;
    options.focus_on_map=true;
    const auto both_in_one=solve(labels);
    check(both_in_one.selected==std::vector<int>{1,0},"a joint solve lets the single-preset label keep its place");
    const auto split=solve_subsets(labels,options);
    check(split.subsets.size()==2,"two subsets");
    check(split.selected==std::vector<int>{0,0},"the earlier subset is placed first; the later label falls back to its first preset");
    check((split.set_calls==std::vector<std::pair<int,int>>{{0,0},{1,0}}),"SETP order follows the subsets");
    // The later subset avoids the earlier one's placed presets when it can.
    labels[1].presets={box(1,1,3,3),box(30,0,32,2)};
    const auto avoiding=solve_subsets(labels,options);
    check(avoiding.selected==std::vector<int>{0,1},"a later subset picks the preset that clears the placed label");
    // The refinement pass of the later subset also keeps away from earlier placed presets.
    labels[1].presets={box(30,0,32,2),box(1,1,3,3)};
    const auto refined=solve_subsets(labels,options);
    check(refined.selected==std::vector<int>{0,0},"lowest id wins when nothing conflicts");
}

void test_subset_obstruction_rules() {
    // Which earlier subsets obstruct a later one (FALP_BuildAdjacencyMatrix 1000E1A0): the same hop and either a
    // higher priority or a view distance range that covers the later subset's maximum.
    std::vector<SolverLabel> labels(2);
    labels[0].presets={box(0,0,2,2),box(20,0,22,2)};
    labels[1].presets={box(1,1,3,3)};
    labels[0].view_distance_mode=2;labels[1].view_distance_mode=1;   // subset 0 is mode 2, subset 1 is mode 1
    SubsetOptions options;
    options.ranges={{0,0},{0,10},{0,100}};
    // Equal priority: range[2] = (0,100) covers range[1].max = 10 -> obstructs.
    auto result=solve_subsets(labels,options);
    check(result.subsets.size()==2 && result.selected==std::vector<int>{0,0},"a covering view distance range obstructs");
    // Earlier range does not reach the later maximum: (0,5) against max 10 -> no obstruction, no priority advantage.
    options.ranges={{0,0},{0,10},{0,5}};
    result=solve_subsets(labels,options);
    check(result.selected==std::vector<int>{0,0},"labels still placed");
    // The later label is then not blocked: its first preset is kept without the fallback.
    labels[1].presets={box(1,1,3,3),box(30,0,32,2)};
    result=solve_subsets(labels,options);
    check(result.selected==std::vector<int>{0,0},"without obstruction the later subset ignores the earlier placement");
    // Range min above the later max: no obstruction either.
    options.ranges={{0,0},{0,10},{50,100}};
    result=solve_subsets(labels,options);
    check(result.selected==std::vector<int>{0,0},"a range starting beyond the later maximum does not obstruct");
    // With obstruction the second preset is chosen instead.
    options.ranges={{0,0},{0,10},{0,100}};
    result=solve_subsets(labels,options);
    check(result.selected==std::vector<int>{0,1},"with obstruction the later label moves to a clear preset");
    // A higher priority obstructs whatever the ranges are.
    labels[0].priority=2;labels[1].priority=1;
    options.ranges={{0,0},{0,10},{50,100}};
    result=solve_subsets(labels,options);
    check(result.selected==std::vector<int>{0,1},"a higher priority subset obstructs");
    // A different hop never does.
    labels[0].hop=1;
    result=solve_subsets(labels,options);
    check(result.selected==std::vector<int>{0,0},"another hop is ignored");
}

// ---- (c) overlay --------------------------------------------------------------------------------------
lm::Matrix perspective_90() {
    // fov 90, aspect 1, near 1, far 101: column-major.
    lm::Matrix m{};
    m[0]=1;m[5]=1;m[10]=-(101.0+1.0)/(101.0-1.0);m[11]=-1;m[14]=-2.0*101.0*1.0/(101.0-1.0);
    return m;
}
lm::Matrix translation(double x,double y,double z) {
    auto m=lm::identity_matrix();
    m[12]=x;m[13]=y;m[14]=z;
    return m;
}

void test_overlay() {
    // Map camera at z = 10 looking down -z, label camera at z = 20 with the same lens. A point on the map plane keeps
    // its screen position, so on the label camera's plane it sits twice as far from the axis.
    lm::ScreenTransformer transformer;
    transformer.source=lm::multiply(perspective_90(),translation(0,0,-10));
    transformer.target=perspective_90();               // the label camera moved to the origin
    transformer.target_position={0,0,20};
    transformer.window_width=720;transformer.window_height=720;
    const auto moved=transformer.transform({1.0,0.5,0.0});
    check(near(moved[0],2.0,1e-3) && near(moved[1],1.0,1e-3) && moved[2]==0.0,"label camera twice as far: positions scale by 2");
    // The label camera sideways: its position is added after the scaling.
    transformer.target_position={3,-1,20};
    const auto shifted=transformer.transform({1.0,0.5,0.0});
    check(near(shifted[0],5.0,1e-3) && near(shifted[1],0.0,1e-3),"the label camera's x/y position is added");
    // Same camera for both: the overlay position equals the map position.
    transformer.source=lm::multiply(perspective_90(),translation(0,0,-20));
    transformer.target_position={0,0,20};
    const auto same=transformer.transform({-4.0,2.5,0.0});
    check(near(same[0],-4.0,1e-3) && near(same[1],2.5,1e-3),"identical cameras leave the point where it is");
    const auto offset=lm::overlay_offset(transformer,{-4.0,2.5,0.0});
    check(near(offset[0],0,1e-3) && near(offset[1],0,1e-3),"and the preset offset is zero");
    // The offset for the first camera pair is (tip -> twice the tip) - tip.
    transformer.source=lm::multiply(perspective_90(),translation(0,0,-10));
    const auto off=lm::overlay_offset(transformer,{1.0,0.5,0.0});
    check(near(off[0],1.0,1e-3) && near(off[1],0.5,1e-3),"overlay offset");
    const auto moved_preset=lm::translated(tipped(1,2,3,4,5,6,7,8),10,20);
    check(moved_preset.tip_x==11 && moved_preset.tip_y==22 && moved_preset.joint_x==13 && moved_preset.joint_y==24 &&
          moved_preset.caption_left==15 && moved_preset.caption_bottom==26 && moved_preset.caption_right==17 && moved_preset.caption_top==28 &&
          moved_preset.left==5015 && moved_preset.bottom==5026 && moved_preset.right==5017 && moved_preset.top==5028,"all ten vertices move by the offset");
    // The matrix helpers.
    lm::Matrix inverse{};
    const auto m=lm::multiply(perspective_90(),translation(1,2,-3));
    check(lm::invert(m,inverse),"invertible");
    const auto product=lm::multiply(m,inverse);
    for(int i=0;i<16;++i) check(near(product[std::size_t(i)],i%5==0?1.0:0.0,1e-9),"m * inverse(m) is the identity");
    lm::Matrix singular{};
    check(!lm::invert(singular,inverse),"a singular matrix has no inverse");
}

int main() {
    try {
        test_trigger();
        test_fade();
        test_primitives();
        test_mode0_pairs();
        test_mode0_solver();
        test_mode0_visibility();
        test_subset_grouping();
        test_subset_solve();
        test_subset_obstruction_rules();
        test_overlay();
    } catch(const std::exception& error) {
        std::cerr<<"label_manager_tests: "<<error.what()<<'\n';
        return 1;
    }
    std::cout<<"label_manager_tests ok\n";
    return 0;
}

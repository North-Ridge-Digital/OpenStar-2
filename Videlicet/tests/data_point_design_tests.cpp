#include "videlicet/data_point_design.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace videlicet::data_point;
void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
bool near(double a,double b,double eps=1e-4) {return std::abs(a-b)<=eps;}

// A 100 x 20 label centred on its container, in a chain of plain containers.
SingleInput label(float move_amount,int steps) {
    SingleInput input;
    input.box={-50,-10,0,50,10,0};
    input.layout.move_amount=move_amount;
    input.layout.move_steps=steps;
    input.clip={-1000,-1000,1000,1000}; // left, bottom, right, top
    return input;
}

void test_matrix() {
    Matrix m;
    m.translate(10,20,0);
    m.scale(2,3,1);
    // translate then scale: p' = T * S * p
    auto p=m.apply({1,1,0});
    check(near(p[0],12) && near(p[1],23),"translate(10,20) then scale(2,3) maps (1,1) to (12,23)");
    Matrix inverse=m;
    check(inverse.inverse(),"the matrix is invertible");
    const auto back=inverse.apply(p);
    check(near(back[0],1) && near(back[1],1),"the inverse maps back");
    Matrix product=m;
    Matrix shift;shift.translate(5,0,0);
    product*=shift; // this = this * other: the shift is applied first
    p=product.apply({0,0,0});
    check(near(p[0],20) && near(p[1],20),"operator*= applies the right operand first (5*2+10, 20)");
    Matrix singular;singular.scale(1,1,1);
    for(auto& v:singular.m) v=0;
    check(!singular.inverse(),"a zero matrix has no inverse");
    // scale() skips an axis whose factor is 0.
    Matrix keep;keep.scale(0,2,0);
    check(keep.m[0]==1 && keep.m[5]==2 && keep.m[10]==1,"scale skips zero factors");
}

void test_frames() {
    Transform parent;parent.position={100,0,0};parent.scaling={2,2,2};
    Transform own;own.position={5,0,0};
    const Matrix mat=absolute_matrix({parent,own});
    const auto frame=container_frame({-10,-5,0,10,5,0},mat);
    // x: 100 + 2*(5 + [-10,10]) = [90, 130]; y: [-10, 10]
    check(near(frame.left,90) && near(frame.right,130) && near(frame.bottom,-10) && near(frame.top,10),"absolute frame through a scaled parent");
    Transform rotated;rotated.rotation={0,0,10};
    bool threw=false;
    try {absolute_matrix({rotated});} catch(const std::runtime_error&) {threw=true;}
    check(threw,"a rotated chain is not ported and throws");
    // UpdateMapData: the map frame shrunk by the I2Map clip percentages.
    Frame map;map.left=0;map.right=200;map.bottom=0;map.top=100;
    const auto clip=clip_box(map,{10,20,5,0}); // left right top bottom
    check(near(clip.left,20) && near(clip.right,160) && near(clip.top,95) && near(clip.bottom,0),"clip percentages");
}

void test_single_presets() {
    auto input=label(50,4);
    auto preset=calc_single(input,0);
    check(preset && near(preset->x,0) && near(preset->y,0),"preset 0 is the initial position");
    check(preset && near(preset->left,-50) && near(preset->right,50) && near(preset->tip_x,0) && near(preset->tip_y,20),"preset 0 box and tip (tip y is half the height above the top edge)");
    // preset 1: step 1 of 4, direction 0 (+x): MoveAmount 50% of the width = 50, a quarter of it.
    preset=calc_single(input,1);
    check(preset && near(preset->x,12.5) && near(preset->y,0),"preset 1 moves +x by a quarter step");
    // preset 13: direction 12 is -y; 50% of the height is 10, a quarter step is 2.5.
    preset=calc_single(input,13);
    check(preset && near(preset->x,0,1e-3) && near(preset->y,-2.5),"preset 13 moves -y");
    // preset 17 is the second ring (step 2), direction 0.
    preset=calc_single(input,17);
    check(preset && near(preset->x,25),"preset 17 is the second ring");
    // The last ring's cardinal direction reaches exactly MoveAmount and is still accepted.
    preset=calc_single(input,49);
    check(preset && near(preset->x,50),"the full move is accepted at the limit");
    // With MoveAmount 0 every preset sits on the initial position.
    const auto none=calc_single(label(0,4),9);
    check(none && near(none->x,0) && near(none->y,0),"MoveAmount 0 never moves");
}

void test_single_clip() {
    auto input=label(50,4);
    // A clip whose right edge is 60: a label moved to +12.5 overhangs by 2.5 and is pushed back.
    input.clip={-1000,-1000,60,1000};
    auto preset=calc_single(input,1);
    check(preset && near(preset->right,60) && near(preset->x,10),"an overhanging label is translated back inside the clip");
    // The container position is corrected by the same shift.
    check(preset && near(preset->left,-40),"the box moves with it");
    // A label wider than the clip cannot fit.
    input.clip={-10,-1000,10,1000};
    check(!calc_single(input,0),"a label wider than the clip is rejected");
    // A label entirely outside the clip is rejected.
    input=label(50,4);
    input.initial={5000,0,0};
    check(!calc_single(input,0),"a label outside the clip is rejected");
    // The shift needed to stay inside the clip may not exceed the allowed move (MoveAmount).
    input=label(10,4);
    input.initial={-90,0,0};
    input.clip={-100,-1000,1000,1000};
    check(!calc_single(input,0),"a 40 unit correction exceeds a 10 unit move budget");
    input=label(50,4);
    input.initial={-90,0,0};
    input.clip={-100,-1000,1000,1000};
    preset=calc_single(input,0);
    check(preset && near(preset->x,-50),"the same correction is allowed with a larger budget");
}

void test_multi() {
    MultiInput input;
    input.clip={0,0,100,50}; // left, bottom, right, top
    Transform a,b;
    a.position={20,10,0};b.position={95,10,0};
    input.children={{a,{-10,-5,0,10,5,0}},{b,{-10,-5,0,10,5,0}}};
    const auto first=calc_multi(input,0);
    check(first && near(first->left,10) && near(first->right,30) && near(first->tip_x,20) && near(first->tip_y,20) && first->child==0,"first child frame fits");
    check(!calc_multi(input,1),"a child that overhangs the clip is rejected (right edge 105 > 100)");
    check(!calc_multi(input,2),"a preset past the last child is rejected");
}

void test_design_state() {
    Design single;single.type=0;
    AutoLayoutData layout;layout.move_steps=2;layout.move_amount=10;
    std::size_t asked=0;
    single.init(layout,0,[&](int k)->std::optional<Preset> {++asked;if(k%2) return std::nullopt;Preset p;p.x=float(k);return p;});
    check(asked==33,"type 0 tries 16*moveSteps+1 presets");
    check(single.presets().size()==17 && single.presets()[3].x==6,"rejected presets are compacted away");
    // SETP stores the preset; PASS 2 locks the design to it.
    single.move_to_preset(3);
    single.pass(1);
    check(!single.locked(),"pass 1 does not lock");
    single.pass(2);
    check(single.locked(),"pass 2 locks");
    asked=0;
    single.init(layout,0,[&](int)->std::optional<Preset> {++asked;return Preset{};});
    check(asked==0 && single.presets().size()==1 && single.presets()[0].x==6,"a locked design offers only its chosen preset and measures nothing");
    single.pass(0);
    check(!single.locked(),"pass 0 unlocks again");
    Design multi;multi.type=1;
    multi.init(layout,6,[](int k)->std::optional<Preset> {Preset p;p.child=k;return p;});
    check(multi.presets().size()==6,"type 1 offers one preset per child");
    Design plain;plain.type=2;
    plain.pass(2);
    plain.init(layout,3,[](int)->std::optional<Preset> {return Preset{};});
    check(!plain.is_label() && !plain.locked() && plain.presets().empty(),"type 2 is not a label: no presets, never locked");
}

void test_do_layout_sequence() {
    for(const bool deletes:{false,true}) {
        std::string log;
        LayoutSteps steps;
        steps.pass=[&](unsigned n){log+="P"+std::to_string(n)+" ";};
        steps.recalculate=[&]{log+="R ";};
        steps.delete_inactive=[&]{log+="D ";return deletes;};
        steps.hide_inactive_road_labels=[&]{log+="H";};
        do_layout(steps);
        check(log==(deletes?"P0 R D P1 R P2 R H":"P0 R D P2 R H"),"DoLayout runs pass 1 only when DeleteInactive removed something");
    }
}

int main() {
    test_matrix();
    test_frames();
    test_single_presets();
    test_single_clip();
    test_multi();
    test_design_state();
    test_do_layout_sequence();
    std::cout<<"data point design tests passed\n";
}

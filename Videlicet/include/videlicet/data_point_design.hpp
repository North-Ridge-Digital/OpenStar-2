#pragma once
#include <array>
#include <functional>
#include <optional>
#include <vector>

// I2DataPointDesign.evp (the city / data point design of the map scenes) and the pass sequence of
// I2DesignAutoLayout::DoLayout, ported from the IDA decompile of the HD unit's plugins
// (docs/MAP_LABEL_DATA_POINTS.md). Pure: no scene, no files. The scene layer is map_labels.cpp.
namespace videlicet::data_point {
// evMatrix (I2DataPointDesign.evp 100017F0..): 4x4 floats, column-major, `v' = M v`. Every element is
// computed in double precision and rounded to float once, as the plugin's SSE code does.
struct Matrix {
    std::array<float,16> m;
    Matrix();
    void translate(float x,float y,float z);   // 10001850: this = this * T
    void scale(float x,float y,float z);       // 10001DD0: an axis whose factor is 0 is skipped
    Matrix& operator*=(const Matrix& other);   // 10001F30: this = this * other
    bool inverse();                            // 100031E0: cofactor expansion, false when |det| < 1.1920929e-7
    std::array<float,3> apply(const std::array<float,3>& v) const; // evVertex3D::operator*= 10001690
};
struct Transform {
    std::array<float,3> position{0,0,0},rotation{0,0,0},scaling{1,1,1},center{0,0,0};
};
// CVizmapsCommon::Transform 100013B0: translate(position), rotate, scale, translate(center). A non-zero
// rotation is not ported and throws.
Matrix transform_matrix(const Transform& transform);
// CVizmapsCommon::AbsoluteTransform 10001520 over the chain root .. container.
Matrix absolute_matrix(const std::vector<Transform>& root_to_leaf);

// CONTAINER::get_bounding_box result: left-bottom-back xyz, right-top-front xyz. Absent geometry reads as
// zeros (the plugin's evVertex3D locals are zero-initialised).
using Box=std::array<float,6>;
struct Frame {float left=3.4e38f,bottom=3.4e38f,right=-3.4e38f,top=-3.4e38f;};
// CVizmapsCommon::GetContainerFrame 10001150: the eight box corners through `mat`, x/y extremes.
Frame container_frame(const Box& box,const Matrix& mat);

struct Clip {float left=3.4e38f,bottom=3.4e38f,right=-3.4e38f,top=-3.4e38f;}; // clipBBox*, constructor 100043D0
struct MapClip {float left=0,right=0,top=0,bottom=0;}; // CI2MapData: I2Map OPTS clip percentages
// UpdateMapData 10004DE0: the I2Map container's geometry frame shrunk by the clip percentages.
Clip clip_box(const Frame& map_frame,const MapClip& percent);

struct AutoLayoutData {float move_amount=0;int move_steps=0;int max_labels=0;}; // I2DesignAutoLayout OPTS
struct Preset {
    float x=0,y=0,z=0;               // DesignType 0: container position
    float tip_x=0,tip_y=0;
    float left=0,bottom=0,right=0,top=0; // label box in the absolute frame
    int child=0;                     // DesignType 1: index of the child kept active
};
// DesignType 0 (CalcSingleDesign 10004670): preset 0 is the initial position, then `move_steps` rings of
// 16 directions at 22.5 degrees, up to MoveAmount percent of the label box.
struct SingleInput {
    std::vector<Transform> ancestors; // root .. parent of the design container
    Transform own;                    // the design container; its position is replaced by the preset
    Box box;                          // CONTAINER::get_bounding_box of the design container
    std::array<float,3> initial{0,0,0}; // m_InitialPos (LALO from WPosition)
    AutoLayoutData layout;
    Clip clip;
};
std::optional<Preset> calc_single(const SingleInput& input,int preset);
// DesignType 1 (CalcMultiDesign 100044A0): preset k is the k-th child's own frame.
struct MultiChild {Transform own;Box box;};
struct MultiInput {
    std::vector<Transform> chain; // root .. the design container (position already m_InitialPos)
    std::vector<MultiChild> children;
    Clip clip;
};
std::optional<Preset> calc_multi(const MultiInput& input,int preset);

// CI2DataPointDesign dispatcher state: PASS, INIT, GETP, SETP.
class Design {
public:
    int type=0;            // DesignType: 0 single, 1 multi, 2 not a label (never answers LBL?)
    bool is_label() const {return type<2;}
    // 'PASS': only designs below type 2 take it; pass 2 locks the design to its chosen preset.
    void pass(unsigned pass);
    bool locked() const {return locked_;}
    // 'INIT' preset table: locked -> the one locked preset; type 0 -> 16*moveSteps+1 candidates; type 1 -> one per
    // child; type 2 -> none. A candidate rejected by `calc` is not counted and the table is compacted.
    void init(const AutoLayoutData& layout,std::size_t children,const std::function<std::optional<Preset>(int)>& calc);
    const std::vector<Preset>& presets() const {return presets_;}
    // 'SETP' / MoveToPreset 100041E0: remembers the preset as the locked one.
    const Preset& move_to_preset(std::size_t index);
private:
    bool locked_=false;
    Preset locked_preset_;
    std::vector<Preset> presets_;
};

// I2DesignAutoLayout::DoLayout 100020F0 after the INIT to LabelManager (docs/MAP_LABEL_PLACEMENT.md).
struct LayoutSteps {
    std::function<void(unsigned)> pass;       // DoPass(n): PASS n to every road / data point design
    std::function<void()> recalculate;        // LabelManager*Recalculate INVOKE
    std::function<bool()> delete_inactive;    // DeleteInactive("I2DataPointDesign")
    std::function<void()> hide_inactive_road_labels;
};
void do_layout(const LayoutSteps& steps);
}

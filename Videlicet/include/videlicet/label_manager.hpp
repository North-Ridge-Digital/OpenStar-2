#pragma once
#include "videlicet/road_labels.hpp"
#include <array>
#include <cstddef>
#include <vector>

// CLabelManager (LabelManager.evp) pieces that sit around the FALP solver in road_labels.hpp: when Init runs
// (m_bInit), and the overlay screen transformer. docs/LABELMANAGER_MODES_EVIDENCE.md lists the address of
// every function reproduced here.
namespace videlicet::label_manager {

// ---- When the solve runs --------------------------------------------------------------------------
// m_bInit (CLabelManager +0x214C) is the only gate on a re-solve outside the Recalculate button:
//  * the 'INIT' message (OnDispatcher 100109C0, 0x494E4954, sent by I2DesignAutoLayout::DoLayout 100020F0 before its
//    passes) sets it;
//  * CLabelManager::Init 10010300 clears it first thing;
//  * PLUGIN_EXEC_PER_FIELD 10010B10 runs Init when it is set and the scene is not a Navigator scene;
//  * 'TICK' (0x5449434B, sent only by Navigator.evp) runs Init when it is set, then HideAndShowLabels(AlphaTime);
//  * OnCommand(1) (the Recalculate button) runs Init unconditionally.
// DoLayout's Recalculate commands run synchronously (api__everest_send_command 005FAC20 calls
// Communication::Process_Command directly), so once a layout finishes the flag is clear and no field re-solves.
class Trigger {
public:
    void init_message() {pending_=true;}
    // OnCommand(1): the Init always runs. Returns true.
    bool recalculate() {pending_=false;++inits_;return true;}
    // DoLayout's "Recalculate INVOKE" goes through api__everest_send_command 005FAC20, which drops (returns 0, prints
    // "IGNORING command ... due to BackLoading") a command that names the scene a background load is working on:
    // then Init does not run and m_bInit stays set. Returns whether Init ran.
    bool recalculate_command(bool dropped_by_background_load) {return dropped_by_background_load?false:recalculate();}
    // PLUGIN_EXEC_PER_FIELD: returns whether Init ran.
    bool per_field(bool navigator_scene) {
        if(navigator_scene || !pending_) return false;
        pending_=false;++inits_;return true;
    }
    // 'TICK': returns whether Init ran (HideAndShowLabels(AlphaTime) follows either way).
    bool tick_message() {
        if(!pending_) return false;
        pending_=false;++inits_;return true;
    }
    bool pending() const {return pending_;}
    std::size_t inits() const {return inits_;}
private:
    bool pending_=false;      // m_bInit
    std::size_t inits_=0;     // Init runs seen
};

// ---- Overlay: CScreenTransformer (VizMapsManager.dll 1001C3E0 / 1001C5D0) --------------------------------
// Labels in overlay mode (LabelManager EnableOverlay, FocusOnMap or Navigator scenes only) are moved onto the label
// camera's plane at the screen position the map camera gives their original tip.
using Matrix=std::array<double,16>; // column-major, as gluProject takes it
using Vec3=std::array<double,3>;
Matrix identity_matrix();
Matrix multiply(const Matrix& a,const Matrix& b); // a * b
bool invert(const Matrix& m,Matrix& out);
struct ScreenTransformer {
    Matrix source=identity_matrix();     // CAMERA::get_matrix of the map camera (projection * view), m_matrixSource
    Matrix target=identity_matrix();     // the label camera's matrix computed with the camera moved to the origin
    Vec3 target_position{0,0,0};         // m_vertexTargetCameraPosition: the label camera's real position
    int window_width=720,window_height=486; // m_iWindowWidth / m_iWindowHeight (EVEREST::get_window_size)
    // CScreenTransformer::Transform 1001C5D0: gluProject through `source`, gluUnProject through `target`, then the ray
    // from the target camera through that point is cut with the plane z = 0. The z of the result is 0.
    Vec3 transform(const Vec3& point) const;
};
// GetLabelPresetsData (overlay branch): the offset every preset of a label is shifted by.
std::array<double,2> overlay_offset(const ScreenTransformer& transformer,const Vec3& original_tip);
// The ten evVertex2D of a preset (tip, joint, caption box, label box) += offset (evVertex2D::operator+=).
road_labels::Preset translated(const road_labels::Preset& preset,double dx,double dy);
}

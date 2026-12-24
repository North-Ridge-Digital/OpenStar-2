#include "videlicet/plugin_census.hpp"
#include "videlicet/peak.hpp"
#include "videlicet/scene.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <map>
#include <set>
#include <string>

namespace videlicet::census {
namespace {
using S=Status;
constexpr std::string_view data_layer="datapool / local_data_session (Data* plugins)";
// Evidence for engine_inert rows: each plugin was decompiled from its own .evp
// with its PDB (2026-09-28, build/recon/i2p); every class callback named below
// is an empty function, apart from GUI-only OnUpdateUI (evSendGuiParameterShow).
constexpr PluginStatus table[]={
    // ---- implemented -------------------------------------------------------
    {"DataPool",S::implemented,data_layer,"datapool_registry.cpp, docs/DATA_PLUGINS*.md"},
    {"DataObject",S::implemented,data_layer,"local_data_session.cpp"},
    {"ControlDPObject",S::implemented,"local_data_session / control_dp_object","docs/CONTROL_ACTION.md, DATA_PLUGINS_3.md"},
    {"DataText",S::implemented,data_layer,"datatext.cpp"},
    {"DataImage",S::implemented,data_layer,"dataimage.cpp, docs/IMAGE_API_LIFECYCLE.md"},
    {"DataCondition",S::implemented,data_layer,"datacondition.cpp, docs/DATA_EXPRESSION.md"},
    {"DataSelector",S::implemented,data_layer,"dataselector.cpp"},
    {"DataSwitch",S::implemented,data_layer,"dataswitch.cpp"},
    {"DataActionTable",S::implemented,data_layer,"data_action.cpp, docs/DATA_EXPRESSION.md"},
    {"DataAction",S::implemented,data_layer,"data_action.cpp"},
    {"DataKeyFrame",S::implemented,data_layer,"data_driver.cpp, docs/DATA_PLUGINS.md"},
    {"DataKeyFrame2",S::implemented,data_layer,"data_driver.cpp; DataKeyFrame2.evp is the DataKeyFrame class under another plugin name"},
    {"DataAnim",S::implemented,data_layer,"data_driver.cpp"},
    {"DataRotation",S::implemented,data_layer,"data_driver.cpp"},
    {"DataParameter",S::implemented,data_layer,"data_driver.cpp"},
    {"DataPosition",S::implemented,data_layer,"data_driver.cpp; geographic Formats 7-9 throw"},
    {"DataNumber",S::implemented,data_layer,"data_driver.cpp"},
    {"DataKeyTime",S::implemented,data_layer,"datakeytime.cpp"},
    {"DataTime",S::implemented,data_layer,"data_time.cpp"},
    {"DataClock",S::implemented,data_layer,"data_clock.cpp"},
    {"DataTable",S::implemented,data_layer,"datatable.hpp"},
    {"DataMaterial",S::implemented,data_layer,"data_material.cpp"},
    {"DataMaterialTable",S::implemented,data_layer,"data_material.cpp"},
    {"DataMaterialIndex",S::implemented,data_layer,"data_material.cpp"},
    {"DataInRange",S::implemented,data_layer,"data_in_range.cpp"},
    {"DataMathObject",S::implemented,data_layer,"data_math_object.cpp"},
    {"DataGraphPoint",S::implemented,data_layer,"data_graph_point.cpp"},
    {"Data3DObject",S::implemented,data_layer,"data_3d_object.cpp, docs/DATA3DOBJECT_GEOM_SWAP.md"},
    {"DataMultiParam",S::implemented,data_layer,"data_multi_param.cpp, docs/DATA_MULTI_PARAM.md; FUNCTION/COMMAND/POSITION/ROTATION/IGNORE, GEOMETRY/SCALING/CENTER/ACTIVE refused"},
    {"DataObjectTracker",S::implemented,data_layer,"data_trackers.cpp (needs the render measurement pass)"},
    {"DataParamTracker",S::implemented,data_layer,"data_trackers.cpp"},
    {"DataMath",S::implemented,data_layer,"data_trackers.cpp"},
    {"DirectorTrigger",S::implemented,"director_trigger.cpp","docs/DIRECTOR_TRIGGER.md"},
    {"ConvertCase",S::implemented,"convert_case.cpp","docs/CONVERT_CASE.md"},
    {"DateTimeFormatter",S::implemented,"datetime_formatter.cpp","docs/DATE_TIME_FORMATTER.md"},
    {"System_time",S::implemented,"system_time.cpp","docs/SYSTEM_TIME.md"},
    {"I2Scroller",S::implemented,"control_plugins.cpp","docs/SCROLLER_EVIDENCE.md, CONTROL_ACTION.md"},
    {"Autofollow",S::implemented,"render.cpp layout phase","docs/AUTOFOLLOW.md, Autofollow.evp 10001140"},
    {"TextBG",S::implemented,"render.cpp layout phase","docs/TEXTBG.md"},
    {"WPosition",S::implemented,"render.cpp layout phase","WPosition.evp updateMapPosition 10001C00; Globe/CMR/terrain refused"},
    {"Maxsize",S::implemented,"maxsize.hpp + render.cpp layout phase",
     "Maxsize.evp PLUGIN_EXEC_PER_FIELD 1000111B (get/set scaling, bounding box 5EB0A0 -> 58AB30), init on first execute FUNC_PLUGIN::execute 5C2E20"},
    {"Mute",S::implemented,"render.cpp (draw gate)",
     "Mute.evp PLUGIN_CHANGED_CALLBACK 10001080 (= PLUGIN_AFTER_LOAD) -> CONTAINER::set_draw_geometry_active 5E6250; CONTAINER::draw 585330 tests m_bDrawGeometryActive; radio index 0 Off / 1 On"},
    {"TFxAlpha",S::implemented,"text_effect.cpp","docs/TFX_ALPHA_*.md"},
    {"TFxScale",S::implemented,"text_effect.cpp",
     "TextFxScale.evp per-character virtual 10001B20 (mask 4|8: scaling + anchor), anchor table 1000605C, api__set_text_property 601690; amount math shared with TFxAlpha (10001E10)"},
    {"TFxWrite",S::implemented,"text_effect.cpp + data_driver.cpp","TextFxWrite.evp progression 10001FA0 (shared with TFxAlpha), Text PLUGIN_CHANGED_CALLBACK 10001E50; iTextOrder != 0 refused (no corpus instance: the 3 HD scenes use 0)"},
    {"TFxArrange",S::implemented,"text_effect.cpp",
     "TextFxArrange.evp PLUGIN_EXEC_PER_FIELD 10001F70 -> 100014D0 (circle / wave, mask 0x80 layout records, api__get_font_char_width 5EF8F0, mask 1|2|8); "
     "docs/I2_FUNCTION_PLUGINS.md#tfxarrange; tfx_arrange_saved_state: 9 of 15 HD instances bit-exact, 6 saved after a text change"},
    {"TFxRotate",S::implemented,"text_effect.cpp",
     "TextFxRotate.evp per-character virtual 10001930 (mask 2|8: rotation + anchor), anchor table 1000605C, api__set_text_property 601690"},
    {"Temo",S::implemented,"render_temo.cpp","Temo.evp; docs/PRIORITIES.md Temo entries"},
    {"imageClip",S::implemented,"image_clip*.cpp","docs/IMAGE_CLIP_*.md (live Instance session still open)"},
    {"3DMapSetting",S::implemented,"map_lines.cpp / cwm_basemap.cpp","docs/3D_MAP_OVERLAYS_EVIDENCE.md"},
    {"NavScale",S::implemented,"render.cpp NavScale block + navigator.cpp",
     "NavScale.evp OnExecPerField 10001590: scale = (clamp(distance,near,far)-near)/(far-near)*(scale/10) on Navigator/FocusOnMap scenes (ctor 100016D0); runs only where CONTAINER::calculate_local_data 0058E8E0 visits the container (else the saved scaling stands until a design INIT sends RFSH); reproduces every visited instance's saved scaling (111/111 SD, 149/149 HD), the 32 that differ are unvisited templates; docs/NAVSCALE_EVIDENCE.md"},
    {"3DBorderManager",S::implemented,"map_lines.cpp (with 3DBorder geometry)","docs/3D_MAP_OVERLAYS_EVIDENCE.md"},
    {"3DRoadsManager",S::implemented,"map_lines.cpp (with 3DRoads geometry)","docs/3D_MAP_OVERLAYS_EVIDENCE.md"},
    {"CWMClient",S::implemented,"cwm_basemap.cpp","docs/CWM_MAP_CLIENT.md, CMR_FORMAT.md (licensed CMR files read with the owner's licence, --viz-licences)"},
    {"I2Map",S::implemented,"viz_engine.cpp (getCmr button); on-air callbacks are empty","docs/CWM_MAP_CLIENT.md"},
    // ---- partial -----------------------------------------------------------
    {"FocusOnMap",S::partial,"render.cpp uses the saved camera 2; navigator.cpp computes the navigator distance NavScale reads",
     "live camera (setReverseCamFlat 10005AD0) reproduces the saved camera; navigator distance (setReverseCam 10005E10, CalcPosition 10003510) is computed for flat GeoImage type-7 maps with PositionSource 0/1 only and matches the saved AbsoluteDistance in 13/13 corpus NavScale scenes; vertical aspect, orthographic camera, PositionSource 2/3 and globe/terrain sources throw or warn (docs/NAVIGATOR_NAVSCALE.md)"},
    {"ControlObject",S::partial,"viz_engine.cpp + control_object.cpp: ControlAction method 1 defers, `in` runs the queue, result chunking",
     "ControlObject.evp PLUGIN_CHANGED_CALLBACK 10015DD0, command_in 10015B80, set_result 100141A0, get_next_result_chunk 100122D0, DISPATCHER_CALLBACK 10019A30; entry/map/remap tables and ON/FOCUS/HIT/WITH/stop buttons are not reconstructed and throw (docs/CONTROL_OBJECT.md); manual-entry parse = set_entry_map 100134E0 / parse_line 100096F0, LIST throws with entries, remap or a bound ControlDPObject; nothing on the units or in the controller reaches `in` (docs/PLUGIN_BUTTONS_EVIDENCE.md)"},
    {"MoViz",S::partial,"plugin_buttons.cpp + viz_engine.cpp: graph buttons accepted, ClipURI path rewrite",
     "MoViz.evp ExecAction 1000B390 (buttons 18-25 only command the DirectShow graph and SCENE::redraw), changed_arg_clip_file_ 1000AF90 (ClipURI backslashes to slashes); no graph, no frames, ButtonClear (2x2 texture) not reconstructed; 4 HD/xD VideoFrame scenes, controller sends ClipURI SET and ButtonPlayFromStart (docs/PLUGIN_BUTTONS_EVIDENCE.md)"},
    // ---- engine-inert ------------------------------------------------------
    {"I2DataPoint",S::engine_inert,"controller metadata (UseSequence/SequenceGroup/SequenceNum)",
     "I2DataPoint.evp OnChanged 10001900, OnCommand 10001910, OnExecPerField 10001920, OnSave 10001930 empty; OnUpdateUI 100018B0 only shows/hides GUI parameters"},
    {"I2Text",S::engine_inert,"controller metadata (AllowNewLine)",
     "I2Text.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2ExternalImage",S::engine_inert,"controller metadata (Max/Min Width/Height)",
     "I2ExternalImage.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2Image",S::engine_inert,"controller metadata","I2Image.evp registers no parameter (Register 10001920, TotalSize 1); OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2ImageSequence",S::engine_inert,"controller metadata (SequenceType)","I2ImageSequence.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2ScrollElementDesign",S::engine_inert,"controller metadata (DataTableContainer)","I2ScrollElementDesign.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2ScrollerLinkedObject",S::engine_inert,"controller metadata (DataTableContainer)","I2ScrollerLinkedObject.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2Stats",S::engine_inert,"controller metadata (ImageClipContainer)","I2Stats.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2SceneTransitionInfo",S::engine_inert,"controller timing metadata (InitialPausePointName)","I2SceneTransitionInfo.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty; docs/TRANSITIONS.md"},
    {"I2System",S::engine_inert,"no parameters (evRegisterTotalSize 4): a marker; the 3D Crew's SharpSceneExport ConfigSystemSearch (SharpSceneExport.cs:1119) exports a container with I2System + DataObject as a \"system\" DataObject the controller fills","I2System.evp (HD unit, with PDB) OnUpdateUI 100018B0, OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty; Register 10001920 registers only info"},
    {"I2PausePointController",S::engine_inert,"controller metadata (Name, FieldName, Advanced, TotalDurationOffset)","I2PausePointController.evp OnChanged 100018E0, OnCommand 100018F0, OnExecPerField 10001900, OnSave 10001910 empty; OnUpdateUI 100018B0 only shows TotalDurationOffset (GUI)"},
    {"I2MovieClip",S::engine_inert,"controller metadata (MovieContainer, PausePointName, InitialDelayFrames)","I2MovieClip.evp OnUpdateUI 100018B0, OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty; Register 10001920"},
    {"I2PlaylistScrollElementDesign",S::engine_inert,"controller metadata (TargetScrollerContainer)","I2PlaylistScrollElementDesign.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2PlaylistScroller",S::engine_inert,"controller metadata (DirectorName, delays)","I2PlaylistScroller.evp OnChanged 100019C0, OnCommand 100019D0, OnExecPerField 100019E0, OnSave 100019F0 empty; OnUpdateUI 100018B0 GUI only"},
    {"I2DataWriter",S::engine_inert,"controller metadata (SourceDataType)","I2DataWriter.evp OnChanged 100018C0, OnCommand 100018D0, OnExecPerField 100018E0, OnSave 100018F0 empty"},
    {"I2MinMaxController",S::engine_inert,"controller metadata (FieldName)","I2MinMaxController.evp OnChanged 100018E0, OnCommand 100018F0, OnExecPerField 10001900, OnSave 10001910 empty"},
    {"I2Audio",S::engine_inert,"controller-read parameters; sound comes from stage SOUND tracks (audio.cpp)","I2Audio.evp OnChanged 10001A30, OnCommand 10001A40, OnExecPerField 10001A50, OnSave 10001A60 empty; docs/AUDIO_EVIDENCE.md"},
    {"I2SceneExport",S::engine_inert,"designer save-time export (ScenePreview/SceneLayout/SceneRefs XML)",
     "managed I2SceneExport.evp: CSceneExport.SaveScreenshot 380 / OnSave 880; docs/PREVIEW_PARITY.md. 8 native exports (jmp [VTableFixup slot] into the managed PLUGIN_*). OnExecPerField A50 runs OnCommand(1) -> Dump() (_SceneDump.xml) each field only when TWC_DUMP_SCENE=1 at construction; docs/I2_FUNCTION_PLUGINS.md"},
    {"I2PathRename",S::engine_inert,"designer save-time path rewriter",
     "managed I2PathRename.evp shares CSceneExport's class layout (CPathRename.OnSave 760). 8 native exports. OnExecPerField 770's flag is never set (dead); SDPath() runs from its button, rewrites the open scene's paths and logs to c:\\temp\\VIZRenamePaths.log; FixTextures is a no-op; docs/I2_FUNCTION_PLUGINS.md"},
    // ---- unhandled ---------------------------------------------------------
    {"LabelManager",S::partial,"label_manager.cpp + map_labels.cpp (Recalculate/INIT on the scene layer, FALP solver, collision modes 0/1, subsets, fade stage)",
     "LabelManager.evp (docs/LABELMANAGER_MODES_EVIDENCE.md, MAP_LABEL_SOLVER.md); overlay transform modelled but not applied; Optimal Angles, navigator culling/hop distance and auto labels not ported (unreachable or absent in the corpus)"},
    {"I2DataPointDesign",S::partial,"data_point_design.cpp (PASS/INIT/SETP, CalcSingleDesign/CalcMultiDesign, DeleteInactive)",
     "I2DataPointDesign.evp OnDispatcher 10004F70 (docs/MAP_LABEL_DATA_POINTS.md); design chains with rotation throw"},
    {"I2DesignAutoLayout",S::partial,"map_labels.cpp + data_point_design.cpp (Place pass 0/1/2, DoLayout)",
     "I2DesignAutoLayout.evp OnDispatcher 10001B70, OnCommand 10002290, DoLayout 100020F0 (docs/MAP_LABEL_SOLVER.md, MAP_LABEL_DATA_POINTS.md); a second layout in one scene (AddHolder accumulation) not modelled"},
    {"I2RoadLabelManager",S::implemented,"road_labels.cpp (Cut, road order, Place bookkeeping, show/hide, HideInactiveRoadLables)",
     "I2RoadLabelManager.evp dispatcher sub_10005960, PLUGIN_EXEC_ACTION 100060E0 (docs/MAP_LABEL_SOLVER.md); label_place_saved_state 27/30 road order, 8/8 placed shields"},
    {"I2RoadLabelDesign",S::implemented,"road_labels.cpp (pass-2 candidates, ROAD message)","I2RoadLabelDesign.evp dispatcher sub_10006D10 (docs/MAP_LABEL_SOLVER.md)"},
    {"ShowTimeCode",S::implemented,"system_time.cpp update_show_time_code (engine field pass; offline renders have no clock)","docs/SYSTEM_TIME.md: PLUGIN_EXEC_PER_FIELD 100010D0 writes api__get_time_code_char 5E89E0 (IntTimeToChar of Get_current_time_code) into its own Text geometry"},
    {"ImageLink",S::implemented,"image_link.cpp (engine field pass, offline run_until)","docs/IMAGE_LINK.md: PLUGIN_EXEC_PER_FIELD 1000131C -> 100011DC copies the local texture image to up to ten linked textures"},
    {"Magnify",S::implemented,"magnify.cpp (engine field pass, offline run_until)","docs/MAGNIFY.md: PLUGIN_EXEC_PER_FIELD 10001177 copies the parent texture (TEXTURE::operator= 66DEC0), maps it by scale/container scaling and position, effect = texture resolution (5F03F0/5F0860)"},
    {"Grid",S::unhandled,"not analyzed (1 scene)","no Grid.evp in the plugin directory"},
};
}
std::span<const PluginStatus> plugin_statuses() {return table;}
const PluginStatus* find_plugin_status(std::string_view name) {
    for(const auto& row:table) if(row.name==name) return &row;
    return nullptr;
}
std::string_view status_name(Status status) {
    switch(status) {
        case Status::implemented: return "implemented";
        case Status::partial: return "partial";
        case Status::engine_inert: return "engine-inert";
        case Status::unhandled: return "UNHANDLED";
    }
    return "?";
}
int plugin_census(const std::filesystem::path& root) {
    if(!std::filesystem::is_directory(root)) throw std::invalid_argument("plugin-census path is not a directory");
    struct Count {std::size_t instances=0;std::set<std::string> scenes;};
    std::map<std::string,Count> counts;
    std::size_t scenes=0,failures=0;
    for(const auto& entry:std::filesystem::recursive_directory_iterator(root)) {
        if(!entry.is_regular_file() || entry.path().extension()!=".peak") continue;
        const auto rel=entry.path().lexically_relative(root).generic_string();
        try {
            const auto file=peak::load(entry.path());
            if(file.header.kind!="Peak_Scene") continue;
            ++scenes;
            const auto source=scene::read(file,peak::parse_tags(file.payload));
            for(const auto& plugin:source.function_plugins) {
                auto& count=counts[plugin.name];
                ++count.instances;count.scenes.insert(rel);
            }
        } catch(const std::exception& error) {
            ++failures;std::cout<<"FAIL "<<rel<<": "<<error.what()<<'\n';
        }
    }
    std::vector<std::pair<std::string,Count>> rows(counts.begin(),counts.end());
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b) {
        return a.second.scenes.size()!=b.second.scenes.size()?a.second.scenes.size()>b.second.scenes.size():a.second.instances>b.second.instances;
    });
    std::cout<<"scenes="<<scenes<<" failures="<<failures<<"\n\nscenes\tinstances\tstatus\tplugin\tsubsystem / dependency\tevidence\n";
    std::map<Status,std::pair<std::size_t,std::size_t>> totals;
    std::vector<std::string> unclassified;
    for(const auto& [name,count]:rows) {
        const auto* status=find_plugin_status(name);
        if(!status) {unclassified.push_back(name);std::cout<<count.scenes.size()<<'\t'<<count.instances<<"\tUNCLASSIFIED\t"<<name<<"\t\t\n";continue;}
        auto& total=totals[status->status];
        total.first+=count.instances;total.second+=count.scenes.size();
        std::cout<<count.scenes.size()<<'\t'<<count.instances<<'\t'<<status_name(status->status)<<'\t'<<name<<'\t'
                 <<status->where<<'\t'<<status->evidence<<'\n';
    }
    std::cout<<"\ninstances / scene-memberships by status (a scene counts once per plugin):\n";
    for(const auto status:{Status::implemented,Status::partial,Status::engine_inert,Status::unhandled})
        std::cout<<status_name(status)<<"\t"<<totals[status].first<<" instances\t"<<totals[status].second<<" scene-memberships\n";
    std::cout<<"unclassified plugins: "<<unclassified.size()<<'\n';
    return failures==0 && unclassified.empty()?0:1;
}
}

#pragma once
// Record codecs: sync(io, record) reads or writes one native record, in the member order of the native Save().
#include "io.hpp"

namespace videlicet::scene_save::detail {

using namespace doc;

// animation
void sync(Io&, BezierHandle&);
void sync(Io&, AnimChannel&);                      // block chosen by channel.kind
void sync(Io&, AnimGroup&);                        // block chosen by group.kind
// owner animation (POSXYZ, MATERIAL, TEXTURE, ...): optional AN_* group with the given block token
inline void sync_anim(Io& io, std::optional<AnimGroup>& anim, GroupKind kind, std::uint16_t token) {
    opt(io, anim, {token}, [&](AnimGroup& g) {
        g.kind = kind;
        sync(io, g);
    });
}
void sync_named(Io&, NamedChannels&, std::uint16_t token);  // 1503 / 0C1D / 2B03
ChannelKind kind_from_channel_token(std::uint16_t token, bool& ok);

// small objects
void sync(Io&, PosXyz&);
void sync(Io&, RotationDoc&);
void sync(Io&, ScalingDoc&);
void sync(Io&, TransformationDoc&);
void sync(Io&, MaterialDoc&);
void sync_material_slot(Io&, MaterialSlot&);
void sync(Io&, KeyDoc&);
void sync(Io&, AlphaDoc&);
void sync(Io&, ExpertDoc&);
void sync(Io&, WindowMaskDoc&);
void sync_cache(Io&, CacheLayerDoc&, std::uint16_t token);  // 902 / 903 / 913
void sync(Io&, ShadowCasterDoc&);
void sync(Io&, ShadowReceiverDoc&);
void sync(Io&, ProjectorDoc&);
void sync(Io&, ProjectionTargetDoc&);
void sync(Io&, ExtrusionDoc&);
void sync(Io&, Spline3d&);
void sync(Io&, GeoRefDoc&);
void sync(Io&, ShaderDoc&);
void sync(Io&, FunctionList&);
void sync_plugin_params(Io&, std::vector<PluginParameter>&);

// geometry / texture
void sync(Io&, TextureDoc&);
void sync(Io&, PictureDoc&);
void sync(Io&, GeometryDoc&);
void sync(Io&, TreeDoc&);

// scene level
void sync(Io&, ContainerDoc&);
void sync(Io&, DirectorDoc&);
void sync(Io&, DeviceDoc&);
void sync(Io&, SoundChannelDoc&);
void sync(Io&, CgpClipChannelDoc&);
void sync(Io&, TargaChannelDoc&);
void sync(Io&, StageDoc&);
void sync(Io&, LightDoc&);
void sync(Io&, ClipperDoc&);
void sync(Io&, CameraDoc&);
void sync(Io&, SoundDoc&);
void sync(Io&, CgpDoc&);
void sync(Io&, TargaDoc&);
void sync(Io&, SceneDoc&);

// gates (the Get_animation_end predicates the native Save functions test)
double animation_end(const TransformationDoc&);
double animation_end(const MaterialDoc&);
double animation_end(const ContainerDoc&, const SaveOptions*);
double animation_end(const GeometryDoc&, const SaveOptions*);
double animation_end(const TreeDoc&, const SaveOptions*);
double animation_end(const FunctionList&);
double animation_end(const SoundChannelDoc::Animation&);
double animation_end(const TargaChannelDoc::Animation&);

}  // namespace videlicet::scene_save::detail

#pragma once
namespace videlicet::runtime::image_clip {
struct SizeOptions {
    bool scale_by=false,optimize_memory=false;
    float percent=100;
    unsigned keep_under=0; // Radio index: off,64,128,256,512,1024.
};
struct ClipSize {
    unsigned width=0,height=0,texture_width=0,texture_height=0;
    bool needs_scale=false;
};
// 10004290's positive ordinary sizing domain. needs_scale is sticky in the
// original: callers may pass their existing flag; this routine never clears it.
ClipSize select_size(unsigned width,unsigned height,SizeOptions options,bool needs_scale=false);
}

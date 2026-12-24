/* GATE SCAFFOLD ONLY - NOT part of the reconstructed source.  Minimal
 * gst/video stand-in for `gcc -fsyntax-only`; member names follow the DWARF
 * dump (include_raw/types_external.h), member types are compile-check
 * guesses only.  The real include set is documented in the group-2 report. */
#ifndef G2_GATE_GST_VIDEO_H
#define G2_GATE_GST_VIDEO_H

#include <gst/gst.h>

typedef enum { GST_VIDEO_FORMAT_UNKNOWN = 0, GST_VIDEO_FORMAT_YUY2 = 8,
               GST_VIDEO_FORMAT_YV12 = 9, GST_VIDEO_FORMAT_I420 = 10 } GstVideoFormat;
typedef struct _GstVideoFormatInfo { GstVideoFormat format; const char *name; } GstVideoFormatInfo;
typedef struct _anon_294c0 { int range, matrix, transfer, primaries; } GstVideoColorimetry;
typedef struct _GstVideoInfo {
    const GstVideoFormatInfo *finfo;
    int interlace_mode, flags, width, height;
    size_t size; int views;
    int chroma_site; GstVideoColorimetry colorimetry;
    int par_n, par_d, fps_n, fps_d;
    size_t offset[4]; int stride[4];
} GstVideoInfo;
typedef struct _GstVideoFrame {
    GstVideoInfo info; int flags;
    GstBuffer *buffer; void *meta; int id;
    void *data[4]; void *map[4];
} GstVideoFrame;

void gst_video_info_init(GstVideoInfo *i);
gboolean gst_video_info_from_caps(GstVideoInfo *i, GstCaps *caps);
GstCaps *gst_video_info_to_caps(GstVideoInfo *i);
gboolean gst_video_frame_map(GstVideoFrame *f, GstVideoInfo *i, GstBuffer *b, int flags);
void gst_video_frame_unmap(GstVideoFrame *f);

#endif /* G2_GATE_GST_VIDEO_H */

/* gate stand-in for <gst/video/video.h> */
#ifndef G3_GST_VIDEO_H
#define G3_GST_VIDEO_H
#include <gst/gst.h>
typedef struct _GstVideoFormatInfo {
    const gchar *name;
    guint8 w_sub[4], h_sub[4], plane[4], pstride[4];
    guint8 n_planes, bits, n_components;
    guint8 _pad[64];
} GstVideoFormatInfo;
typedef struct {
    const GstVideoFormatInfo *finfo;
    gint width, height;
    gint stride[8];
    gsize size;
    guint8 _pad[32];
} GstVideoInfoFull;
gboolean gst_video_info_from_caps(gpointer, GstCaps *);
gboolean gst_video_frame_map(gpointer, gpointer, gpointer, gint);
void gst_video_frame_unmap(gpointer);
#endif

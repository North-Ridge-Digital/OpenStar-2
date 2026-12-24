#ifndef G3_GST_EXT
#define G3_GST_EXT
/* external GStreamer typedefs (types_external.h) */
typedef void (*GstAudioFormatPack)(const GstAudioFormatInfo * , GstAudioPackFlags , const gpointer , gpointer , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-format.h:209 */
typedef void (*GstAudioFormatUnpack)(const GstAudioFormatInfo * , GstAudioPackFlags , gpointer , const gpointer , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/audio/audio-format.h:194 */
typedef gboolean (*GstBusFunc)(GstBus * , GstMessage * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstbus.h:106 */
typedef gboolean (*GstClockCallback)(GstClock * , GstClockTime , GstClockID , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstclock.h:259 */
typedef void (*GstCollectDataDestroyNotify)(GstCollectData * );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:51 */
typedef GstFlowReturn (*GstCollectPadsClipFunction)(GstCollectPads * , GstCollectData * , GstBuffer * , GstBuffer * * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:235 */
typedef gboolean (*GstCollectPadsEventFunction)(GstCollectPads * , GstCollectData * , GstEvent * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:196 */
typedef GstFlowReturn (*GstCollectPadsFunction)(GstCollectPads * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:144 */
typedef gboolean (*GstCollectPadsQueryFunction)(GstCollectPads * , GstCollectData * , GstQuery * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/base/gstcollectpads.h:213 */
typedef void (*GstDebugFuncPtr)(void);  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:310 */
typedef void (*GstIteratorCopyFunction)(const GstIterator * , GstIterator * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:74 */
typedef gboolean (*GstIteratorFoldFunction)(const GValue * , GValue * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:151 */
typedef void (*GstIteratorForeachFunction)(const GValue * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:139 */
typedef void (*GstIteratorFreeFunction)(GstIterator * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:130 */
typedef GstIteratorItem (*GstIteratorItemFunction)(GstIterator * , const GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:89 */
typedef GstIteratorResult (*GstIteratorNextFunction)(GstIterator * , GValue * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:105 */
typedef void (*GstIteratorResyncFunction)(GstIterator * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstiterator.h:119 */
typedef void (*GstLogFunction)(GstDebugCategory * , GstDebugLevel , const gchar * , const gchar * , gint , GObject * , GstDebugMessage * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstinfo.h:250 */
typedef GstMemory * (*GstMemoryCopyFunction)(GstMemory * , gssize , gssize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmemory.h:234 */
typedef gboolean (*GstMemoryIsSpanFunction)(GstMemory * , GstMemory * , gsize * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmemory.h:261 */
typedef gpointer (*GstMemoryMapFunction)(GstMemory * , gsize , GstMapFlags );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmemory.h:209 */
typedef GstMemory * (*GstMemoryShareFunction)(GstMemory * , gssize , gssize );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmemory.h:248 */
typedef void (*GstMemoryUnmapFunction)(GstMemory * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmemory.h:219 */
typedef void (*GstMetaFreeFunction)(GstMeta * , GstBuffer * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmeta.h:114 */
typedef gboolean (*GstMetaInitFunction)(GstMeta * , gpointer , GstBuffer * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmeta.h:105 */
typedef gboolean (*GstMetaTransformFunction)(GstBuffer * , GstMeta * , GstBuffer * , GQuark , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstmeta.h:163 */
typedef GstMiniObject * (*GstMiniObjectCopyFunction)(const GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:47 */
typedef gboolean (*GstMiniObjectDisposeFunction)(GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:60 */
typedef void (*GstMiniObjectFreeFunction)(GstMiniObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstminiobject.h:68 */
typedef gboolean (*GstPadActivateFunction)(GstPad * , GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:231 */
typedef gboolean (*GstPadActivateModeFunction)(GstPad * , GstObject * , GstPadMode , gboolean );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:243 */
typedef GstFlowReturn (*GstPadChainFunction)(GstPad * , GstObject * , GstBuffer * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:268 */
typedef GstFlowReturn (*GstPadChainListFunction)(GstPad * , GstObject * , GstBufferList * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:291 */
typedef gboolean (*GstPadEventFunction)(GstPad * , GstObject * , GstEvent * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:357 */
typedef GstFlowReturn (*GstPadGetRangeFunction)(GstPad * , GstObject * , guint64 , guint , GstBuffer * * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:341 */
typedef GstIterator * (*GstPadIterIntLinkFunction)(GstPad * , GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:376 */
typedef GstPadLinkReturn (*GstPadLinkFunction)(GstPad * , GstObject * , GstPad * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:408 */
typedef GstPadProbeReturn (*GstPadProbeCallback)(GstPad * , GstPadProbeInfo * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:575 */
typedef gboolean (*GstPadQueryFunction)(GstPad * , GstObject * , GstQuery * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:391 */
typedef gboolean (*GstPadStickyEventsForeachFunction)(GstPad * , GstEvent * * , gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:596 */
typedef void (*GstPadUnlinkFunction)(GstPad * , GstObject * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstpad.h:418 */
typedef gboolean (*GstPluginInitFunc)(GstPlugin * );  /* C:/MinGW/include/gstreamer-1.0/gst/gstplugin.h:118 */
typedef void (*GstTaskFunction)(gpointer );  /* C:/MinGW/include/gstreamer-1.0/gst/gsttask.h:38 */
typedef void (*GstVideoFormatPack)(const GstVideoFormatInfo * , GstVideoPackFlags , const gpointer , gint , gpointer * , const gint * , GstVideoChromaSite , gint , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-format.h:272 */
typedef void (*GstVideoFormatUnpack)(const GstVideoFormatInfo * , GstVideoPackFlags , gpointer , const gpointer * , const gint * , gint , gint , gint );  /* C:/MinGW/include/gstreamer-1.0/gst/video/video-format.h:247 */
#endif

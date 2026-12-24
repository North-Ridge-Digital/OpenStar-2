#ifndef G3_GLIB_EXT
#define G3_GLIB_EXT
/* external glib typedefs (types_external.h) */
typedef void (*GCallback)(void);  /* C:/MinGW/include/glib-2.0/gobject/gclosure.h:88 */
typedef void (*GClassInitFunc)(gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:837 */
typedef void (*GClosureMarshal)(GClosure * , GValue * , guint , const GValue * , gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gclosure.h:117 */
typedef void (*GClosureNotify)(gpointer , GClosure * );  /* C:/MinGW/include/glib-2.0/gobject/gclosure.h:97 */
typedef gint (*GCompareFunc)(gconstpointer , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/gtypes.h:82 */
typedef void (*GDestroyNotify)(gpointer );  /* C:/MinGW/include/glib-2.0/glib/gtypes.h:89 */
typedef gboolean (*GEqualFunc)(gconstpointer , gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/gtypes.h:87 */
typedef void (*GFunc)(gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gtypes.h:90 */
typedef void (*GHFunc)(gpointer , gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/glib/gtypes.h:93 */
typedef gboolean (*GHRFunc)(gpointer , gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/glib/ghash.h:41 */
typedef guint (*GHashFunc)(gconstpointer );  /* C:/MinGW/include/glib-2.0/glib/gtypes.h:92 */
typedef void (*GHookFinalizeFunc)(GHookList * , GHook * );  /* C:/MinGW/include/glib-2.0/glib/ghook.h:53 */
typedef gboolean (*GIOFunc)(GIOChannel * , GIOCondition , gpointer );  /* C:/MinGW/include/glib-2.0/glib/giochannel.h:142 */
typedef void (*GInstanceInitFunc)(GTypeInstance * , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:867 */
typedef void (*GInterfaceFinalizeFunc)(gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:889 */
typedef void (*GInterfaceInitFunc)(gpointer , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gtype.h:878 */
typedef void (*GPrintFunc)(const gchar * );  /* C:/MinGW/include/glib-2.0/glib/gmessages.h:235 */
typedef gboolean (*GSignalAccumulator)(GSignalInvocationHint * , GValue * , const GValue * , gpointer );  /* C:/MinGW/include/glib-2.0/gobject/gsignal.h:95 */
typedef void (*GSourceDummyMarshal)(void);  /* C:/MinGW/include/glib-2.0/glib/gmain.h:192 */
typedef gboolean (*GSourceFunc)(gpointer );  /* C:/MinGW/include/glib-2.0/glib/gmain.h:137 */
typedef gpointer (*GThreadFunc)(gpointer );  /* C:/MinGW/include/glib-2.0/glib/gthread.h:47 */
typedef void (*GWeakNotify)(gpointer , GObject * );  /* C:/MinGW/include/glib-2.0/gobject/gobject.h:234 */
#endif

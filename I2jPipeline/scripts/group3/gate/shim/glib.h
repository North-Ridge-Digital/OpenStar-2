/* gate stand-in for <glib.h> (real glib headers were not found on this
 * machine; this reproduces just the surface the refined sources touch). */
#ifndef G3_GLIB_H
#define G3_GLIB_H

#include <stddef.h>
#include <stdint.h>

typedef void (*GDestroyNotify)(void *);
typedef char gchar;
typedef unsigned char guchar;
typedef short gshort;
typedef unsigned short gushort;
typedef int gint;
typedef unsigned int guint;
typedef long glong;
typedef unsigned long gulong;
typedef int gboolean;
typedef int8_t gint8;
typedef uint8_t guint8;
typedef int16_t gint16;
typedef uint16_t guint16;
typedef int32_t gint32;
typedef uint32_t guint32;
typedef int64_t gint64;
typedef uint64_t guint64;
typedef float gfloat;
typedef double gdouble;
typedef size_t gsize;
typedef ptrdiff_t gssize;
typedef void *gpointer;
typedef const void *gconstpointer;
typedef guint32 GQuark;
typedef gsize GType;
typedef gint64 GstClockTime;
typedef gint64 GstClockTimeDiff;

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#ifndef NULL
#define NULL ((void *)0)
#endif
#define G_MAXUINT 0xFFFFFFFFu
#define G_MAXUINT64 0xFFFFFFFFFFFFFFFFull
#define GST_CLOCK_TIME_NONE ((GstClockTime)-1)

/* minimal core structs (member views used by the decompilation) */
typedef struct _GTypeClass { GType g_type; } GTypeClass;
typedef struct _GTypeInstance { GTypeClass *g_class; } GTypeInstance;
typedef struct _GData GData;
typedef struct _GObject {
    GTypeInstance g_type_instance;
    volatile guint ref_count;
    GData *qdata;
} GObject;
typedef struct _GParamSpec {
    GTypeInstance g_type_instance;
    const gchar *name;
    guint32 flags;
    GType value_type;
} GParamSpec;
typedef struct _GValue { GType g_type; gpointer data[2]; } GValue;
typedef struct _GList { gpointer data; struct _GList *next, *prev; } GList;
typedef struct _GSList { gpointer data; struct _GSList *next; } GSList;
typedef struct _GQueue { GList *head, *tail; guint length; } GQueue;
typedef struct _GCond GCond;
typedef struct _GMutex { gpointer p[2]; } GMutex;
typedef struct _GError { GQuark domain; gint code; gchar *message; } GError;
typedef struct _GHashTable GHashTable;
typedef struct _GIOChannel GIOChannel;
typedef struct _GIOFuncs GIOFuncs;
typedef struct _GString GString;
typedef struct _GArray GArray;
typedef struct _GEnumValue GEnumValue;
typedef struct _GClosure GClosure;
typedef struct _GClosureNotifyData GClosureNotifyData;
typedef struct _GHook GHook;
typedef struct _GHookList GHookList;
typedef struct _GSignalInvocationHint GSignalInvocationHint;
typedef struct _GSignalEmissionHint GSignalEmissionHint;
typedef struct _GSignalQuery GSignalQuery;
typedef struct _GMarkupParseContext GMarkupParseContext;
typedef struct _GParamSpecPool GParamSpecPool;
typedef struct _GParamSpecTypeInfo GParamSpecTypeInfo;
typedef struct _GCClosure GCClosure;
typedef struct _GEnumClass GEnumClass;
typedef struct _GFlagsClass GFlagsClass;
typedef struct _GTypeCValue GTypeCValue;
typedef struct _GTypeValueTable GTypeValueTable;
typedef struct _GTypeQuery GTypeQuery;
typedef struct _GTypeInterface GTypeInterface;
typedef struct _GObjectConstructParam GObjectConstructParam;
typedef struct _GInitiallyUnowned GInitiallyUnowned;
typedef struct _GTypePlugin GTypePlugin;
typedef struct _GParameter GParameter;
typedef struct _GMainContext GMainContext;
typedef struct _GMainLoop GMainLoop;
typedef struct _GSList GSList;
typedef struct _GMemVTable GMemVTable;
typedef struct _GNode GNode;
typedef struct _GTrashStack GTrashStack;
typedef struct _GTree GTree;
typedef struct _GSequence GSequence;
typedef struct _GSequenceIter GSequenceIter;
typedef struct _GRegex GRegex;
typedef struct _GMatchInfo GMatchInfo;
typedef struct _GTimeZone GTimeZone;
typedef struct _GDateTime GDateTime;
typedef struct _GVariant GVariant;
typedef struct _GVariantType GVariantType;
typedef guint GSignalFlags;
typedef guint GConnectFlags;
typedef guint GIOCondition2;
typedef gint GLogLevelFlags;
typedef gint GSpawnFlags;
typedef gint GUserDirectory;
typedef gint GLogLevelFlags2;
typedef gint64 GTimeVal64;
typedef struct { glong tv_sec; glong tv_usec; } GTimeVal;
typedef struct _GMarkupParseContext GMarkupParseContext;
typedef void (*GMarkupStartElementFunc)(GMarkupParseContext *, const gchar *,
                                        const gchar **, const gchar **, gpointer, GError **);
typedef void (*GMarkupEndElementFunc)(GMarkupParseContext *, const gchar *, gpointer, GError **);
typedef void (*GMarkupTextFunc)(GMarkupParseContext *, const gchar *, gsize, gpointer, GError **);
typedef void (*GMarkupPassthroughFunc)(GMarkupParseContext *, const gchar *, gsize, gpointer, GError **);
typedef void (*GMarkupErrorFunc)(GMarkupParseContext *, GError *, gpointer);
typedef struct {
    GMarkupStartElementFunc start_element;
    GMarkupEndElementFunc end_element;
    GMarkupTextFunc text;
    GMarkupPassthroughFunc passthrough;
    GMarkupErrorFunc error;
} GMarkupParser;
GMarkupParseContext *g_markup_parse_context_new(const GMarkupParser *, guint, gpointer, GDestroyNotify);
gboolean g_markup_parse_context_parse(GMarkupParseContext *, const gchar *, gsize, GError **);
gboolean g_markup_parse_context_end_parse(GMarkupParseContext *, GError **);
void g_markup_parse_context_free(GMarkupParseContext *);
void g_markup_parse_context_get_position(GMarkupParseContext *, gint *, gint *);
typedef struct _GValueArray GValueArray;
typedef struct _GScanner GScanner;
typedef guint GIOCondition;

typedef void (*GFunc)(gpointer, gpointer);
typedef gint (*GCompareFunc)(gconstpointer, gconstpointer);
typedef guint (*GHashFunc)(gconstpointer);
typedef void (*GPrintFunc)(const gchar *);
typedef struct _GstDebugCategory GstDebugCategory;
typedef struct _GstDebugMessage GstDebugMessage;
typedef enum { GST_LEVEL_NONE = 0, GST_LEVEL_ERROR = 1, GST_LEVEL_WARNING = 2,
               GST_LEVEL_INFO = 3, GST_LEVEL_DEBUG = 4, GST_LEVEL_LOG = 5,
               GST_LEVEL_FIXME = 6, GST_LEVEL_TRACE = 7, GST_LEVEL_MEMDUMP = 9 } GstDebugLevel;

extern const guint16 *const _g_ascii_table;

/* common glib entry points (implicit decls are only warnings on GCC 13, but
 * these keep the signatures straight where the export smeared arguments) */
gpointer g_malloc(gsize);
gpointer g_malloc0(gsize);
void g_free(gpointer);
gchar *g_strdup(const gchar *);
gchar *g_strndup(const gchar *, gsize);
gchar *g_strdup_printf(const gchar *, ...);
gchar *g_strconcat(const gchar *, ...);
gchar **g_strsplit_set(const gchar *, const gchar *, gint);
void g_strfreev(gchar **);
gchar *g_strchug(gchar *);
gchar *g_strchomp(gchar *);
gboolean g_str_has_prefix(const gchar *, const gchar *);
gboolean g_str_equal(gconstpointer, gconstpointer);
gchar *g_strstr_len(const gchar *, gssize, const gchar *);
gint64 g_ascii_strtoll(const gchar *, gchar **, guint);
void g_print(const gchar *, ...);
void g_printerr(const gchar *, ...);
void g_log(const gchar *, guint, const gchar *, ...);
GPrintFunc g_set_print_handler(GPrintFunc);
GPrintFunc g_set_printerr_handler(GPrintFunc);
void g_return_if_fail_warning(const gchar *, const gchar *, const gchar *);
gpointer g_slice_alloc(gsize);
gpointer g_slice_alloc0(gsize);
void g_slice_free1(gsize, gpointer);
GList *g_list_append(GList *, gpointer);
GList *g_list_free(GList *);
GList *g_list_delete_link(GList *, GList *);
guint g_list_length(GList *);
GSList *g_slist_append(GSList *, gpointer);
void g_cond_wait(GCond *, GMutex *);
void g_cond_signal(GCond *);
GQueue *g_queue_new(void);
GQuark g_quark_from_string(const gchar *);
void g_datalist_init(GData **);
void g_datalist_id_set_data_full(GData **, GQuark, gpointer, GDestroyNotify);
gpointer g_datalist_get_data(GData **, const gchar *);
gint g_atomic_int_inc(volatile gint *);
gpointer g_atomic_pointer_get(gpointer *);
gboolean g_once_init_enter(volatile void *);
void g_once_init_leave(volatile void *, gsize);
const gchar *g_intern_static_string(const gchar *);
void g_assertion_message_expr(const gchar *, const gchar *, gint, const gchar *, const gchar *);
GType g_type_register_static_simple(GType, const gchar *, guint, gpointer, guint, gpointer, gpointer);
gpointer g_type_class_peek_parent(gpointer);
gpointer g_type_check_class_cast(gpointer, GType);
gpointer g_type_check_instance_cast(gpointer, GType);
gboolean g_type_check_instance_is_a(gpointer, GType);
const gchar *g_type_name(GType);
gboolean g_type_check_value(GValue *);
void g_value_init(GValue *, GType);
void g_value_unset(GValue *);
void g_value_set_boolean(GValue *, gboolean);
void g_value_set_int(GValue *, gint);
void g_value_set_int64(GValue *, gint64);
void g_value_set_uint(GValue *, guint);
void g_value_set_uint64(GValue *, guint64);
void g_value_set_string(GValue *, const gchar *);
gint g_value_get_int(const GValue *);
gint64 g_value_get_int64(const GValue *);
guint g_value_get_uint(const GValue *);
guint64 g_value_get_uint64(const GValue *);
gboolean g_value_get_boolean(const GValue *);
const gchar *g_value_get_string(const GValue *);
gchar *g_value_dup_string(const GValue *);
gpointer g_value_get_object(const GValue *);
void g_value_set_object(GValue *, gpointer);
GParamSpec *g_param_spec_int(const gchar *, const gchar *, const gchar *, gint, gint, gint, guint);
GParamSpec *g_param_spec_uint(const gchar *, const gchar *, const gchar *, guint, guint, guint, guint);
GParamSpec *g_param_spec_int64(const gchar *, const gchar *, const gchar *, gint64, gint64, gint64, guint);
GParamSpec *g_param_spec_uint64(const gchar *, const gchar *, const gchar *, guint64, guint64, guint64, guint);
GParamSpec *g_param_spec_boolean(const gchar *, const gchar *, const gchar *, gboolean, guint);
GParamSpec *g_param_spec_string(const gchar *, const gchar *, const gchar *, const gchar *, guint);
void g_object_class_install_property(gpointer, guint, GParamSpec *);
GParamSpec *g_object_class_find_property(gpointer, const gchar *);
void g_object_set(gpointer, const gchar *, ...);
void g_object_get(gpointer, const gchar *, ...);
void g_object_set_property(gpointer, const gchar *, const GValue *);
void g_object_get_property(gpointer, const gchar *, GValue *);
gpointer g_object_ref(gpointer);
void g_object_unref(gpointer);

/* G_LOG_LEVEL_* come from the dumped GLogLevelFlags enum in TwcDwarfTypes.h */
static inline int g_ascii_isspace(int c) {
    return (*(_g_ascii_table + 2 * (guchar)c + 1) & 1) != 0;
}

#include "glib_ext_typedefs.h"

#endif /* G3_GLIB_H */

/* stubs/glib.h -- SYNTAX-GATE STUB.  NOT original code and NOT an SDK.
 *
 * Minimal GLib/GObject declaration shim for `gcc -fsyntax-only` of the
 * reconstructed sources when the real MinGW glib-2.0 headers (the binary was
 * built against C:/MinGW/include/glib-2.0) are unavailable.  Types follow
 * the DWARF records in include_raw/hd/types_external.h; function shapes are the
 * standard GLib 2 signatures.  Do not link against this.
 */
#ifndef STUB_GLIB_H
#define STUB_GLIB_H

#include <stddef.h>
#include <stdarg.h>

/* ---- basic types (win32 sizes, from DWARF) ---------------------------- */
typedef char           gchar;
typedef unsigned char  guchar;
typedef short          gshort;
typedef unsigned short gushort;
typedef int            gint;
typedef unsigned int   guint;
typedef long           glong;
typedef unsigned long  gulong;
typedef int            gboolean;
typedef signed char    gint8;
typedef unsigned char  guint8;
typedef short          gint16;
typedef unsigned short guint16;
typedef int            gint32;
typedef unsigned int   guint32;
typedef long long      gint64;
typedef unsigned long long guint64;
typedef float          gfloat;
typedef double         gdouble;
typedef size_t         gsize;
typedef ptrdiff_t      gssize;
typedef void *         gpointer;
typedef const void *   gconstpointer;
typedef guint32        GQuark;
typedef gsize          GType;

#define TRUE 1
#define FALSE 0
#ifndef NULL
#define NULL ((void *)0)
#endif

/* ---- GObject core ----------------------------------------------------- */
typedef struct _GValue GValue;
typedef struct _GParamSpec GParamSpec;
typedef struct _GTypeClass { GType g_type; } GTypeClass;
typedef struct _GTypeInstance { GTypeClass *g_class; } GTypeInstance;
typedef struct _GObject GTypeInstance_dummy;
struct _GObject {
  GTypeInstance g_type_instance;
  guint ref_count;
  void *qdata;
};
typedef struct _GObject GObject;
typedef struct _GObjectClass {
  GTypeClass g_type_class;
  guint constructor;
  void (*set_property)(GObject *, guint, const GValue *, GParamSpec *);
  void (*get_property)(GObject *, guint, GValue *, GParamSpec *);
  void (*dispose)(GObject *);
  void (*finalize)(GObject *);
} GObjectClass;
struct _GValue { GType g_type; guint64 data[2]; };
struct _GParamSpec {
  GTypeInstance g_type_instance;
  const gchar *name;
};
typedef struct _GData GData;
typedef struct _GHashTable GHashTable;
typedef struct _GArray GArray;
typedef struct _GByteArray GByteArray;
typedef struct _GPtrArray GPtrArray;
typedef struct _GList { void *data; struct _GList *next, *prev; } GList;
typedef struct _GSList { void *data; struct _GSList *next; } GSList;
typedef union _GMutex { void *p; guint i[1]; } GMutex;
typedef struct _GRecMutex { void *p; guint i[2]; } GRecMutex;
typedef struct _GCond { void *p; guint i[2]; } GCond;
typedef struct _GEnumValue { gint value; const gchar *value_name; const gchar *value_nick; } GEnumValue;
typedef gint (*GCompareFunc)(gconstpointer a, gconstpointer b);
typedef void (*GFunc)(gpointer data, gpointer user_data);
typedef void (*GClassInitFunc)(gpointer class_ptr);
typedef void (*GInstanceInitFunc)(gpointer instance);

/* fundamental type numbers seen in the binary: G_TYPE_OBJECT == 80 */
#define G_TYPE_OBJECT   ((GType)80)
#define G_TYPE_STRING   ((GType)64)
#define G_TYPE_INT      ((GType)24)
#define G_TYPE_UINT     ((GType)28)
#define G_TYPE_BOOLEAN  ((GType)20)
#define G_TYPE_DOUBLE   ((GType)60)
#define G_TYPE_BOXED    ((GType)68)
#define G_TYPE_ENUM     ((GType)48)
#define G_TYPE_FLAGS    ((GType)52)
#define G_TYPE_INVALID  ((GType)0)
#define G_TYPE_NONE     ((GType)4)
#define G_TYPE_GTYPE    ((GType)76)

#define G_OBJECT_GET_CLASS(o)    ((GObjectClass *)(((GTypeInstance *)(o))->g_class))
#define G_TYPE_FROM_INSTANCE(i)  (((GTypeInstance *)(i))->g_class->g_type)

/* GLib API surface used by the reconstruction (standard signatures) */
gpointer g_malloc(gsize n);
gpointer g_malloc0(gsize n);
gpointer g_malloc0_n(gsize n, gsize size);
gpointer g_realloc(gpointer p, gsize n);
gpointer g_realloc_n(gpointer p, gsize n, gsize size);
void     g_free(gpointer p);
gchar *  g_strdup(const gchar *s);
gchar *  g_strdup_printf(const gchar *fmt, ...);
void     g_printerr(const gchar *fmt, ...);
void     g_print(const gchar *fmt, ...);
void     g_log(const gchar *domain, int level, const gchar *fmt, ...);
void     g_return_if_fail_warning(const gchar *domain, const gchar *expr,
                                  const gchar *msg);
void     g_assertion_message_expr(const gchar *domain, const gchar *file,
                                  int line, const gchar *func,
                                  const gchar *expr);
void     g_assertion_message(const gchar *domain, const gchar *file,
                             int line, const gchar *func, const gchar *msg);
gboolean g_str_has_prefix(const gchar *s, const gchar *prefix);
gint     g_strcmp0(const gchar *a, const gchar *b);

GMutex * g_mutex_new(void);
void     g_mutex_free(GMutex *m);
void     g_mutex_lock(GMutex *m);
void     g_mutex_unlock(GMutex *m);
void     g_rec_mutex_lock(GRecMutex *m);
void     g_rec_mutex_unlock(GRecMutex *m);

void     g_list_free(GList *l);
GSList * g_slist_append(GSList *l, gpointer data);
GSList * g_slist_prepend(GSList *l, gpointer data);
void     g_slist_free(GSList *l);

GType    g_type_register_static_simple(GType parent, const gchar *name,
                                       guint class_size,
                                       GClassInitFunc class_init,
                                       guint instance_size,
                                       GInstanceInitFunc instance_init,
                                       gpointer reserved);
gpointer g_type_class_peek_parent(gpointer klass);
gpointer g_type_check_class_cast(GTypeClass *klass, GType type);
gpointer g_type_check_instance_cast(GTypeInstance *obj, GType type);
gboolean g_type_check_instance_is_a(gpointer obj, GType type);
const gchar *g_type_name(GType type);
const gchar *g_intern_static_string(const gchar *s);
gint     g_atomic_pointer_get(void *atomic);
gboolean g_once_init_enter(void *location);
void     g_once_init_leave(void *location, gsize value);
GType    g_enum_register_static(const gchar *name, const GEnumValue *values);

gpointer g_object_new(GType type, const gchar *first, ...);
void     g_object_ref_sink(gpointer obj);
void     g_object_unref(gpointer obj);
gpointer g_object_ref(gpointer obj);
void     g_object_set(gpointer obj, const gchar *first, ...);
void     g_object_get(gpointer obj, const gchar *first, ...);
void     g_object_class_install_property(GObjectClass *klass, guint id,
                                         GParamSpec *pspec);

GParamSpec *g_param_spec_enum(const gchar *name, const gchar *nick,
                              const gchar *blurb, GType enum_type,
                              gint default_value, guint flags);
GParamSpec *g_param_spec_uint(const gchar *name, const gchar *nick,
                              const gchar *blurb, guint min, guint max,
                              guint def, guint flags);
GParamSpec *g_param_spec_uint64(const gchar *name, const gchar *nick,
                                const gchar *blurb, guint64 min, guint64 max,
                                guint64 def, guint flags);
GParamSpec *g_param_spec_int(const gchar *name, const gchar *nick,
                             const gchar *blurb, gint min, gint max,
                             gint def, guint flags);
GParamSpec *g_param_spec_string(const gchar *name, const gchar *nick,
                                const gchar *blurb, const gchar *def,
                                guint flags);
GParamSpec *g_param_spec_boolean(const gchar *name, const gchar *nick,
                                 const gchar *blurb, gboolean def,
                                 guint flags);
GParamSpec *g_param_spec_boxed(const gchar *name, const gchar *nick,
                               const gchar *blurb, GType boxed_type,
                               guint flags);

void        g_value_set_enum(GValue *v, gint x);
gint        g_value_get_enum(const GValue *v);
void        g_value_set_uint(GValue *v, guint x);
guint       g_value_get_uint(const GValue *v);
void        g_value_set_uint64(GValue *v, guint64 x);
guint64     g_value_get_uint64(const GValue *v);
void        g_value_set_int(GValue *v, gint x);
gint        g_value_get_int(const GValue *v);
void        g_value_set_boolean(GValue *v, gboolean x);
gboolean    g_value_get_boolean(const GValue *v);
void        g_value_set_string(GValue *v, const gchar *x);
const gchar *g_value_get_string(const GValue *v);
gchar *     g_value_dup_string(const GValue *v);
void        g_value_set_object(GValue *v, gpointer x);
gpointer    g_value_get_object(const GValue *v);
gpointer    g_value_get_boxed(const GValue *v);

gulong g_signal_connect_data(gpointer obj, const gchar *sig, gpointer cb,
                             gpointer data, gpointer notify, gint flags);
void   g_signal_handler_disconnect(gpointer obj, gulong id);
void   g_signal_emit_by_name(gpointer obj, const gchar *sig, ...);

#endif /* STUB_GLIB_H */

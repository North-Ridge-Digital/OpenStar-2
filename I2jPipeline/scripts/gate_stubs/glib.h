/* GATE SCAFFOLD ONLY - NOT part of the reconstructed source.
 * Minimal GLib stand-in so that `gcc -fsyntax-only` can check the light
 * group-2 CUs that only use these few GLib entry points.  It intentionally
 * does NOT attempt to model real GLib types (the real include set is
 * documented in the group-2 report); typedefs follow the DWARF external-type
 * dump (include_raw/types_external.h). */
#ifndef G2_GATE_GLIB_H
#define G2_GATE_GLIB_H

#include <stddef.h>
#include <stdarg.h>

typedef char gchar;
typedef unsigned char guchar, guint8, gboolean8;
typedef int gint, gboolean;
typedef unsigned int guint, guint32, gsize, GQuark;
typedef short gint16; typedef unsigned short guint16;
typedef long long gint64; typedef unsigned long long guint64;
typedef signed char gint8; typedef float gfloat; typedef double gdouble;
typedef void *gpointer; typedef const void *gconstpointer;
typedef gsize GType;

typedef struct _GMutex GMutex;
typedef struct _GSList { void *data; struct _GSList *next; } GSList;
typedef struct _GList { void *data; struct _GList *next, *prev; } GList;
typedef struct _GQueue { GList *head, *tail; guint length; } GQueue;
typedef struct _GValue { int dummy; } GValue;
typedef struct _GParamSpec { int dummy; } GParamSpec;
typedef struct _GObject { int dummy; } GObject;
typedef struct _GObjectClass { int dummy; } GObjectClass;
typedef struct _GTypeClass { GType g_type; } GTypeClass;
typedef struct _GTypeInstance { GTypeClass *g_class; } GTypeInstance;
typedef struct _GEnumValue { int dummy; } GEnumValue;
typedef struct _GArray GArray;
typedef struct _GstPlugin GstPlugin;

void g_print(const gchar *fmt, ...);
void g_printerr(const gchar *fmt, ...);
void g_free(gpointer p);
gpointer g_malloc(gsize n);
gpointer g_malloc0(gsize n);
gpointer g_malloc0_n(gsize n, gsize m);
gchar *g_strdup(const gchar *s);
gchar *g_strdup_printf(const gchar *fmt, ...);
gchar *g_strrstr(const gchar *hay, const gchar *needle);
gboolean g_str_has_prefix(const gchar *s, const gchar *p);
gint g_strcmp0(const gchar *a, const gchar *b);
gboolean g_pattern_match_simple(const gchar *pattern, const gchar *s);
void g_return_if_fail_warning(const char *d, const char *f, const char *c);
void g_log(const char *d, int lvl, const char *fmt, ...);
int g_assertion_message_expr(const char *d, const char *f, int l, const char *fn, const char *expr);
gpointer g_type_class_peek_parent(gpointer klass);
gpointer g_type_check_instance_cast(gpointer inst, GType t);
gpointer g_type_check_class_cast(gpointer klass, GType t);
gboolean g_type_check_instance_is_a(gpointer inst, GType t);
const char *g_type_name(GType t);
void g_type_class_ref(GType t);
void g_type_add_interface_static(GType t, GType itf, gpointer info);
GType g_type_register_static_simple(GType parent, const gchar *name, guint class_size,
                                    gpointer class_init, guint instance_size,
                                    gpointer instance_init, gpointer flags);
const gchar *g_intern_static_string(const gchar *s);
gpointer g_object_new(GType t, const gchar *first, ...);
void g_object_ref(gpointer o);
void g_object_unref(gpointer o);
void g_object_set(gpointer o, const gchar *first, ...);
void g_object_get(gpointer o, const gchar *first, ...);
void g_object_class_install_property(gpointer klass, guint id, gpointer pspec);
void g_value_set_int(GValue *v, gint x);
void g_value_set_uint(GValue *v, guint x);
void g_value_set_boolean(GValue *v, gboolean x);
void g_value_set_enum(GValue *v, gint x);
void g_value_set_double(GValue *v, gdouble x);
void g_value_set_string(GValue *v, const gchar *s);
void g_value_set_object(GValue *v, gpointer o);
gint g_value_get_int(GValue *v);
guint g_value_get_uint(GValue *v);
gboolean g_value_get_boolean(GValue *v);
gint g_value_get_enum(GValue *v);
gdouble g_value_get_double(GValue *v);
const gchar *g_value_get_string(GValue *v);
gpointer g_value_get_object(GValue *v);
void g_value_init(GValue *v, GType t);
void g_value_unset(GValue *v);
void g_value_reset(GValue *v);
gpointer g_param_spec_boolean(const gchar *, const gchar *, const gchar *, gboolean, guint);
gpointer g_param_spec_int(const gchar *, const gchar *, const gchar *, gint, gint, gint, guint);
gpointer g_param_spec_uint(const gchar *, const gchar *, const gchar *, guint, guint, guint, guint);
gpointer g_param_spec_double(const gchar *, const gchar *, const gchar *, gdouble, gdouble, gdouble, guint);
gpointer g_param_spec_string(const gchar *, const gchar *, const gchar *, const gchar *, guint);
gpointer g_param_spec_enum(const gchar *, const gchar *, const gchar *, GType, gint, guint);
GType g_enum_register_static(const gchar *name, const gpointer values);
GMutex *g_mutex_new(void);
void g_mutex_init(GMutex *m);
void g_mutex_clear(GMutex *m);
void g_mutex_lock(GMutex *m);
void g_mutex_unlock(GMutex *m);
int g_once_init_enter(volatile void *loc);
void g_once_init_leave(volatile void *loc, gsize v);
gpointer g_atomic_pointer_get(const void *loc);
GSList *g_slist_append(GSList *l, gpointer d);
GSList *g_slist_prepend(GSList *l, gpointer d);
GSList *g_slist_delete_link(GSList *l, GSList *link);
GSList *g_slist_nth_data(GSList *l, guint n);
GSList *g_slist_sort(GSList *l, int (*cmp)(const void *, const void *));
void g_slist_free(GSList *l);
GList *g_list_append(GList *l, gpointer d);
GList *g_list_prepend(GList *l, gpointer d);
void g_list_free(GList *l);
void g_list_foreach(GList *l, void (*f)(void *, void *), void *u);
GQueue *g_queue_new(void);
void g_queue_push_tail(GQueue *q, gpointer d);
void g_queue_insert_before(GQueue *q, gpointer sibling, gpointer d);
void g_queue_remove(GQueue *q, gpointer d);
void *g_slice_alloc0(); /* raw call sites pass no args (GLib macro) */
void g_slice_free1(gsize n, gpointer p);
GArray *g_array_sized_new();
GArray *g_array_append_vals();
void g_array_free();
gint sscanf(const char *, const char *, ...); /* stdio provides; kept harmless */
int strcmp(const char *, const char *);

#define G_MAXINT  2147483647
#define G_MAXUINT 4294967295u
#define G_MININT  (-2147483647 - 1)
#define G_MAXDOUBLE 1.7976931348623157e308

#endif /* G2_GATE_GLIB_H */

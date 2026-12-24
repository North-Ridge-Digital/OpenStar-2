/* Minimal glib.h for tests/native: only the scalar typedefs the pure
 * functions under test use.  Not GLib. */
#ifndef TESTS_NATIVE_GLIB_SHIM_H
#define TESTS_NATIVE_GLIB_SHIM_H
typedef unsigned char guint8;
typedef unsigned short guint16;
typedef unsigned int guint32;
typedef unsigned int guint;
typedef int gint;
typedef int gboolean;
typedef long long gint64;
typedef unsigned long long guint64;
typedef void *gpointer;
#endif

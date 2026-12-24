# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcGstUtil.c  (GROUP 3)

FILE = "TwcGstUtil.c"
CU = "../I2jGstLib/TwcGstUtil.c"

SRC_HEADER = r"""/* ===========================================================================
 * TwcGstUtil.c -- GStreamer helper kit (arg expansion, property DSL, dumps)
 *
 * Purpose in the pipeline
 * -----------------------
 * Shared utilities used all over I2jGstLib and the I2J pipeline front end:
 *   1. Command-line "--include=<file>" expansion with if/else/endif
 *      conditionals and nested includes (TwcGstUtil_ExpandArgs*), so a single
 *      launcher .bat can drive many appliance configurations.
 *   2. A tiny property-file DSL interpreter (TwcGstUtilPropFileReader_*) that
 *      reads props.cfg-style files -- verbs: if/else/endif, "element <name,
 *      name..>", "prop <name> <value>" (set via TwcGstUtil_SetProperty),
 *      "include <file>" -- with ${var} substitutions (AddSubstitution).
 *   3. Debug console dumps: TwcGstUtil_DumpQueues (per-queue fill levels) and
 *      TwcGstUtil_DumpElements (element states).
 *   4. String<->GValue property get/set via gst_value_serialize/deserialize.
 *
 * Key data structures
 * -------------------
 * - TwcGstUtilPropFileReader (../I2jGstLib/TwcGstUtil.h:27, size 8): the
 *   GData substitution list + the target GstBin for "element" lookups.
 * - The DSL state is line-scoped: ifState[20] nesting stack + a "trues" count
 *   of active-true levels (both in ExpandArgsInclude and ProcessFile).
 *
 * GStreamer hooks: none registered here; operates generically on GstBin /
 * GstElement / GParamSpec ("GstQueue"/"TwcQueue" named in the dumps).
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcGstUtil.c   Funcs: 10 @ 0x0043e5e0 .. 0x0043f552
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcGstUtil.h"',
    "#include <emmintrin.h>",
    "#include <stdio.h>",
    "#include <string.h>",
    "#include <stdlib.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
]

SRC_PRELUDE = r"""/* glib internal ASCII class table -- the (*(_BYTE *)(_g_ascii_table + 2*c + 1)
 * & 1) tests below are g_ascii_isspace() macro expansions (INFERRED from
 * glib's gstrfuncs.h). */
extern const guint16 *const _g_ascii_table;"""

H_INTRO = r"""/* ===========================================================================
 * TwcGstUtil.h -- reconstructed interface of ../I2jGstLib/TwcGstUtil.c
 *
 * GStreamer utility kit: --include arg expansion (with if/else/endif), the
 * props.cfg property-file DSL (TwcGstUtilPropFileReader), property get/set by
 * serialized value and queue/element debug dumps.  Types reconstructed from
 * .debug_info (original header ../I2jGstLib/TwcGstUtil.h not recovered).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <gst/gst.h>",
]

SUMMARIES = {
    "TwcGstUtil_ExpandArgsInclude":
        "Recursively expand a launcher args include file into the args GList: "
        "one arg per line ('--arg'), '--include=/--includeifx=' nested includes "
        "(ifx = optional), double-quoted args with tab normalization, and "
        "if <n>/else/endif line conditionals (20 levels).",
    "TwcGstUtil_DumpQueues":
        "Recursively dump 'current-level-*' of every GstQueue/TwcQueue in the "
        "bin tree whose name matches the wild substring; prints a per-level "
        "subtotal and returns the total bytes queued.",
    "TwcGstUtil_DumpElements":
        "Recursively dump every element of the bin tree (name, GType name and "
        "target/current/next/pending states), recursing into nested GstBins.",
    "TwcGstUtil_SetProperty":
        "Set one element property from its serialized string form "
        "(gst_value_deserialize + g_object_set_property); 0 on success, -1 on "
        "unknown property or bad value.",
    "TwcGstUtil_GetProperty":
        "Return the serialized string form of one element property "
        "(gst_value_serialize), or the string 'Not found'.",
    "TwcGstUtil_ExpandArgs":
        "If the last argv entry is '--include=<file>', rebuild argv/argc by "
        "splicing the expanded include list in place of it (the originals are "
        "kept; only the pointer array is reallocated).",
    "TwcGstUtilPropFileReader_Init":
        "Init the props-file reader: empty substitution datalist + target bin.",
    "TwcGstUtilPropFileReader_AddSubstitution":
        "Register a ${var} -> value substitution (GQuark-keyed GData list).",
    "TwcGstUtilPropFileReader_UnrefElems":
        "Unref the first n elements of a collected element array.",
    "TwcGstUtilPropFileReader_ProcessFile":
        "Interpret one props file: line verbs if/else/endif (with ${} "
        "substitution in the 'if' value), 'element a,b,c' (resolve by name in "
        "self->bin), 'prop <name> <value>' on the current element set, "
        "'include <file>' (recursive), with # comment stripping and "
        "if/else/endif nesting.",
}

EDITS = [
    # ---- SetProperty: name the GParamSpec and its slots ----
    ("""  int property; // edi
  TwcBarAvBin *v4; // esi
  int v5; // edi
  GValue v; // [esp+18h] [ebp-34h] BYREF

  memset(&v, 0, sizeof(v));
  property = g_object_class_find_property(element->object.object.g_type_instance.g_class, prop_name);
  if ( property != 0 )
  {
    v4 = (TwcBarAvBin *)g_object_ref(element);
    if ( v4 == nullptr )
    {
LABEL_5:
      v5 = 0;
      goto out;
    }
    g_value_init(&v, *(_DWORD *)(property + 12));
    if ( gst_value_deserialize(&v, value_str) != 0 )
    {
      g_object_set_property(v4, *(_DWORD *)(property + 4), &v);
      goto LABEL_5;
    }""",
     """  GParamSpec *pspec;   /* was 'property'; GParamSpec: name at +4, value_type at +12 */
  TwcBarAvBin *v4;
  int v5;
  GValue v;

  memset(&v, 0, sizeof(v));
  pspec = g_object_class_find_property(element->object.object.g_type_instance.g_class, prop_name);
  if ( pspec != nullptr )
  {
    v4 = (TwcBarAvBin *)g_object_ref(element);
    if ( v4 == nullptr )
    {
LABEL_5:
      v5 = 0;
      goto out;
    }
    g_value_init(&v, *(_DWORD *)((char *)pspec + 12));   /* pspec->value_type */
    if ( gst_value_deserialize(&v, value_str) != 0 )
    {
      g_object_set_property(v4, *(const gchar **)((char *)pspec + 4), &v);   /* pspec->name */
      goto LABEL_5;
    }"""),
    # ---- GetProperty: same GParamSpec naming ----
    ("""  int property; // eax
  gchar *v3; // esi
  GValue v; // [esp+18h] [ebp-34h] BYREF

  memset(&v, 0, sizeof(v));
  property = g_object_class_find_property(element->object.object.g_type_instance.g_class, prop_name);
  if ( property != 0 )
  {
    g_value_init(&v, *(_DWORD *)(property + 12));""",
     """  GParamSpec *pspec;   /* was 'property'; GParamSpec: value_type at +12 */
  gchar *v3;
  GValue v;

  memset(&v, 0, sizeof(v));
  pspec = g_object_class_find_property(element->object.object.g_type_instance.g_class, prop_name);
  if ( pspec != nullptr )
  {
    g_value_init(&v, *(_DWORD *)((char *)pspec + 12));   /* pspec->value_type */"""),

    # ---- DumpQueues: note the truncated g_object_get vararg list ----
    ("""          g_object_get(v9, "current-level-buffers", lvl_bufs, "current-level-bytes");""",
     """          /* Hex-Rays artifact (marked): vararg list truncated -- the
           * out-pointers for current-level-bytes/current-level-time and the
           * trailing NULL are missing from the export (lvl_time is printed
           * below).  Kept verbatim. */
          g_object_get(v9, "current-level-buffers", lvl_bufs, "current-level-bytes");"""),

    # ---- PropFileReader_Init: g_datalist_init takes one argument ----
    ("""  self->subs_list = nullptr;
  self->bin = bin;
  g_datalist_init((TwcGstUtilPropFileReader *)&self->subs_list, bin);""",
     """  self->subs_list = nullptr;
  self->bin = bin;
  g_datalist_init(&self->subs_list);   /* (phantom 2nd arg dropped; see note) */"""),

    # ---- ProcessFile tokenizer: identify the g_ascii_isspace expansions ----
    ("""        v5 = (unsigned __int8)*verb;
        if ( (_BYTE)v5 != 0 )
        {
          v6 = _g_ascii_table;
          v7 = (*(_BYTE *)(_g_ascii_table + 2 * v5 + 1) & 1) == 0;""",
     """        /* _g_ascii_table lookups below are g_ascii_isspace() macro
         * expansions (INFERRED from glib); the i-indexed variants track the
         * same table across the verb/arg split. */
        v5 = (unsigned __int8)*verb;
        if ( (_BYTE)v5 != 0 )
        {
          v6 = _g_ascii_table;
          v7 = (*(_BYTE *)(_g_ascii_table + 2 * v5 + 1) & 1) == 0;   /* !g_ascii_isspace(v5) */"""),

    # ---- ExpandArgs: label the vectorized copy ----
    ("""  v7 = v3;
  v13 = 4 * (v3 >> 2);""",
     """  v7 = v3;
  v13 = 4 * (v3 >> 2);   /* SSE2 16-byte copies of the argv pointer array below */"""),
]

/* ===========================================================================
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
 * ===========================================================================*/

#include "TwcGstUtil.h"
#include <emmintrin.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <glib.h>
#include <gst/gst.h>


/* TwcGstUtil_ExpandArgsInclude @ 0x43e5e0   [0x0043e5e0 .. 0x0043e92e]
 *   orig ../I2jGstLib/TwcGstUtil.c:343   DWARF .debug_info+0xe3027
 *   Recursively expand a launcher args include file into the args GList: one
 *     arg per line ('--arg'), '--include=/--includeifx=' nested includes (ifx
 *     = optional), double-quoted args with tab normalization, and if
 *     <n>/else/endif line conditionals (20 levels).
 *   ABI (asm): register args TwcGstUtil_ExpandArgsInclude in %eax, args in %eax, inc in %edx, ifx in %ecx
 */
GList *TwcGstUtil_ExpandArgsInclude(GList *args, char *inc, gboolean ifx)
{
  char v5;
  char *v6;
  char *v7;
  char v8;
  char *v9;
  int v10;
  BOOL v11;
  char *v12;
  gboolean v13;
  char v14;
  int v15;
  char *i;
  BOOL v17;
  FILE *file;
  int ifLevel;
  int trues;
  gboolean ifState[20];
  char Buffer[284];

  ifState[0] = 1;
  file = fopen(inc, "r");
  if ( file != NULL )
  {
    trues = 0;
    ifLevel = 0;
    while ( 1 )
    {
      while ( 1 )
      {
        while ( 1 )
        {
LABEL_3:
          if ( fgets(Buffer, 256, file) == NULL )
          {
LABEL_56:
            fclose(file);
            if ( ifLevel == 0 )
              return args;
            g_printerr("if without endif\n");
            return args;
          }
          v5 = Buffer[0];
          v6 = Buffer;
          if ( Buffer[0] != 0 )
          {
            while ( v5 == 32 || v5 == 9 )
            {
              v5 = *++v6;
              if ( *v6 == 0 )
                goto LABEL_3;
            }
            if ( v5 != 35 && v5 != 10 )
              break;
          }
        }
        v7 = v6;
        if ( v5 == 45 && v6[1] == 45 )
        {
          v14 = *v6;
          v15 = 0;
          if ( *v6 != 0 )
          {
            while ( 1 )
            {
              if ( v14 == 13 || v14 == 10 )
                goto LABEL_40;
              if ( v15 != 0 )
                break;
              switch ( v14 )
              {
                case 32:
                  goto LABEL_40;
                case 34:
                  goto LABEL_52;
                case 9:
                  *v7 = 32;
                  goto LABEL_40;
                default:
                  break;
              }
LABEL_39:
              v14 = *++v7;
              if ( v14 == 0 )
                goto LABEL_40;
            }
            if ( v14 != 34 )
            {
              while ( v14 == 9 )
              {
                *v7 = 32;
                v14 = 32;
              }
              goto LABEL_39;
            }
LABEL_52:
            v15 ^= 1u;
            goto LABEL_39;
          }
LABEL_40:
          v10 = g_malloc(v7 - v6 + 1);
          for ( i = (char *)v10; v6 != v7; ++v6 )
          {
            if ( *v6 != 34 )
              *i++ = *v6;
          }
          *i = 0;
        }
        else
        {
          while ( 1 )
          {
            v8 = *v6;
            if ( *v6 == 0 || v8 == 13 || v8 == 10 )
              break;
            ++v6;
          }
          *v6 = 0;
          v9 = v6 - 1;
          if ( v6 - 1 > v7 && *(v6 - 1) == 32 )
          {
            do
              --v9;
            while ( v9 != v7 && *v9 == 32 );
          }
          v9[1] = 0;
          v10 = g_malloc(v9 - v7 + 2);
          strcpy((char *)v10, v7);
        }
        if ( v10 == 0 )
          goto LABEL_56;
        if ( *(guint8 *)v10 != 45 )
          break;
        if ( ifLevel > trues )
          goto LABEL_27;
        if ( g_str_has_prefix(v10, "--include=") != 0 )
        {
          v12 = (char *)(v10 + 10);
          v13 = 0;
LABEL_31:
          args = TwcGstUtil_ExpandArgsInclude(args, v12, v13);
          goto LABEL_27;
        }
        if ( g_str_has_prefix(v10, "--includeifx=") != 0 )
        {
          v12 = (char *)(v10 + 13);
          v13 = 1;
          goto LABEL_31;
        }
        args = (GList *)g_list_append(args, v10);
      }
      if ( g_str_has_prefix(v10, "if ") != 0 )
      {
        ++ifLevel;
        v11 = atoi((const char *)(v10 + 3)) != 0;
        ifState[ifLevel] = v11;
        trues -= (v11 == 0) - 1;
        goto LABEL_27;
      }
      if ( g_str_has_prefix(v10, "else") != 0 )
        break;
      if ( g_str_has_prefix(v10, "endif") != 0 )
      {
        trues = (ifState[ifLevel] == 0) + trues - 1;
        if ( ifLevel != 0 )
        {
          --ifLevel;
          goto LABEL_27;
        }
        g_printerr("Too many endifs\n");
      }
      else
      {
        if ( trues == ifLevel )
        {
          g_printerr("Unrecoginzed %s in --include file\n", (const char *)v10);
          ifLevel = trues;
        }
LABEL_27:
        g_free((TwcGstThreadInfo *)v10);
      }
    }
    v17 = ifState[ifLevel] == 0;
    ifState[ifLevel] = v17;
    if ( v17 != 0 )
      ++trues;
    else
      --trues;
    goto LABEL_27;
  }
  if ( ifx == 0 )
    printf("Can't open args include file: %s\n", inc);
  return args;
}

/* TwcGstUtil_DumpQueues @ 0x43e930   [0x0043e930 .. 0x0043ebc7]
 *   orig ../I2jGstLib/TwcGstUtil.c:14   DWARF .debug_info+0xe33b5
 *   Recursively dump 'current-level-*' of every GstQueue/TwcQueue in the bin
 *     tree whose name matches the wild substring; prints a per-level subtotal
 *     and returns the total bytes queued.
 */
int __cdecl TwcGstUtil_DumpQueues(GstBin *bin, const char *wild, int nest)
{
  int v3;
  int v4;
  int v5;
  const char *v6;
  const char *v8;
  GstBin *v9;
  int v10;
  char *name;
  GstBin *object;
  GstBin *v13;
  guint lvl_bufs[4];
  guint lvl_bytes;
  guint64 lvl_time;
  GValue value;

  memset(&value, 0, sizeof(value));
  if ( bin == NULL )
    return 0;
  name = bin->element.object.name;
  if ( nest != 0 )
    g_print("  %s:\n", name);
  else
    g_print("%s:\n", name);
  v3 = gst_bin_iterate_sorted(bin);
  v4 = 0;
  while ( 1 )
  {
    while ( 1 )
    {
      v5 = gst_iterator_next(v3, &value);
      if ( v5 != 1 )
        break;
      object = (GstBin *)g_value_get_object(&value);
      v8 = (const char *)g_type_name(object->element.object.object.g_type_instance.g_class->g_type);
      v9 = object;
      if ( strcmp(v8, "GstQueue") == 0 || strcmp(v8, "TwcQueue") == 0 )
      {
        if ( wild == NULL
          || *wild == 0
          || (v10 = g_strrstr(object->element.object.name, wild), v9 = object, v10 != 0) )
        {
          v13 = v9;
          /* 43eacf..43eb0e */
          g_object_get(v9, "current-level-buffers", lvl_bufs, "current-level-bytes", &lvl_bytes,
                       "current-level-time", &lvl_time, NULL);
          g_print(
            "%30s Levels %5.3f %3d %d\n",
            v13->element.object.name,
            (double)lvl_time / 1000000000.0,
            lvl_bufs[0],
            lvl_bytes);
          v4 += lvl_bytes;
        }
      }
      else if ( strcmp(v8, "GstBin") == 0 )
      {
        v4 += TwcGstUtil_DumpQueues(object, wild, nest + 1);
      }
      g_value_unset(&value);
    }
    if ( v5 == 0 )
      break;
    if ( v5 == 2 )
    {
      gst_iterator_resync(v3);
    }
    else if ( v5 == 3 )
    {
      g_print("error in iterating elements\n");
      break;
    }
  }
  gst_iterator_free(v3);
  v6 = "Total";
  if ( nest != 0 )
    v6 = "  Subtotal";
  g_print("%s bytes %d (%5.3f MB)\n", v6, v4, 0.00000095367432 * (double)v4);
  return v4;
}

/* TwcGstUtil_DumpElements @ 0x43ebc8   [0x0043ebc8 .. 0x0043ed49]
 *   orig ../I2jGstLib/TwcGstUtil.c:98   DWARF .debug_info+0xe34b4
 *   Recursively dump every element of the bin tree (name, GType name and
 *     target/current/next/pending states), recursing into nested GstBins.
 */
void __cdecl TwcGstUtil_DumpElements(GstBin *bin, const char *wild, int nest, int opts)
{
  int v4;
  int v5;
  GstBin *object;
  const char *v7;
  GValue value;

  memset(&value, 0, sizeof(value));
  g_print("%d: %s:\n", nest, bin->element.object.name);
  v4 = gst_bin_iterate_sorted(bin);
  while ( 1 )
  {
    while ( 1 )
    {
      v5 = gst_iterator_next(v4, &value);
      if ( v5 != 1 )
        break;
      object = (GstBin *)g_value_get_object(&value);
      v7 = (const char *)g_type_name(object->element.object.object.g_type_instance.g_class->g_type);
      if ( wild == NULL || *wild == 0 || g_strrstr(object->element.object.name, wild) != 0 )
        g_print(
          "%30s %-20s states (TCNP)=%d/%d/%d/%d\n",
          object->element.object.name,
          v7,
          object->element.target_state,
          object->element.current_state,
          object->element.next_state,
          object->element.pending_state);
      if ( strcmp(v7, "GstBin") == 0 )
      {
        TwcGstUtil_DumpElements(object, wild, nest + 1, opts);
        g_print("%d: %s:\n", nest, bin->element.object.name);
      }
      g_value_unset(&value);
    }
    if ( v5 == 0 )
      break;
    if ( v5 == 2 )
    {
      gst_iterator_resync(v4);
    }
    else if ( v5 == 3 )
    {
      g_print("error in iterating elements\n");
      break;
    }
  }
  gst_iterator_free(v4);
}

/* TwcGstUtil_SetProperty @ 0x43ed4c   [0x0043ed4c .. 0x0043ee30]
 *   orig ../I2jGstLib/TwcGstUtil.c:157   DWARF .debug_info+0xe36bd
 *   Set one element property from its serialized string form
 *     (gst_value_deserialize + g_object_set_property); 0 on success, -1 on
 *     unknown property or bad value.
 */
int __cdecl TwcGstUtil_SetProperty(GstElement *element, const gchar *prop_name, const gchar *value_str)
{
  GParamSpec *pspec;   /* was 'property'; GParamSpec: name at +4, value_type at +12 */
  TwcBarAvBin *v4;
  int v5;
  GValue v;

  memset(&v, 0, sizeof(v));
  pspec = g_object_class_find_property(element->object.object.g_type_instance.g_class, prop_name);
  if ( pspec != NULL )
  {
    v4 = (TwcBarAvBin *)g_object_ref(element);
    if ( v4 == NULL )
    {
LABEL_5:
      v5 = 0;
      goto out;
    }
    g_value_init(&v, *(guint32 *)((char *)pspec + 12));   /* pspec->value_type */
    if ( gst_value_deserialize(&v, value_str) != 0 )
    {
      g_object_set_property(v4, *(const gchar **)((char *)pspec + 4), &v);   /* pspec->name */
      goto LABEL_5;
    }
    g_print("SetProperty: name=%s, bad value=%s\n", prop_name, value_str);
    v5 = -1;
  }
  else
  {
    g_print("Property %s not found\n", prop_name);
    v5 = -1;
    v4 = NULL;
  }
out:
  if ( g_type_check_value(&v) != 0 )
    g_value_unset(&v);
  if ( v4 != NULL )
    g_object_unref(v4);
  return v5;
}

/* TwcGstUtil_GetProperty @ 0x43ee30   [0x0043ee30 .. 0x0043eedc]
 *   orig ../I2jGstLib/TwcGstUtil.c:203   DWARF .debug_info+0xe3870
 *   Return the serialized string form of one element property
 *     (gst_value_serialize), or the string 'Not found'.
 */
gchar *__cdecl TwcGstUtil_GetProperty(GstElement *element, const gchar *prop_name)
{
  GParamSpec *pspec;   /* was 'property'; GParamSpec: value_type at +12 */
  gchar *v3;
  GValue v;

  memset(&v, 0, sizeof(v));
  pspec = g_object_class_find_property(element->object.object.g_type_instance.g_class, prop_name);
  if ( pspec != NULL )
  {
    g_value_init(&v, *(guint32 *)((char *)pspec + 12));   /* pspec->value_type */
    g_object_get_property(element, prop_name, &v);
    v3 = (gchar *)gst_value_serialize(&v);
    if ( g_type_check_value(&v) != 0 )
      g_value_unset(&v);
    return v3;
  }
  else
  {
    g_print("Property %s not found\n", prop_name);
    return (gchar *)g_strdup("Not found");
  }
}

/* TwcGstUtil_ExpandArgs @ 0x43eedc   [0x0043eedc .. 0x0043efed]
 *   orig ../I2jGstLib/TwcGstUtil.c:441   DWARF .debug_info+0xe39ca
 *   If the last argv entry is '--include=<file>', rebuild argv/argc by
 *     splicing the expanded include list in place of it (the originals are
 *     kept; only the pointer array is reallocated).
 */
void __cdecl TwcGstUtil_ExpandArgs(int *argc_, char ***argv_)
{
  char **v2;
  unsigned int v3;
  char **v4;
  int v5;
  char **v6;
  unsigned int v7;
  int v8;
  unsigned int v9;
  int v10;
  GList *v11;
  GList *cur;
  int v13;

  v2 = *argv_;
  if ( *argc_ <= 1 )
    return;
  v3 = *argc_ - 1;
  v4 = &v2[v3];
  if ( g_str_has_prefix(*v4, "--include=") == 0 )
    return;
  cur = TwcGstUtil_ExpandArgsInclude(NULL, *v4 + 10, 0);
  v5 = v3 + g_list_length(cur);
  v6 = (char **)g_malloc(4 * v5);
  v7 = v3;
  v13 = 4 * (v3 >> 2);   /* SSE2 16-byte copies of the argv pointer array below */
  if ( v3 > 0xB && (v6 >= v2 + 4 || v2 >= v6 + 4) && v13 != 0 )
  {
    v8 = 0;
    v9 = 0;
    do
    {
      *(__m128i *)&v6[v8] = _mm_loadu_si128((const __m128i *)&v2[v8]);
      ++v9;
      v8 += 4;
    }
    while ( v9 < v3 >> 2 );
    v7 = v3;
    v10 = 4 * (v3 >> 2);
    if ( v3 == v13 )
      goto LABEL_10;
  }
  else
  {
    v10 = 0;
  }
  do
  {
    v6[v10] = v2[v10];
    ++v10;
  }
  while ( (int)v3 > v10 );
LABEL_10:
  v11 = cur;
  if ( v5 > (int)v3 )
  {
    do
    {
      v6[v7] = (char *)v11->data;
      v11 = v11->next;
      ++v7;
    }
    while ( v5 != v7 );
    v11 = cur;
  }
  g_list_free(v11);
  *argc_ = v5;
  *argv_ = v6;
}

/* TwcGstUtilPropFileReader_Init @ 0x43eff0   [0x0043eff0 .. 0x0043f00d]
 *   orig ../I2jGstLib/TwcGstUtil.c:483   DWARF .debug_info+0xe3b1d
 *   Init the props-file reader: empty substitution datalist + target bin.
 */
void __cdecl TwcGstUtilPropFileReader_Init(TwcGstUtilPropFileReader *self, GstBin *bin)
{
  self->subs_list = NULL;
  self->bin = bin;
  g_datalist_init(&self->subs_list);   /* (phantom 2nd arg dropped; see note) */
}

/* TwcGstUtilPropFileReader_AddSubstitution @ 0x43f010   [0x0043f010 .. 0x0043f052]
 *   orig ../I2jGstLib/TwcGstUtil.c:494   DWARF .debug_info+0xe3b86
 *   Register a ${var} -> value substitution (GQuark-keyed GData list).
 */
void __cdecl TwcGstUtilPropFileReader_AddSubstitution(
        TwcGstUtilPropFileReader *self,
        const char *var,
        const char *value)
{
  int v3;
  int v4;

  v3 = g_strdup(value);
  v4 = g_quark_from_string(var);
  g_datalist_id_set_data_full(&self->subs_list, v4, v3, 0);
}

/* TwcGstUtilPropFileReader_UnrefElems @ 0x43f054   [0x0043f054 .. 0x0043f07f]
 *   orig ../I2jGstLib/TwcGstUtil.c:514   DWARF .debug_info+0xe3ca4
 *   Unref the first n elements of a collected element array.
 */
void __cdecl TwcGstUtilPropFileReader_UnrefElems(TwcGstUtilPropFileReader *self, GstElement **es_0, int n)
{
  int v3;

  v3 = 0;
  if ( n > 0 )
  {
    do
      g_object_unref((TwcBarAvBin *)es_0[v3++]);
    while ( v3 != n );
  }
}

/* TwcGstUtilPropFileReader_ProcessFile @ 0x43f080   [0x0043f080 .. 0x0043f552]
 *   orig ../I2jGstLib/TwcGstUtil.c:527   DWARF .debug_info+0xe3ce5
 *   Interpret one props file: line verbs if/else/endif (with ${}
 *     substitution in the 'if' value), 'element a,b,c' (resolve by name in
 *     self->bin), 'prop <name> <value>' on the current element set, 'include
 *     <file>' (recursive), with # comment stripping and if/else/endif nesting.
 */
int __cdecl TwcGstUtilPropFileReader_ProcessFile(TwcGstUtilPropFileReader *self, const gchar *propsFile)
{
  char v2;
  char *v3;
  int v4;
  int v5;
  int v6;
  gboolean v7;   /* Hex-Rays bool */
  char *v8;
  int v9;
  const char *v10;
  guint8 v11;
  int i;
  gboolean v13;
  int n;
  int data;
  BOOL v17;
  char *v18;     /* written through (*v18 = 0) at the prop-verb split */
  int v19;
  const gchar *k;
  int v21;
  int m;
  int j;
  guint32 *v24;
  guint32 *v25;
  int v26;
  guint32 *v27;
  int v28;
  GstElement *v29;
  char *verb;
  FILE *f;
  int ifLevel;
  int trues;
  int num_es;
  GstElement *es_0[16];
  gboolean ifState[20];
  char l[284];

  if ( propsFile != NULL )
  {
    f = fopen(propsFile, "r");
    if ( f != NULL )
    {
      g_print("Processing props file %s\n", propsFile);
      ifState[0] = 1;
      trues = 0;
      ifLevel = 0;
      num_es = 0;
      while ( fgets(l, 256, f) != NULL )
      {
        v2 = l[0];
        if ( l[0] != 0 )
        {
          v3 = l;
          if ( l[0] != 35 )
          {
            do
            {
              if ( v2 == 9 )
              {
                *v3++ = 32;
                v2 = *v3;
                if ( *v3 == 0 )
                  goto LABEL_12;
              }
              else
              {
                v2 = *++v3;
                if ( *v3 == 0 )
                  goto LABEL_12;
              }
            }
            while ( v2 != 35 );
          }
          *v3 = 0;
        }
LABEL_12:
        v4 = g_strchug(l);
        verb = (char *)g_strchomp(v4);
        /* Hex-Rays showed g_ascii_isspace() expanded on the g_ascii_table
         * import (bit 8 of the class word = G_ASCII_SPACE); written back as
         * the macro.  Split "verb rest": verb ends at the first space, rest
         * starts at the next non-space. */
        v8 = verb;
        while ( *v8 != 0 && !g_ascii_isspace(*v8) )
          ++v8;
        *v8 = 0;
        v10 = v8 + 1;
        v11 = *v10;
        while ( g_ascii_isspace(v11) )
          v11 = *++v10;
        if ( *verb != 0 )
        {
          if ( strcmp(verb, "if") == 0 )
          {
            data = g_datalist_get_data(&self->subs_list, v10);
            if ( data != 0 )
              v10 = (const char *)data;
            ++ifLevel;
            v17 = atoi(v10) != 0;
            ifState[ifLevel] = v17;
            trues -= (v17 == 0) - 1;
          }
          else if ( strcmp(verb, "else") == 0 )
          {
            v13 = ifState[ifLevel];
            ifState[ifLevel] = v13 == 0;
            if ( v13 != 0 )
              --trues;
            else
              ++trues;
          }
          else if ( strcmp(verb, "endif") == 0 )
          {
            trues = (ifState[ifLevel] == 0) + trues - 1;
            if ( ifLevel != 0 )
              --ifLevel;
            else
              g_printerr("Too many endifs\n");
          }
          else if ( ifLevel <= trues )
          {
            if ( strcmp(verb, "element") == 0 )
            {
              if ( num_es > 0 )
              {
                for ( j = 0; j != num_es; ++j )
                  g_object_unref((TwcBarAvBin *)es_0[j]);
              }
              v24 = (guint32 *)g_strsplit_set(v10, " ,:", -1);
              v25 = v24;
              if ( v24 != NULL )
              {
                v26 = *v24;
                if ( *v24 != 0 )
                {
                  v27 = v24 + 1;
                  v28 = 0;
                  do
                  {
                    v29 = (GstElement *)gst_bin_get_by_name(self->bin, v26);
                    if ( v29 != NULL )
                      es_0[v28++] = v29;
                    v26 = *v27++;
                  }
                  while ( v26 != 0 );
                  num_es = v28;
                }
                else
                {
                  num_es = 0;
                }
                g_strfreev(v25);
              }
              else
              {
                num_es = 0;
              }
            }
            else if ( strcmp(verb, "prop") == 0 )
            {
              if ( num_es != 0 && v11 != 0 )
              {
                v18 = v10;
                if ( g_ascii_isspace(v11) )
                {
LABEL_46:
                  *v18 = 0;
                  for ( k = v18 + 1; g_ascii_isspace(*k); ++k )
                    ;
                  v21 = g_datalist_get_data(&self->subs_list, k);
                  if ( v21 != 0 )
                    k = (const gchar *)v21;
                  if ( num_es > 0 )
                  {
                    for ( m = 0; m != num_es; ++m )
                      TwcGstUtil_SetProperty(es_0[m], v10, k);
                  }
                }
                else
                {
                  while ( 1 )
                  {
                    v19 = *(guint8 *)++v18;
                    if ( (guint8)v19 == 0 )
                      break;
                    if ( g_ascii_isspace(v19) )   /* g_ascii_table[c] & G_ASCII_SPACE (0x100); v6 was the unset table pointer */
                      goto LABEL_46;
                  }
                }
              }
            }
            else if ( strcmp(verb, "include") == 0 )
            {
              TwcGstUtilPropFileReader_ProcessFile(self, v10);
            }
            else
            {
              g_print("Don't recognize:\n  %s\n", l);
            }
          }
        }
      }
      if ( num_es > 0 )
      {
        for ( n = 0; n != num_es; ++n )
          g_object_unref((TwcBarAvBin *)es_0[n]);
      }
      fclose(f);
      if ( ifLevel != 0 )
        g_printerr("if without endif\n");
    }
    else
    {
      g_print("Can't open props file %s\n", propsFile);
    }
    g_print("Done processing props file %s\n", propsFile);
  }
  return 0;
}

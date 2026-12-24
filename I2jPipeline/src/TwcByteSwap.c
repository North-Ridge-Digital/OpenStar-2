/* TwcByteSwap.c
 * ============================================================================
 * "twcbyteswap" GStreamer element (GstBaseTransform, in-place).
 *
 * Purpose in the pipeline: byte-swap 16-bit or 32-bit sample words inside
 * each passing buffer.  Used wherever a TWC producer/consumer pair disagrees
 * on word endianness (the Viz/Gfx shared-memory audio path carries
 * big-endian PCM; the Cirrus/encoder paths are little-endian).  Two "auto"
 * modes sniff the buffer's first word against `auto_pattern` on the first
 * buffer and then latch the detected width (swap_opt falls back to 0 --
 * "none" -- when the pattern does not match).
 *
 * Element contract (see include/TwcByteSwap.h for the full inventory):
 *   factory "twcbyteswap", plugin "twc_byte_swap" (static), pad templates
 *   sink_template/src_template, properties "swap-opt" (enum) and
 *   "auto-pattern" (uint).
 *
 * Kernels: SSSE3 _mm_shuffle_epi8 de-interleaving (8 words / 16 words per
 * iteration) with scalar pair/quad tails.  The four __m128i shuffle masks
 * live in .rdata at 0x49F4D0..0x49F500 and are reproduced below verbatim:
 *   lo-word mask of A: 00 02 04 06 08 0a 0c 0e 80*8   (xmmword_49F4D0)
 *   hi-word mask of B: 80*8 00 02 04 06 08 0a 0c 0e   (xmmword_49F4E0)
 *   hi-word mask of A: 01 03 05 07 09 0b 0d 0f 80*8   (xmmword_49F4F0)
 *   lo-word mask of B: 80*8 01 03 05 07 09 0b 0d 0f   (xmmword_49F500)
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcByteSwap.c,
 * 9 functions at 0x00444578..0x0044511f.  Original header: TwcByteSwap.h.
 * NOTE: the compiler inlined twc_byte_swap_get_type()'s once-init
 * registration block at every GST type-cast site; those blocks are elided
 * below in favor of the cast (same registration values -- see get_type).
 * ============================================================================
 */

#include <string.h>              /* memcpy */
#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasetransform.h>
#include <emmintrin.h>           /* __m128i, _mm_* (SSSE3 shuffles via xmmintrin) */
#include <tmmintrin.h>           /* _mm_shuffle_epi8 */
#include "TwcByteSwap.h"


/* file-scope pad templates (DWARF data symbols; template caps strings in
 * .rdata NOT recovered -- the binary stores them as GstStaticPadTemplate
 * records at the symbol addresses).  Declared here because the originals
 * defined them in this CU. */
/* src_template (TwcByteSwap.c:28, .data 0x48da80) */
static GstStaticPadTemplate src_template = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS_ANY);
/* sink_template (TwcByteSwap.c:22, .data 0x48dac0) */
static GstStaticPadTemplate sink_template = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS_ANY);

/* shuffle constants recovered from .rdata (see file header); stored as byte
 * arrays (the original loads them with _mm_load_si128) */
static const unsigned char xmmword_49F4D0[16] = {
    0x00,0x02,0x04,0x06,0x08,0x0a,0x0c,0x0e,
    0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80 };
static const unsigned char xmmword_49F4E0[16] = {
    0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
    0x00,0x02,0x04,0x06,0x08,0x0a,0x0c,0x0e };
static const unsigned char xmmword_49F4F0[16] = {
    0x01,0x03,0x05,0x07,0x09,0x0b,0x0d,0x0f,
    0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80 };
static const unsigned char xmmword_49F500[16] = {
    0x80,0x80,0x80,0x80,0x80,0x80,0x80,0x80,
    0x01,0x03,0x05,0x07,0x09,0x0b,0x0d,0x0f };

static gpointer twc_byte_swap_parent_class = NULL;
static GstDebugCategory *twc_byte_swap_debug = NULL;
static volatile gsize g_define_type_id__volatile = 0;

/* swap_opt_enum_get_type: TwcByteSwap.c:55, inlined into class_init.
 * enum_type (:57, .bss 0x4d553c) and enum_values (:59, .rdata 0x49f480)
 * are its block statics; values read from the exe. */
static GType swap_opt_enum_get_type(void)
{
  static GType enum_type = 0;
  static const GEnumValue enum_values[] = {
    { TwcByteSwapOpt_none,  "No swapping",         "none" },
    { TwcByteSwapOpt_man2,  "Explicit 2 bytes",    "man-2" },
    { TwcByteSwapOpt_man4,  "Explicit 4 bytes",    "man-4" },
    { TwcByteSwapOpt_auto2, "Auto-detect 2 bytes", "auto-2" },
    { TwcByteSwapOpt_auto4, "Auto-detect 4 bytes", "auto-4" },
    { 0, NULL, NULL }
  };

  if ( enum_type == 0 )
    enum_type = g_enum_register_static("TwcByteSwap_swap_opt", enum_values);
  return enum_type;
}

/* vfuncs installed by class_init (defined below) */
void twc_byte_swap_set_property(GObject *object, guint prop_id,
                                const GValue *value, GParamSpec *pspec);
void twc_byte_swap_get_property(GObject *object, guint prop_id,
                                GValue *value, GParamSpec *pspec);
void twc_byte_swap_finalize(GObject *obj);
GstFlowReturn twc_byte_swap_transform_ip(GstBaseTransform *trans,
                                         GstBuffer *inbuf);

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_init                (GObject instance init)
 * ADDRESS  : 0x00444578 .. 0x00444591   (IDA ea 0x444578)
 * SOURCE   : TwcByteSwap.c:123
 * SUMMARY  : Defaults: auto 2-byte swap with reference pattern 2935.
 * ------------------------------------------------------------------------- */
static void twc_byte_swap_init(TwcByteSwap *self)
{
  self->swap_opt = TwcByteSwapOpt_auto2;   /* 3 */
  self->auto_pattern = 2935;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_class_intern_init   (GObject class init)
 * ADDRESS  : 0x00444594 .. 0x00444700   (IDA ea 0x444594)
 * SOURCE   : TwcByteSwap.c:39
 * SUMMARY  : Install the two properties (enum "swap-opt" default 3, uint
 *            "auto-pattern" default 2935; param flags 227), element
 *            metadata ("SwapBytes" / Filter/Utility/Format / "Swaps bytes."
 *            / "Micahel Rubinstein ..." [sic]), both pad templates, and the
 *            transform_ip vfunc (GstBaseTransformClass slot at +332 of the
 *            class struct).
 * ------------------------------------------------------------------------- */
static void twc_byte_swap_class_intern_init(gpointer klass)
{
  GObjectClass *gobject_class = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
  GstElementClass *element_class = (GstElementClass *)klass;
  GstBaseTransformClass *transform_class;
  GParamSpec *pspec;

  twc_byte_swap_parent_class = g_type_class_peek_parent(klass);
  gobject_class->finalize     = twc_byte_swap_finalize;
  gobject_class->set_property = twc_byte_swap_set_property;
  gobject_class->get_property = twc_byte_swap_get_property;

  /* property 1: "swap-opt" */
  pspec = g_param_spec_enum("swap-opt", "Swapping option", "Swapping option",
                            swap_opt_enum_get_type(), TwcByteSwapOpt_auto2, 227);
  g_object_class_install_property(gobject_class, 1, pspec);

  /* property 2: "auto-pattern" */
  pspec = g_param_spec_uint("auto-pattern", "Desired byte pattern",
                            "Desired byte pattern", 0, 0xFFFFFFFFu, 2935, 227);
  g_object_class_install_property(gobject_class, 2, pspec);

  gst_element_class_set_static_metadata(
      element_class,
      "SwapBytes",
      "Filter/Utility/Format",
      "Swaps bytes.",
      "Micahel Rubinstein <michael.rubinstein@weather.com>\n ");

  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&src_template));
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&sink_template));

  _gst_debug_register_funcptr(twc_byte_swap_transform_ip,
                              "twc_byte_swap_transform_ip");
  transform_class = (GstBaseTransformClass *)
      g_type_check_class_cast((GTypeClass *)klass, gst_base_transform_get_type());
  transform_class->transform_ip = twc_byte_swap_transform_ip;   /* +332 */
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_plugin_init
 * ADDRESS  : 0x00444700 .. 0x004447d8   (IDA ea 0x444700)
 * SOURCE   : TwcByteSwap.c:256
 * SUMMARY  : Register the "twcbyteswap" element (also creates the
 *            "twcbyteswap" debug category once).
 * ------------------------------------------------------------------------- */
static gboolean twc_byte_swap_plugin_init(GstPlugin *plugin)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_base_transform_get_type(),
        g_intern_static_string("TwcByteSwap"),
        416,                                  /* class size    */
        twc_byte_swap_class_intern_init,
        400,                                  /* instance size */
        (GInstanceInitFunc)twc_byte_swap_init,
        0);
    if ( twc_byte_swap_debug == NULL )
      twc_byte_swap_debug = (GstDebugCategory *)
          _gst_debug_category_new("twcbyteswap", 0, "twcbyteswap element");
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return gst_element_register(plugin, "twcbyteswap", 0,
                              (GType)g_define_type_id__volatile);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_transform_ip
 * ADDRESS  : 0x004447d8 .. 0x00444bff   (IDA ea 0x4447d8)
 * SOURCE   : TwcByteSwap.c:175
 * SUMMARY  : In-place word swap.  swap_opt 1/3 => swap byte pairs;
 *            2/4 => swap byte quads; 3/4 first validate the leading word
 *            against auto_pattern and latch the mode (or disable swapping
 *            for good on mismatch).  SSE2/SSSE3 bulk loops + scalar tails.
 * NOTES    : The raw output walks the bulk loop with __m128i pointer
 *            arithmetic and duplicate trip counts ((size-1 >> k) + 1 words,
 *            16 words per SSE iteration); the structure is preserved below
 *            with the recovered shuffle masks.  map is a real GstMapInfo
 *            (IDA modeled it as bytes + split data/size locals).
 * ------------------------------------------------------------------------- */
GstFlowReturn twc_byte_swap_transform_ip(GstBaseTransform *trans, GstBuffer *inbuf)
{
  TwcByteSwap *self = (TwcByteSwap *)trans;   /* was g_type_check_instance_cast */
  GstMapInfo map;
  guint8 *data;
  int size;
  int opt = self->swap_opt;

  gst_buffer_map(inbuf, &map, GST_MAP_READWRITE);
  data = map.data;
  size = (int)map.size;

  if ( opt == TwcByteSwapOpt_man4 || opt == TwcByteSwapOpt_auto4 )
  {
    /* ---- 4-byte word swap ------------------------------------------- */
    if ( opt == TwcByteSwapOpt_auto4 )
    {
      /* first buffer sniff: little-endian dword == auto_pattern? */
      guint32 first = (guint32)data[0] | ((guint32)data[1] << 8)
                    | ((guint32)data[2] << 16) | ((guint32)data[3] << 24);
      if ( self->auto_pattern != (gint32)first )
      {
        self->swap_opt = TwcByteSwapOpt_none;
        goto done;
      }
      self->swap_opt = TwcByteSwapOpt_man4;
    }
    if ( size > 0 )
    {
      /* n_words = ((size-1) >> 2) + 1 4-byte words */
      unsigned int n_words = ((unsigned int)(size - 1) >> 2) + 1;
      unsigned int sse_words = 16 * (n_words >> 4);   /* 16 words / iteration */
      int byte_ix = 4 * (int)sse_words;
      if ( sse_words != 0 && n_words > 0xF )
      {
        __m128i *v = (__m128i *)data;
        unsigned int i = 0;
        __m128i m_lo_a = _mm_load_si128((const __m128i *)xmmword_49F4D0);
        __m128i m_lo_b = _mm_load_si128((const __m128i *)xmmword_49F4E0);
        __m128i m_hi_a = _mm_load_si128((const __m128i *)xmmword_49F4F0);
        __m128i m_hi_b = _mm_load_si128((const __m128i *)xmmword_49F500);
        do
        {
          /* 64 bytes in: de-interleave + re-zip = per-quad byte reversal */
          __m128i a0 = _mm_loadu_si128(v);
          __m128i a1 = _mm_loadu_si128(v + 1);
          __m128i a2 = _mm_loadu_si128(v + 2);
          __m128i a3 = _mm_loadu_si128(v + 3);
          __m128i b0 = _mm_or_si128(_mm_shuffle_epi8(a0, m_lo_a),
                                    _mm_shuffle_epi8(a1, m_lo_b));
          __m128i b1 = _mm_or_si128(_mm_shuffle_epi8(a0, m_hi_a),
                                    _mm_shuffle_epi8(a1, m_hi_b));
          __m128i b2 = _mm_or_si128(_mm_shuffle_epi8(a2, m_lo_a),
                                    _mm_shuffle_epi8(a3, m_lo_b));
          __m128i b3 = _mm_or_si128(_mm_shuffle_epi8(a2, m_hi_a),
                                    _mm_shuffle_epi8(a3, m_hi_b));
          __m128i c0 = _mm_or_si128(_mm_shuffle_epi8(b0, m_lo_a),
                                    _mm_shuffle_epi8(b2, m_lo_b));
          __m128i c1 = _mm_or_si128(_mm_shuffle_epi8(b0, m_hi_a),
                                    _mm_shuffle_epi8(b2, m_hi_b));
          __m128i c2 = _mm_or_si128(_mm_shuffle_epi8(b1, m_lo_a),
                                    _mm_shuffle_epi8(b3, m_lo_b));
          __m128i c3 = _mm_or_si128(_mm_shuffle_epi8(b1, m_hi_a),
                                    _mm_shuffle_epi8(b3, m_hi_b));
          __m128i d0 = _mm_unpacklo_epi8(c2, c0);
          __m128i d1 = _mm_unpackhi_epi8(c2, c0);
          __m128i d2 = _mm_unpacklo_epi8(c3, c1);
          __m128i d3 = _mm_unpackhi_epi8(c3, c1);
          *v       = _mm_unpacklo_epi8(d0, d2);
          *(v + 1) = _mm_unpackhi_epi8(d0, d2);
          *(v + 2) = _mm_unpacklo_epi8(d1, d3);
          *(v + 3) = _mm_unpackhi_epi8(d1, d3);
          ++i;
          v += 4;
        }
        while ( i < (n_words >> 4) );
        if ( sse_words == n_words )
          goto done;
      }
      else
      {
        byte_ix = 0;
      }
      /* scalar tail: reverse bytes of each 4-byte word */
      {
        guint8 *p = &data[byte_ix];
        do
        {
          guint8 t0 = p[0]; p[0] = p[3]; p[3] = t0;
          guint8 t1 = p[2]; p[2] = p[1]; p[1] = t1;
          byte_ix += 4;
          p += 4;
        }
        while ( size > byte_ix );
      }
    }
  }
  else if ( opt == TwcByteSwapOpt_man2 || opt == TwcByteSwapOpt_auto2 )
  {
    /* ---- 2-byte word swap ------------------------------------------- */
    if ( opt == TwcByteSwapOpt_auto2 )
    {
      /* first buffer sniff: leading 16-bit word == auto_pattern? */
      if ( self->auto_pattern != (gint32)*(guint16 *)data )
      {
        self->swap_opt = TwcByteSwapOpt_none;
        goto done;
      }
      self->swap_opt = TwcByteSwapOpt_man2;
    }
    if ( size > 0 )
    {
      /* n_words = ((size-1) >> 1) + 1 2-byte words */
      unsigned int n_words = ((unsigned int)(size - 1) >> 1) + 1;
      unsigned int sse_words = 16 * (n_words >> 4);
      int byte_ix = 2 * (int)sse_words;
      if ( sse_words != 0 && n_words > 0xF )
      {
        __m128i *v = (__m128i *)data;
        unsigned int i = 0;
        __m128i m_lo_a = _mm_load_si128((const __m128i *)xmmword_49F4D0);
        __m128i m_lo_b = _mm_load_si128((const __m128i *)xmmword_49F4E0);
        __m128i m_hi_a = _mm_load_si128((const __m128i *)xmmword_49F4F0);
        __m128i m_hi_b = _mm_load_si128((const __m128i *)xmmword_49F500);
        do
        {
          /* 32 bytes in: swap each byte pair */
          __m128i a0 = _mm_loadu_si128(v);
          __m128i a1 = _mm_loadu_si128(v + 1);
          __m128i b0 = _mm_or_si128(_mm_shuffle_epi8(a0, m_lo_a),
                                    _mm_shuffle_epi8(a1, m_lo_b));
          __m128i b1 = _mm_or_si128(_mm_shuffle_epi8(a0, m_hi_a),
                                    _mm_shuffle_epi8(a1, m_hi_b));
          *v       = _mm_unpacklo_epi8(b1, b0);
          *(v + 1) = _mm_unpackhi_epi8(b1, b0);
          ++i;
          v += 2;
        }
        while ( i < (n_words >> 4) );
        if ( sse_words == n_words )
          goto done;
      }
      else
      {
        byte_ix = 0;
      }
      /* scalar tail: swap each byte pair */
      {
        guint8 *p = &data[byte_ix];
        do
        {
          guint8 t = p[0];
          p[0] = p[1];
          p[1] = t;
          byte_ix += 2;
          p += 2;
        }
        while ( size > byte_ix );
      }
    }
  }
  /* TwcByteSwapOpt_none: nothing to do */

done:
  gst_buffer_unmap(inbuf, &map);
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_get_property
 * ADDRESS  : 0x00444c00 .. 0x00444d8b   (IDA ea 0x444c00)
 * SOURCE   : TwcByteSwap.c:156
 * SUMMARY  : Read "swap-opt" (enum) / "auto-pattern" (uint); G_LOG warning
 *            for unknown ids (macro-expanded G_OBJECT_WARN_INVALID_PROPERTY_ID
 *            at line 169).
 * ------------------------------------------------------------------------- */
void twc_byte_swap_get_property(GObject *object, guint prop_id,
                                GValue *value, GParamSpec *pspec)
{
  TwcByteSwap *self = (TwcByteSwap *)object;

  switch ( prop_id )
  {
    case 1:
      g_value_set_enum(value, self->swap_opt);
      break;
    case 2:
      g_value_set_uint(value, (guint)self->auto_pattern);
      break;
    default:
      /* G_OBJECT_WARN_INVALID_PROPERTY_ID expansion (TwcByteSwap.c:169) */
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcByteSwap.c:169",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_set_property
 * ADDRESS  : 0x00444d8c .. 0x00444f0c   (IDA ea 0x444d8c)
 * SOURCE   : TwcByteSwap.c:137
 * SUMMARY  : Write "swap-opt" / "auto-pattern"; invalid-id warning at line
 *            150.  (Note: setting swap-opt re-arms the auto detection.)
 * ------------------------------------------------------------------------- */
void twc_byte_swap_set_property(GObject *object, guint prop_id,
                                const GValue *value, GParamSpec *pspec)
{
  TwcByteSwap *self = (TwcByteSwap *)object;

  switch ( prop_id )
  {
    case 1:
      self->swap_opt = g_value_get_enum(value);
      break;
    case 2:
      self->auto_pattern = (gint32)g_value_get_uint(value);
      break;
    default:
      /* G_OBJECT_WARN_INVALID_PROPERTY_ID expansion (TwcByteSwap.c:150) */
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcByteSwap.c:150",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_finalize
 * ADDRESS  : 0x00444f0c .. 0x00444ff4   (IDA ea 0x444f0c)
 * SOURCE   : TwcByteSwap.c:130
 * SUMMARY  : Chain up to the GObject finalize (class slot +24).
 * ------------------------------------------------------------------------- */
void twc_byte_swap_finalize(GObject *obj)
{
  GObjectClass *parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)twc_byte_swap_parent_class,
                              G_TYPE_OBJECT);
  parent->finalize(obj);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_get_type
 * ADDRESS  : 0x00444ff4 .. 0x004450b1   (IDA ea 0x444ff4)
 * SOURCE   : TwcByteSwap.c:39
 * SUMMARY  : G_DEFINE_TYPE accessor: register "TwcByteSwap" under
 *            GstBaseTransform, class size 416, instance size 400, and create
 *            the "twcbyteswap" debug category on first registration.
 * ------------------------------------------------------------------------- */
GType twc_byte_swap_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) != 0
    || g_once_init_enter(&g_define_type_id__volatile) == 0 )
  {
    return (GType)g_define_type_id__volatile;
  }
  {
    GType v = g_type_register_static_simple(
        gst_base_transform_get_type(),
        g_intern_static_string("TwcByteSwap"),
        416, twc_byte_swap_class_intern_init,
        400, (GInstanceInitFunc)twc_byte_swap_init, 0);
    if ( twc_byte_swap_debug == NULL )
      twc_byte_swap_debug = (GstDebugCategory *)
          _gst_debug_category_new("twcbyteswap", 0, "twcbyteswap element");
    g_once_init_leave(&g_define_type_id__volatile, v);
    return (GType)g_define_type_id__volatile;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_byte_swap_install
 * ADDRESS  : 0x004450b4 .. 0x0044511f   (IDA ea 0x4450b4)
 * SOURCE   : TwcByteSwap.c:265
 * SUMMARY  : gst_plugin_register_static() wrapper for plugin "twc_byte_swap"
 *            ("Swap Bytes").  NOTE: the failure message reads
 *            "Failed to install twc_dby_end\n" in the binary -- a copy-paste
 *            leftover from gstdbyenc.c, preserved verbatim.
 * ------------------------------------------------------------------------- */
void twc_byte_swap_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twc_byte_swap",
         "Swap Bytes",
         twc_byte_swap_plugin_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install twc_dby_end\n");
}

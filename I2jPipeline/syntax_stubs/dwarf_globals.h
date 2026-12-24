/* dwarf_globals.h -- SYNTAX-CHECK SCAFFOLDING (group 0 refinement).
 * AUTO-GENERATED from DWARF DW_TAG_variable (file scope, DW_AT_external).
 */
#pragma once
extern FILE _iob[1] /*DWARF: flexible/unknown len*/;  /* ?:154 */
extern GMutex bp_lock;  /* ?:12 */
extern GHashTable * bp_hash;  /* ?:13 */
extern const unsigned int NDFrameSerialRollover;  /* ?:10 */
extern const unsigned int DFrameSerialRollover;  /* ?:11 */
extern const unsigned int NDHalfDay;  /* ?:13 */
extern const unsigned int DHalfDay;  /* ?:14 */
extern const unsigned int NDFramesPerHour;  /* ?:16 */
extern const unsigned int DFramesPerHour;  /* ?:17 */
extern const unsigned int NDFramesPerMinute;  /* ?:19 */
extern const unsigned int DFramesPerMinute;  /* ?:20 */
extern const unsigned int DFramesPer10Minute;  /* ?:21 */
extern const unsigned int NDFramesPerSecond;  /* ?:23 */
extern const unsigned int DFramesPerSecond;  /* ?:24 */
extern GstDebugLevel _gst_debug_min;  /* ?:491 */
extern const guint16 * g_ascii_table;  /* ?:55 */
extern int __mb_cur_max;  /* ?:92 */
extern short unsigned int * _pctype;  /* ?:115 */
extern GType _gst_buffer_type;  /* ?:33 */
extern GType _gst_structure_type;  /* ?:31 */
extern GType _gst_caps_type;  /* ?:30 */
extern GType _gst_event_type;  /* ?:186 */
extern GstDebugCategory * mpegtsmux_debug;  /* ?:37 */
extern GstDebugCategory * videoconvert_debug;  /* ?:55 */
extern GstDebugCategory * twcvideoayuvtonv12_debug;  /* ?:53 */
extern GType _gst_buffer_list_type;  /* ?:30 */
extern GstDebugCategory * gstmpegtsdesc_debug;  /* ?:34 */
extern I2jPcMgr theI2jPcMgr;  /* ?:89 */
extern const int dummy_int_wk;  /* ?:2298 */
extern const int * dummy_intp_wk;  /* ?:2299 */
extern int resume_after_error;  /* ?:3655 */

/* [INFERRED-stub] imported GStreamer data symbol (from gstinfo.h).
 * DWARF carries no DIE for it; type per GStreamer 1.x gstinfo.h. */
extern gint __gst_debug_min;

/* [INFERRED-stub] glib hash/equal functions referenced by address
 * (&g_direct_hash): DWARF has no declaration DIE; signatures per
 * glib-2.0 ghashfunc.h. */
extern guint g_direct_hash(gconstpointer v);
extern gboolean g_direct_equal(gconstpointer a, gconstpointer b);
extern guint g_str_hash(gconstpointer v);
extern gboolean g_str_equal(gconstpointer a, gconstpointer b);
extern void g_cclosure_marshal_generic();  /* [INFERRED-stub] gobject marshaller (gclosure.h); used by address */
extern int udc_addbytes();  /* [INFERRED-stub] DolbyDecSdk udc_api.h byte-accumulate (IDA import alias _TwcDolbyDecoderApi_udc_addbytes) */

/* [INFERRED-stub] GCC vector types not named by DWARF (emmintrin.h/xmmintrin.h layouts). */
#ifndef TWCTYPE___m128_DEFINED
#define TWCTYPE___m128_DEFINED
typedef union { float _e[4]; int m128_i32[4]; float m128_f32[4]; } __m128;
#endif
#ifndef TWCTYPE___m128d_DEFINED
#define TWCTYPE___m128d_DEFINED
typedef union { double _e[2]; int m128d_i32[4]; double m128d_f64[2]; } __m128d;
#endif
#ifndef TWCTYPE___m64_DEFINED
#define TWCTYPE___m64_DEFINED
typedef union { long long _e[1]; int m64_i32[2]; long long m64_f32[1]; } __m64;
#endif

/* [INFERRED-stub] GCC SIMD intrinsics with no DWARF declaration DIE (emmintrin.h/xmmintrin.h signatures). */
extern __m128i _mm_and_si128(__m128i __A, __m128i __B);
extern __m128i _mm_cvtepi16_epi32(__m128i __A);
extern __m128i _mm_cvtsi32_si128(int __i);
extern __m128i _mm_load_si128(const __m128i *__P);
extern __m128 _mm_mul_ps(__m128 __A, __m128 __B);
extern __m128i _mm_mullo_epi32(__m128i __A, __m128i __B);
extern __m128i _mm_shuffle_epi32(__m128i __A, int __mask);
extern __m128 _mm_shuffle_ps(__m128 __A, __m128 __B, int __mask);
extern __m128i _mm_slli_epi32(__m128i __A, int __count);
extern __m128i _mm_sub_epi32(__m128i __A, __m128i __B);
extern __m128i _mm_sub_epi64(__m128i __A, __m128i __B);
extern __m128i _mm_unpacklo_epi32(__m128i __A, __m128i __B);

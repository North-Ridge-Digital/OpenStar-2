#ifndef I2J_RECON_TWCAUDIOMIXER_H
#define I2J_RECON_TWCAUDIOMIXER_H

/* ===========================================================================
 * TwcAudioMixer.h -- reconstructed interface of ../I2jGstLib/TwcAudioMixer.c
 *
 * 'twcaudiomixer' live audio adder (GstLiveAdder fork): N request sink pads
 * mixed sample-wise onto one continuous timeline.  Types reconstructed from
 * .debug_info (original ../I2jGstLib/TwcAudioMixer.h not recovered; +off =
 * DWARF member offset).  GstLiveAdderPadPrivate is declared in the .c at
 * line 98 and is included here for want of a better home.
 * ===========================================================================*/

#include <stdio.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/audio/audio.h>

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
void add_float32(gfloat * out, gfloat * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:181 ea=0x418e80 */
void add_float64(gdouble * out, gdouble * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:180 ea=0x418dec */
void add_int16(gint16 * out, gint16 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:175 ea=0x418a74 */
void add_int32(gint32 * out, gint32 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:174 ea=0x4189a8 */
void add_int8(gint8 * out, gint8 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:176 ea=0x418b2c */
void add_uint16(guint16 * out, guint16 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:178 ea=0x418ca4 */
void add_uint32(guint32 * out, guint32 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:177 ea=0x418bdc */
void add_uint8(guint8 * out, guint8 * in, gint ns, gint nc, guint8 * a, guint8 * ao);  /* ../I2jGstLib/TwcAudioMixer.c:179 ea=0x418d44 */
gboolean check_eos_locked(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:1513 */
void check_other_caps(const GValue * item, gpointer user_data);  /* ../I2jGstLib/TwcAudioMixer.c:443 ea=0x4195c4 */
int cmp_ts(TwcAudioMixer * adder, long long int l, long long int r);  /* ../I2jGstLib/TwcAudioMixer.c:1059 */
gboolean forward_event(TwcAudioMixer * adder, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:981 */
/* forward_event_func (TwcAudioMixer.c:956, 0x41905c) is file-static. */
GstStateChangeReturn gst_live_adder_change_state(GstElement * element, GstStateChange transition);  /* ../I2jGstLib/TwcAudioMixer.c:1852 ea=0x41b19c */
void gst_live_adder_class_init(TwcAudioMixerClass * klass);  /* ../I2jGstLib/TwcAudioMixer.c:215 */
void gst_live_adder_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcAudioMixer.c:107 ea=0x4193b4 */
void gst_live_adder_debug_cmd(TwcAudioMixer * self, const char * cmd_);  /* ../I2jGstLib/TwcAudioMixer.c:299 */
void gst_live_adder_finalize(GObject * object);  /* ../I2jGstLib/TwcAudioMixer.c:281 ea=0x41e264 */
void gst_live_adder_flush_start(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:566 */
void gst_live_adder_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioMixer.c:384 ea=0x41dd24 */
GType gst_live_adder_get_type(void);  /* ../I2jGstLib/TwcAudioMixer.c:107 ea=0x41f2e8 */
void gst_live_adder_init(TwcAudioMixer * adder);  /* ../I2jGstLib/TwcAudioMixer.c:256 ea=0x418f10 */
guint gst_live_adder_length_from_duration(TwcAudioMixer * adder, GstClockTime duration);  /* ../I2jGstLib/TwcAudioMixer.c:1036 */
void gst_live_adder_loop(gpointer data);  /* ../I2jGstLib/TwcAudioMixer.c:1533 ea=0x4196c4 */
gboolean gst_live_adder_query_duration(TwcAudioMixer * adder, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:794 */
gboolean gst_live_adder_query_pos_dur(TwcAudioMixer * adder, GstFormat format, gboolean position, gint64 * outvalue);  /* ../I2jGstLib/TwcAudioMixer.c:719 ea=0x4191c4 */
gboolean gst_live_adder_query_position(TwcAudioMixer * adder, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:814 */
void gst_live_adder_release_pad(GstElement * element, GstPad * pad);  /* ../I2jGstLib/TwcAudioMixer.c:1815 ea=0x41b364 */
GstPad * gst_live_adder_request_new_pad(GstElement * element, GstPadTemplate * templ, const gchar * ignored_name, const GstCaps * caps);  /* ../I2jGstLib/TwcAudioMixer.c:1737 ea=0x41e384 */
guint gst_live_adder_samples_from_duration(TwcAudioMixer * adder, GstClockTime duration);  /* ../I2jGstLib/TwcAudioMixer.c:1048 */
void gst_live_adder_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcAudioMixer.c:345 ea=0x41deb0 */
gboolean gst_live_adder_setcaps(TwcAudioMixer * adder, GstPad * pad, GstCaps * caps);  /* ../I2jGstLib/TwcAudioMixer.c:472 */
gboolean gst_live_adder_sink_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:621 ea=0x41e9f4 */
GstCaps * gst_live_adder_sink_getcaps(TwcAudioMixer * adder, GstPad * pad, GstCaps * filter);  /* ../I2jGstLib/TwcAudioMixer.c:407 */
gboolean gst_live_adder_sink_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:930 ea=0x41db2c */
gboolean gst_live_adder_src_activate_mode(GstPad * pad, GstObject * parent, GstPadMode mode, gboolean active);  /* ../I2jGstLib/TwcAudioMixer.c:588 ea=0x41e78c */
gboolean gst_live_adder_src_event(GstPad * pad, GstObject * parent, GstEvent * event);  /* ../I2jGstLib/TwcAudioMixer.c:1005 ea=0x41a69c */
gboolean gst_live_adder_src_query(GstPad * pad, GstObject * parent, GstQuery * query);  /* ../I2jGstLib/TwcAudioMixer.c:836 ea=0x41a834 */
GstFlowReturn gst_live_live_adder_chain(GstPad * pad, GstObject * parent, GstBuffer * buffer);  /* ../I2jGstLib/TwcAudioMixer.c:1076 ea=0x41b4f8 */
/* plugin_init (TwcAudioMixer.c:1894, 0x419610) is file-static. */
void reset_pad_private(GstPad * pad);  /* ../I2jGstLib/TwcAudioMixer.c:1836 ea=0x419584 */
void set_other_caps(const GValue * item, gpointer user_data);  /* ../I2jGstLib/TwcAudioMixer.c:456 ea=0x41e6a4 */
void twc_audio_mixer_install(void);  /* ../I2jGstLib/TwcAudioMixer.c:1906 ea=0x41f374 */

#endif /* I2J_RECON_TWCAUDIOMIXER_H */

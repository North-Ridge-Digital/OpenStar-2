#ifndef I2J_RECON_TWCTSSRC_H
#define I2J_RECON_TWCTSSRC_H

/* ===========================================================================
 * TwcTsSrc.h -- reconstructed interface of ../I2jGstLib/TwcTsSrc.c
 *
 * 'twctssrc' UDP/multicast MPEG-2 TS source element (GstPushSrc) with a
 * per-PID packet-handler table, MPE/UDP data extraction and CC statistics.
 * Types reconstructed from .debug_info (original ../I2jGstLib/TwcTsSrc.h not
 * recovered; +off = DWARF member offset).
 * ===========================================================================*/

#include <glib.h>
#include <gst/gst.h>
#include "TwcTsCcChecker.h"
#include "TwcTsMpe.h"

/* Reconstruction scaffolding: DWARF type universe umbrella (gate stand-in for the not-recovered TWC headers above). */
#include "TwcDwarfTypes.h"

/* ---- forward declarations (DWARF type universe) ---- */

/* ---- types (from .debug_info; +off = member byte offset) ---- */

/* ---- prototypes (entry addresses in I2JPipeline.exe) ---- */
gboolean gst_udp_parse_uri(const gchar * uristr, gchar * * host, guint16 * port);  /* ../I2jGstLib/TwcTsSrc.c:1005 ea=0x43cf50 */
gboolean tssrc_init(GstPlugin * plugin);  /* ../I2jGstLib/TwcTsSrc.c:1153 ea=0x43c690 */
GstBuffer * twc_ts_get_dmx_buffer(TwcTsSrc * self, gsize buf_size);  /* ../I2jGstLib/TwcTsSrc.c:401 */
gboolean twc_ts_set_uri(TwcTsSrc * self, const gchar * uri, GError * * error);  /* ../I2jGstLib/TwcTsSrc.c:704 */
void twc_ts_setup_dmx_buffer_pool(TwcTsSrc * self, gsize buf_size);  /* ../I2jGstLib/TwcTsSrc.c:373 */
gboolean twc_ts_sock_close(TwcTsSrc * self);  /* ../I2jGstLib/TwcTsSrc.c:256 */
gboolean twc_ts_sock_open(TwcTsSrc * self);  /* ../I2jGstLib/TwcTsSrc.c:270 ea=0x43bf64 */
void twc_ts_src_class_init(TwcTsSrcClass * klass);  /* ../I2jGstLib/TwcTsSrc.c:101 */
void twc_ts_src_class_intern_init(gpointer klass);  /* ../I2jGstLib/TwcTsSrc.c:53 ea=0x43b974 */
GstFlowReturn twc_ts_src_create(GstPushSrc * psrc, GstBuffer * * outbuf);  /* ../I2jGstLib/TwcTsSrc.c:582 ea=0x43c354 */
void twc_ts_src_debug_cmd(TwcTsSrc * self, const char * cmd_);  /* ../I2jGstLib/TwcTsSrc.c:738 */
void twc_ts_src_discard_destroy(struct TwcTsPktHandler_s * self);  /* ../I2jGstLib/TwcTsSrc.c:78 ea=0x43b8c0 */
int twc_ts_src_discard_ph(struct TwcTsPktHandler_s * self, unsigned char * ts_pkt);  /* ../I2jGstLib/TwcTsSrc.c:73 ea=0x43b8bc */
void twc_ts_src_dmx_destroy(struct TwcTsPktHandler_s * self);  /* ../I2jGstLib/TwcTsSrc.c:433 ea=0x43b8c4 */
int twc_ts_src_dmx_ph(struct TwcTsPktHandler_s * self_, unsigned char * p);  /* ../I2jGstLib/TwcTsSrc.c:440 ea=0x43bd78 */
void twc_ts_src_dmx_ph_init(TwcTsPhDemux * self, TwcTsSrc * src);  /* ../I2jGstLib/TwcTsSrc.c:423 */
void twc_ts_src_finalize(GObject * gobject);  /* ../I2jGstLib/TwcTsSrc.c:228 ea=0x43cb6c */
void twc_ts_src_get_property(GObject * object, guint prop_id, GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcTsSrc.c:897 ea=0x43c768 */
guint32 * twc_ts_src_get_stats_ptr(TwcTsSrc * self, TwcTsSrcStatsIx ix);  /* ../I2jGstLib/TwcTsSrc.c:1120 ea=0x43d9c8 */
GType twc_ts_src_get_type(void);  /* ../I2jGstLib/TwcTsSrc.c:53 ea=0x43cd88 */
void twc_ts_src_init(TwcTsSrc * self);  /* ../I2jGstLib/TwcTsSrc.c:193 ea=0x43cc44 */
void twc_ts_src_install(void);  /* ../I2jGstLib/TwcTsSrc.c:1166 ea=0x43da20 */
int twc_ts_src_install_udp_data_pid(TwcTsSrc * self, int pid, TwcTsMpeFilter * filters, int numFilters);  /* ../I2jGstLib/TwcTsSrc.c:502 ea=0x43ce14 */
void twc_ts_src_mpe_udp_destroy(struct TwcTsPktHandler_s * self_);  /* ../I2jGstLib/TwcTsSrc.c:562 ea=0x43b8c8 */
int twc_ts_src_mpe_udp_ph(struct TwcTsPktHandler_s * self_, unsigned char * p);  /* ../I2jGstLib/TwcTsSrc.c:482 ea=0x43b904 */
void twc_ts_src_route_pids(TwcTsSrc * self, int bgnPid, int endPid, int pidUse, int prm);  /* ../I2jGstLib/TwcTsSrc.c:1086 ea=0x43d970 */
void twc_ts_src_set_property(GObject * object, guint prop_id, const GValue * value, GParamSpec * pspec);  /* ../I2jGstLib/TwcTsSrc.c:813 ea=0x43d2f4 */
gboolean twc_ts_src_start(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcTsSrc.c:954 ea=0x43cab4 */
gboolean twc_ts_src_stop(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcTsSrc.c:969 ea=0x43c9e8 */
gboolean twc_ts_src_unlock(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcTsSrc.c:983 ea=0x43c948 */
gboolean twc_ts_src_unlock_stop(GstBaseSrc * bsrc);  /* ../I2jGstLib/TwcTsSrc.c:994 ea=0x43c5f0 */

#endif /* I2J_RECON_TWCTSSRC_H */

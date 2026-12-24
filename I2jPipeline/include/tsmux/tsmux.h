/* tsmux.h -- interface of the MPEG-TS muxer core
 * ../I2jGstLib/mpegtsmux/tsmux/tsmux.h (TWC fork of gst-plugins-bad
 * mpegtsmux/tsmux).  The header itself was not recovered; everything here is
 * DWARF-derived from I2JPipeline.exe:
 *   types  TsMux (tsmux.h:166, 8560 B), TsMuxProgram (:138), TsMuxSection
 *          (:121), TsMuxOutBuf (:115, anon struct :110), TsMuxDpiPids (:135),
 *          TsMuxWriteFunc (:118), TsMuxAllocFunc (:119) and the
 *          tsmuxcommon.h types live in the shared umbrella TwcDwarfTypes.h
 *          (single definition site of every DWARF type);
 *   protos DW_TAG_subprogram of the tsmux.c CU (decl_file:line below,
 *          entry address in the HD build).
 * Layout as in the original tree: tsmux.h includes tsmuxstream.h (the CU line
 * tables of tsmux.c / mpegtsmux*.c list tsmuxcommon.h, tsmux.h, tsmuxstream.h).
 */
#ifndef __TSMUX_H__
#define __TSMUX_H__

#include <glib.h>
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */
#include "tsmuxcommon.h"     /* as upstream tsmux.h:85 */
#include "tsmuxstream.h"

/* Upstream 1.0.7 tsmux.h constants (not in DWARF).  Values checked against
 * the binary: es_info_buf[4095] / TsMuxSection.data[4096] (DWARF), PID_AUTO
 * 0xFFFF and the 0x1FFF mask in tsmux_create_stream (0x4298e0), ES PIDs from
 * 0x40 (tsmux_new 0x4293c4).
 * TWC: the first PMT PID is 0x10 (tsmux_new stores next_pmt_pid = 16;
 * upstream 0x0020). */
#define TSMUX_MAX_ES_INFO_LENGTH ((1 << 12) - 1)
#define TSMUX_MAX_SECTION_LENGTH (4096)

#define TSMUX_PID_AUTO ((guint16)-1)

#define TSMUX_START_PROGRAM_ID 0x0001
#define TSMUX_START_PMT_PID 0x0010
#define TSMUX_START_ES_PID 0x0040

/* ---- public API (../I2jGstLib/mpegtsmux/tsmux/tsmux.c) ---- */
TsMux *tsmux_new(void);                                                         /* :129 ea=0x4293c4 */
void tsmux_set_write_func(TsMux *mux, TsMuxWriteFunc func, void *user_data);    /* :158 ea=0x42941c */
void tsmux_set_alloc_func(TsMux *mux, TsMuxAllocFunc func, void *user_data);    /* :177 ea=0x42945c */
void tsmux_set_pat_interval(TsMux *mux, guint freq);                            /* :197 ea=0x42949c */
guint tsmux_get_pat_interval(TsMux *mux);                                       /* :213 ea=0x4294d8 */
void tsmux_free(TsMux *mux);                                                    /* :228 ea=0x429514 */
TsMuxProgram *tsmux_program_new(TsMux *mux);                                    /* :263 ea=0x4295fc */
void tsmux_set_pmt_interval(TsMuxProgram *program, guint freq);                 /* :304 ea=0x4296f4 */
guint tsmux_get_pmt_interval(TsMuxProgram *program);                            /* :320 ea=0x429730 */
void tsmux_program_add_stream(TsMuxProgram *program, TsMuxStream *stream);      /* :335 ea=0x42976c */
void tsmux_program_set_pcr_stream(TsMuxProgram *program, TsMuxStream *stream);  /* :354 ea=0x4297f8 */
guint16 tsmux_get_new_pid(TsMux *mux);                                          /* :379 ea=0x429868 */
TsMuxStream *tsmux_create_stream(TsMux *mux, TsMuxStreamType stream_type, guint16 pid);  /* :406 ea=0x4298e0 */
TsMuxStream *tsmux_find_stream(TsMux *mux, guint16 pid);                        /* :441 ea=0x4299c0 */
gboolean tsmux_write_stream_packet(TsMux *mux, TsMuxStream *stream, gint64 time_ns, gboolean psi_only);  /* :742 ea=0x429a24 */
void tsmux_program_free(TsMuxProgram *program);                                 /* :977 ea=0x42a8c4 */

#endif /* __TSMUX_H__ */

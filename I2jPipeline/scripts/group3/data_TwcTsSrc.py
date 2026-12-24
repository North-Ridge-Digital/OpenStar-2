# -*- coding: utf-8 -*-
# Hand-written refinement content for ../I2jGstLib/TwcTsSrc.c  (GROUP 3)

FILE = "TwcTsSrc.c"
CU = "../I2jGstLib/TwcTsSrc.c"

SRC_HEADER = r"""/* ===========================================================================
 * TwcTsSrc.c -- 'twctssrc' GStreamer element: UDP/multicast TS ingest source
 *
 * Purpose in the pipeline
 * -----------------------
 * The transport-stream front end of the I2J pipeline: receives 1316-byte
 * (7 x 188) UDP bursts of MPEG-2 TS from the appliance's multicast feeds,
 * checks continuity counters, routes every PID through a 8192-entry handler
 * table (pid_lut) and emits 1316-byte buffers downstream (GstPushSrc).
 * Besides the demux handler (ph_demux, which batches packets into one output
 * buffer), data PIDs can be handed to TwcTsPhMpeUdp handlers that reassemble
 * MPE/UDP datagrams ("Star Data", see TwcTsMpeUdp/TwcTsMpeTx) with an
 * optional pcap tap for Wireshark.  TwcTsCcChecker provides the per-PID
 * continuity statistics; the 'debug-str' property is the runtime command
 * channel.
 *
 * ELEMENT / PROPERTY INVENTORY (reconstructed contract)
 * -----------------------------------------------------
 * Element "twctssrc" (GType "TwcTsSrc", GstPushSrc subclass; class size 432,
 * instance size 2000).  Registered by twc_ts_src_install via
 * gst_plugin_register_static(version "0.0.1", package "LGPL", origin
 * "http://weather.com/") and tssrc_init via gst_element_register.
 * Metadata (gst_element_class_set_static_metadata):
 *   long name  : "TS source"
 *   class      : "TS Source"
 *   description: "Source Element for Transport Stream"
 *   author     : "Michael Rubinstein"
 * Pads: one static src pad template (srctemplate_0; contents in .data).
 * Properties (id: name, type, flags 227 unless noted):
 *   1  "port"           int     "Port" -- "The port to receive the packets
 *                               from, 0=allocate"   [0..0xFFFF, default 1234]
 *   2  "multicast-group" string "Multicast Group" -- "The Address of
 *                               multicast group to join"  ["0.0.0.0"]
 *   3  "multicast-iface" string "Multicast Interface" -- "The network
 *                               interface on which to join the multicast
 *                               group"  [NULL]
 *   4  "multicast-src"  string  "Multicast Source IP" -- "The sender of the
 *                               multicast"  [NULL]  (selects
 *                               MCAST_JOIN_SOURCE_GROUP vs IP_ADD_MEMBERSHIP)
 *   5  "uri"            string  "URI in the form of
 *                               udp://multicast_group:port"
 *                               ["udp://0.0.0.0:1234"]  (name/nick strings
 *                               live in .rodata -- INFERRED "uri"/"URI")
 *   6  "buffer-size"    int     "Buffer Size" -- "Size of the kernel receive
 *                               buffer in bytes, 0=default"  [0..INT_MAX, 0]
 *   7  "timeout"        guint64 "Timeout" -- "Post a message after timeout
 *                               nanoseconds (0 = disabled)"  [0..G_MAXUINT64,
 *                               G_MAXUINT64]  (uint64 args smeared in export)
 *   8  "auto-multicast" boolean "Auto Multicast" -- "Automatically join/leave
 *                               multicast groups"  [TRUE]
 *   9  "reuse"          boolean "Reuse" -- "Enable reuse of the port"  [TRUE]
 *  10  "kill-packets"   guint   "Kill Packets" -- "Simulate packet loss"
 *                               [0]  (runtime drop counter)
 *  11  "debug-str"      string  "debug command"  (PROP_DEBUG_STR, flags 2):
 *                               command line executed on set --
 *                                 "dump"             multicast config +
 *                                                    CC/MPE stats dump
 *                                 "deststats <0|1>"  TwcTsMpeTx dest stats
 *                                 "wireshark [file.pcap]"  toggle pcap tap
 *                                 (default file "wireshark.pcap")
 * GObject/BaseSrc vfunc slots installed in twc_ts_src_class_intern_init:
 *   GObjectClass set_property/get_property/finalize (+12/+16/+24),
 *   GstBaseSrcClass start/stop/unlock/unlock_stop (+268/+272/+296/+300),
 *   GstPushSrcClass create (+404).
 *
 * Key data structures
 * -------------------
 * - TwcTsSrc (../I2jGstLib/TwcTsSrc.h:73, size 2000): socket config (host/
 *   port/multi_iface/multi_src/buffer_size/auto_multicast/reuse/timeout/
 *   uri), sock + the 1316-byte rx_buf and rx_pos/stop, pid_lut[8192] of
 *   TwcTsPktHandler_s*, the embedded TwcTsPhDemux ph_demux, the TwcTsPhMpeUdp
 *   handler list + TwcTsMpeTx mpe_tx + TwcTsMpePcapTx pcap_tx and the
 *   TwcTsCcChecker + numTpInBuffers/numTpInBits stats.
 * - TwcTsPktHandler_s (:34, size 8): {handle_pkt(self, ts_pkt), destroy(self)}
 *   vtable -- every pid_lut entry is one of twc_ts_src_discard, ph_demux or a
 *   TwcTsPhMpeUdp.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcTsSrc.c   Funcs: 24 @ 0x0043b8bc .. 0x0043da8b
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/"""

INCLUDES = [
    '#include "TwcTsSrc.h"',
    "#include <windows.h>",
    "#include <winsock2.h>",
    "#include <ws2tcpip.h>",
    "#include <stdio.h>",
    "#include <string.h>",
    "#include <stdlib.h>",
    "#include <glib.h>",
    "#include <gst/gst.h>",
    '#include "TwcTsCcChecker.h"',
    '#include "TwcTsMpe.h"',
]

SRC_PRELUDE = r"""/* File-scope statics (IDA data symbols). */
extern guint __gst_debug_min;
void _gst_debug_dump_mem(void);
int _gst_element_error_printf(const char *fmt, ...);
static GstDebugCategory *twctssrc_debug;               /* "twctssrc" */
static GType g_define_type_id__volatile_46085;         /* G_DEFINE_TYPE_ONCE */
static gpointer parent_class_8;                        /* cached parent class */
static GstStaticPadTemplate srctemplate_0;             /* the src pad template
                                                        * (contents in .data) */
static guint32 dummy0_46401;                           /* stat sink */
static TwcTsPktHandler_s twc_ts_src_discard;           /* {twc_ts_src_discard_ph,
                                                        *  twc_ts_src_discard_
                                                        *  destroy} (INFERRED
                                                        *  from use) */"""

H_INTRO = r"""/* ===========================================================================
 * TwcTsSrc.h -- reconstructed interface of ../I2jGstLib/TwcTsSrc.c
 *
 * 'twctssrc' UDP/multicast MPEG-2 TS source element (GstPushSrc) with a
 * per-PID packet-handler table, MPE/UDP data extraction and CC statistics.
 * Types reconstructed from .debug_info (original ../I2jGstLib/TwcTsSrc.h not
 * recovered; +off = DWARF member offset).
 * ===========================================================================*/"""

H_INCLUDES = [
    "#include <glib.h>",
    "#include <gst/gst.h>",
    '#include "TwcTsCcChecker.h"',
    '#include "TwcTsMpe.h"',
]

SUMMARIES = {
    "twc_ts_src_discard_ph":
        "Null packet-handler: drop the TS packet (returns 0 = keep scanning).",
    "twc_ts_src_discard_destroy":
        "No-op destroy for the shared discard handler.",
    "twc_ts_src_dmx_destroy":
        "No-op destroy for the embedded ph_demux handler.",
    "twc_ts_src_mpe_udp_destroy":
        "Destroy one MPE/UDP data handler: tear down its TwcTsMpeUdp, stop the "
        "shared TwcTsMpeTx when the last data PID is removed and free the "
        "handler.",
    "twc_ts_src_mpe_udp_ph":
        "Packet handler of one data PID: feed the TS packet to TwcTsMpeUdp "
        "(MPE section reassembly) and forward completed UDP datagrams to the "
        "TwcTsMpeTx output and, when enabled, the pcap tap.",
    "twc_ts_src_class_intern_init":
        "G_DEFINE_TYPE intern-init with class_init inlined: cache the parent "
        "class, install GObject set/get_property + finalize, the 11 properties "
        "(see the inventory above), the src pad template, element metadata "
        "and the GstBaseSrc/GstPushSrc vfuncs start/stop/unlock/unlock_stop/"
        "create.",
    "twc_ts_src_dmx_ph":
        "Demux packet handler: copy TS packets into one 1316-byte GstBuffer "
        "from the 'TwcTsDmxPool' pool (7 packets, allocated/mapped lazily), "
        "stamp PTS/DTS from the pipeline clock and hand it upstream (returns 1 "
        "= buffer ready) on a unit start or when full.",
    "twc_ts_sock_open":
        "Open the UDP receive socket: WS2 startup, SO_RCVBUF/SO_REUSEADDR per "
        "properties, bind 0.0.0.0:port and IGMP-join the multicast group "
        "(MCAST_JOIN_SOURCE_GROUP when multicast-src is set, plain "
        "IP_ADD_MEMBERSHIP otherwise).",
    "twc_ts_src_create":
        "GstPushSrc create vfunc: recv 7-packet bursts into rx_buf, verify the "
        "0x47 sync byte and continuity counters (TwcTsCcChecker cc_errs/"
        "ts_pkts/num_cc_errs), honor the kill-packets drop counter and "
        "dispatch each non-null PID through pid_lut; ph_demux produces one "
        "output buffer at a time.",
    "twc_ts_src_unlock_stop":
        "GstBaseSrc unlock_stop vfunc: only the type-check cast survives in "
        "the export (the recv loop polls self->stop; see twc_ts_src_stop).",
    "tssrc_init":
        "Plugin init: create the 'twctssrc' debug category and register the "
        "TwcTsSrc element as 'twctssrc'.",
    "twc_ts_src_get_property":
        "GObject get_property for ids 1..10 (port/host/multi_iface/multi_src/"
        "uri/buffer-size/timeout/auto-multicast/reuse/kill-packets).",
    "twc_ts_src_unlock":
        "GstBaseSrc unlock vfunc: type-check cast only in the export (as "
        "twc_ts_src_unlock_stop).",
    "twc_ts_src_stop":
        "stop vfunc: set the stop flag and close the UDP socket.",
    "twc_ts_src_start":
        "start vfunc: clear the stop flag, force rx_pos to 'burst empty' and "
        "open the UDP socket via twc_ts_sock_open.",
    "twc_ts_src_finalize":
        "Free pid_lut and the TwcTsCcChecker, then chain up to the parent "
        "finalize.",
    "twc_ts_src_init":
        "Instance init: default udp://0.0.0.0:1234 config, GST_FORMAT_TIME + "
        "live source, build the 8192-entry pid_lut (all -> discard, PIDs "
        "0..0x1FFE -> ph_demux), wire the embedded ph_demux handler and "
        "allocate the TwcTsCcChecker.",
    "twc_ts_src_get_type":
        "G_DEFINE_TYPE_ONCE boilerplate registering 'TwcTsSrc' deriving from "
        "gst_push_src_get_type() (class 432 / instance 2000).",
    "twc_ts_src_install_udp_data_pid":
        "Register one MPE/UDP data PID: build its TwcTsPhMpeUdp handler (1500-"
        "byte datagrams, optional TwcTsMpeFilter list), start the shared "
        "TwcTsMpeTx (30000 bps) on the first PID and chain the handler into "
        "mpe_handlers and pid_lut[pid].",
    "gst_udp_parse_uri":
        "Parse 'udp://[user@]host[:port]' (IPv4 and bracketed IPv6) into "
        "host/port; logs and returns FALSE on malformed URIs.",
    "twc_ts_src_set_property":
        "GObject set_property for ids 1..10 (socket config + uri rebuild); "
        "id 11 (debug-str) splits 'cmd [arg]' and runs 'dump' / 'deststats "
        "<0|1>' / 'wireshark [file.pcap]'.",
    "twc_ts_src_route_pids":
        "Point pid_lut[bgnPid..endPid] at ph_demux (pidUse == 1) or the "
        "discard handler, destroying whatever handler was installed.",
    "twc_ts_src_get_stats_ptr":
        "Return & of one health stat (TsInBits/TsInBuffs/TsInCcErrors/"
        "TsdBitsGoodTx/TsdNumGoodTx) or the dummy sink.",
    "twc_ts_src_install":
        "Register 'twctssrc' as a static plugin (v0.0.1, LGPL, 'Twc', "
        "http://weather.com/).",
}

EDITS = [
    # ---- class_intern_init: name the vfunc slots + property table ----
    ("""  parent_class_8 = (gpointer)g_type_class_peek_parent(klass);
  *((_DWORD *)klass + 3) = twc_ts_src_set_property;
  *((_DWORD *)klass + 4) = twc_ts_src_get_property;
  *((_DWORD *)klass + 6) = twc_ts_src_finalize;""",
     """  parent_class_8 = (gpointer)g_type_class_peek_parent(klass);
  /* GObjectClass vfuncs (+12 set_property, +16 get_property, +24 finalize): */
  *((_DWORD *)klass + 3) = twc_ts_src_set_property;
  *((_DWORD *)klass + 4) = twc_ts_src_get_property;
  *((_DWORD *)klass + 6) = twc_ts_src_finalize;"""),
    ("""  v6 = g_param_spec_string(
         &unk_49D10E,
         &off_49D10A,
         "URI in the form of udp://multicast_group:port",
         "udp://0.0.0.0:1234",
         227);""",
     """  /* name/nick live in .rodata (INFERRED: "uri" / "URI") */
  v6 = g_param_spec_string(
         &unk_49D10E,
         &off_49D10A,
         "URI in the form of udp://multicast_group:port",
         "udp://0.0.0.0:1234",
         227);"""),
    ("""  *((_DWORD *)klass + 67) = twc_ts_src_start;
  *((_DWORD *)klass + 68) = twc_ts_src_stop;
  *((_DWORD *)klass + 74) = twc_ts_src_unlock;
  *((_DWORD *)klass + 75) = twc_ts_src_unlock_stop;
  *((_DWORD *)klass + 101) = twc_ts_src_create;""",
     """  /* GstBaseSrcClass start/stop (+268/+272), unlock/unlock_stop
   * (+296/+300), GstPushSrcClass create (+404): */
  *((_DWORD *)klass + 67) = twc_ts_src_start;
  *((_DWORD *)klass + 68) = twc_ts_src_stop;
  *((_DWORD *)klass + 74) = twc_ts_src_unlock;
  *((_DWORD *)klass + 75) = twc_ts_src_unlock_stop;
  *((_DWORD *)klass + 101) = twc_ts_src_create;"""),

    # ---- twc_ts_src_create: typed rewrite of the ingest loop ----
    (r"""  int v2; // eax
  int v3; // edi
  int v4; // esi
  int v5; // eax
  int v6; // ebp
  unsigned __int16 v7; // ax
  _DWORD *v8; // ecx
  int v9; // edx
  int v11; // eax
  int v12; // ebx
  int type; // eax
  int v14; // eax
  int (__cdecl **s)(_DWORD, int); // [esp+0h] [ebp-5Ch]
  char v16; // [esp+20h] [ebp-3Ch]
  char v17; // [esp+37h] [ebp-25h]
  char v18; // [esp+37h] [ebp-25h]
  char *buf; // [esp+3Ch] [ebp-20h]

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v12 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v14 = g_type_register_static_simple(type, v12, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v14);
  }
  g_type_check_instance_cast((TwcOutMgr *)psrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v3 = v2;
  buf = (char *)(v2 + 544);
  v4 = *(_DWORD *)(v2 + 520);
LABEL_3:
  if ( *(_DWORD *)(v3 + 524) == 0 )
  {
    while ( v4 > 6 )
    {
      v11 = recv(*(_DWORD *)(v3 + 512), buf, 1316, 0);
      if ( v11 > 0 )
      {
        ++*(_DWORD *)(v3 + 1988);
        *(_DWORD *)(v3 + 1992) += 10528;
        v5 = 0;
        v4 = 0;
        goto LABEL_6;
      }
      if ( __gst_debug_min != 0 && &__gst_debug_min != (_UNKNOWN *)1 )
        gst_debug_log(twctssrc_debug, 2, "../I2jGstLib/TwcTsSrc.c", "twc_ts_src_create", 633, 0, "recv err %d\n", v11);
      Sleep(0x64u);
      if ( *(_DWORD *)(v3 + 524) != 0 )
        return GST_FLOW_ERROR;
    }
    v5 = 188 * v4;
LABEL_6:
    v6 = v3 + v5 + 544;
    while ( 1 )
    {
      if ( *(_BYTE *)v6 == 71 )
      {
        v7 = _byteswap_ushort(*(_WORD *)(v6 + 1)) & 0x1FFF;
        v8 = *(_DWORD **)(v3 + 1984);
        v17 = *(_BYTE *)(v6 + 3);
        if ( v7 != 0x1FFF )
        {
          v16 = *((_BYTE *)v8 + (__int16)v7 + 4);
          if ( (v17 & 0x10) != 0 )
          {
            v18 = v17 & 0xF;
            if ( v18 != ((v16 + 1) & 0xF) && v16 >= 0 )
            {
              ++v8[(__int16)v7 + 2049];
              if ( *(_BYTE *)(v6 + 4) != 0 && *(_BYTE *)(v6 + 5) != 0xFC )
                ++*v8;
            }
            *((_BYTE *)v8 + (__int16)v7 + 4) = v18;
          }
        }
        ++v8[(__int16)v7 + 10241];
        v9 = *(_DWORD *)(v3 + 504);
        if ( v9 != 0 )
        {
          *(_DWORD *)(v3 + 504) = v9 - 1;
        }
        else if ( v7 != 0x1FFF )
        {
          s = *(int (__cdecl ***)(_DWORD, int))(*(_DWORD *)(v3 + 516) + 4 * v7);
          if ( (*s)(s, v6) != 0 )
          {
            *outbuf = *(GstBuffer **)(v3 + 1872);
            *(_DWORD *)(v3 + 520) = v4 + 1;
            return GST_FLOW_OK;
          }
        }
      }
      ++v4;
      v6 += 188;
      if ( v4 == 7 )
        goto LABEL_3;
    }
  }
  return GST_FLOW_ERROR;""",
     r"""  TwcTsSrc *self;
  int rxPos;              /* was v3/v4: packet index inside the burst */
  int pktIx;              /* was v5 */
  guint8 *pkt;            /* was v6: current 188-byte TS packet */
  guint16 pid;            /* was v7 */
  TwcTsCcChecker *cc;     /* was v8 */
  gint8 lastCc;           /* was v16 */
  guint8 ccByte;          /* was v17 */
  guint8 cc4;             /* was v18: the packet's 4-bit continuity counter */
  int killCnt;            /* was v9 */
  int v11, v12;
  int type;
  TwcTsPktHandler_s *ph;  /* was s */
  char *buf;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v12 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    g_once_init_leave(&g_define_type_id__volatile_46085,
                      g_type_register_static_simple(type, v12, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0));
  }
  /* INFERRED (marked): G_TYPE_CHECK_INSTANCE_CAST(psrc, twc_ts_src_get_type(),
   * TwcTsSrc); Hex-Rays dropped the cast-result assignment that defined v2. */
  self = (TwcTsSrc *)g_type_check_instance_cast((TwcOutMgr *)psrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  buf = (char *)self->rx_buf;
  rxPos = self->rx_pos;
LABEL_3:
  if ( self->stop == 0 )
  {
    while ( rxPos > 6 )   /* burst empty: recv a fresh 7-packet (1316 B) read */
    {
      v11 = recv(self->sock, buf, 1316, 0);
      if ( v11 > 0 )
      {
        ++self->numTpInBuffers;
        self->numTpInBits += 10528;   /* 1316 bytes = 7 * 188-byte TS packets */
        pktIx = 0;
        rxPos = 0;
        goto LABEL_6;
      }
      if ( __gst_debug_min != 0 && &__gst_debug_min != (_UNKNOWN *)1 )
        gst_debug_log(twctssrc_debug, 2, "../I2jGstLib/TwcTsSrc.c", "twc_ts_src_create", 633, 0, "recv err %d\n", v11);
      Sleep(0x64u);      /* recv error: back off 100 ms */
      if ( self->stop != 0 )
        return GST_FLOW_ERROR;
    }
    pktIx = 188 * rxPos;
LABEL_6:
    pkt = &self->rx_buf[pktIx];
    while ( 1 )
    {
      if ( *pkt == 71 )   /* 0x47: MPEG-2 TS sync byte */
      {
        pid = _byteswap_ushort(*(_WORD *)(pkt + 1)) & 0x1FFF;
        cc = self->tsCcChecker;
        ccByte = pkt[3];
        if ( pid != 0x1FFF )   /* null packets skip the CC accounting */
        {
          lastCc = cc->cc_last[pid];
          if ( (ccByte & 0x10) != 0 )   /* adaptation_field_control: CC valid */
          {
            cc4 = ccByte & 0xF;
            if ( cc4 != ((lastCc + 1) & 0xF) && lastCc >= 0 )
            {
              ++cc->cc_errs[pid];
              if ( pkt[4] != 0 && pkt[5] != 0xFC )
                ++cc->num_cc_errs;
            }
            cc->cc_last[pid] = cc4;
          }
        }
        ++cc->ts_pkts[pid];
        killCnt = self->kill_packets;
        if ( killCnt != 0 )
        {
          self->kill_packets = killCnt - 1;   /* kill-packets: drop N packets */
        }
        else if ( pid != 0x1FFF )
        {
          ph = self->pid_lut[pid];
          if ( ph->handle_pkt(ph, pkt) != 0 )
          {
            *outbuf = self->ph_demux.dmx_buf;   /* handler produced a buffer */
            self->rx_pos = rxPos + 1;
            return GST_FLOW_OK;
          }
        }
      }
      ++rxPos;
      pkt += 188;
      if ( rxPos == 7 )
        goto LABEL_3;
    }
  }
  return GST_FLOW_ERROR;"""),

    # ---- lost G_TYPE_CHECK_INSTANCE_CAST assignments elsewhere ----
    ("""  g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v1->stop = 0;""",
     """  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v1) */
  v1 = (TwcTsSrc *)g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v1->stop = 0;"""),
    ("""  g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v2 = v1;""",
     """  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v1) */
  v1 = g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v2 = v1;"""),
    ("""  g_type_check_instance_cast((TwcOutMgr *)gobject, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v2 = v1;""",
     """  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v1) */
  v1 = g_type_check_instance_cast((TwcOutMgr *)gobject, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v2 = v1;"""),
    ("""  g_type_check_instance_cast((TwcOutMgr *)object, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v5 = v4;""",
     """  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v4) */
  v4 = g_type_check_instance_cast((TwcOutMgr *)object, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v5 = v4;"""),
    ("""  g_type_check_instance_cast((TwcOutMgr *)object, (TwcCcQueue *)g_define_type_id__volatile_46085);
  switch ( prop_id )""",
     """  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v4) */
  v4 = g_type_check_instance_cast((TwcOutMgr *)object, (TwcCcQueue *)g_define_type_id__volatile_46085);
  switch ( prop_id )"""),

    # ---- debug-str command parsing note ----
    ("""    case 0xBu:
      v8 = g_value_get_string(value);
      v9 = (TwcPrcMgr *)g_strdup(v8);
      Buffer = (const char *)v9;
      if ( LOBYTE(v9->pipeline) == 0 )
        goto LABEL_10;
      if ( LOBYTE(v9->pipeline) == 32 )
        goto LABEL_17;
      break;""",
     """    case 0xBu:   /* PROP_DEBUG_STR: 'cmd [arg]' debug command line */
      v8 = g_value_get_string(value);
      v9 = (TwcPrcMgr *)g_strdup(v8);
      Buffer = (const char *)v9;
      if ( LOBYTE(v9->pipeline) == 0 )   /* empty command */
        goto LABEL_10;
      if ( LOBYTE(v9->pipeline) == 32 )  /* leading space: arg follows */
        goto LABEL_17;
      break;"""),

    # ---- install: name the plugin metadata fields ----
    ("""  if ( gst_plugin_register_static(
         1,
         0,
         "twctssrc",
         "Source Element for Transport Stream",
         tssrc_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )""",
     """  /* gst_plugin_register_static(rank, version-of-API, name, description,
   * init, plugin version, license, source package, origin, ...) */
  if ( gst_plugin_register_static(
         1,
         0,
         "twctssrc",
         "Source Element for Transport Stream",
         tssrc_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )"""),
]

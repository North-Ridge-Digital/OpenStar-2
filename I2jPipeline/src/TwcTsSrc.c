/* ===========================================================================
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
 *                               multicast"  [NULL]  (selects the
 *                               source-specific join: Winsock IPPROTO_IP
 *                               option 15 IP_ADD_SOURCE_MEMBERSHIP with
 *                               ip_mreq_source {group, source, iface},
 *                               instead of option 12 IP_ADD_MEMBERSHIP with
 *                               ip_mreq {group, iface})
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
 *   struct TwcTsPktHandler_s*, the embedded TwcTsPhDemux ph_demux, the TwcTsPhMpeUdp
 *   handler list + TwcTsMpeTx mpe_tx + TwcTsMpePcapTx pcap_tx and the
 *   TwcTsCcChecker + numTpInBuffers/numTpInBits stats.
 * - struct TwcTsPktHandler_s (:34, size 8): {handle_pkt(self, ts_pkt), destroy(self)}
 *   vtable -- every pid_lut entry is one of twc_ts_src_discard, ph_demux or a
 *   TwcTsPhMpeUdp.
 *
 * Traceability
 * ------------
 * Binary : I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0, base 0x400000)
 * CU     : ../I2jGstLib/TwcTsSrc.c   Funcs: 24 @ 0x0043b8bc .. 0x0043da8b
 * Each function keeps address + original source line + DWARF DIE locator.
 * ===========================================================================*/

#include "TwcTsSrc.h"
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <glib.h>
#include <gst/gst.h>
#include "TwcTsCcChecker.h"
#include "TwcTsMpe.h"

/* File-scope statics (IDA data symbols). */
static GstDebugCategory *twctssrc_debug;               /* "twctssrc" */
static GType g_define_type_id__volatile_46085;         /* G_DEFINE_TYPE_ONCE */
static gpointer parent_class_8;                        /* cached parent class */
/* srctemplate (TwcTsSrc.c:18, .data 0x48d940) */
static GstStaticPadTemplate srctemplate_0 = GST_STATIC_PAD_TEMPLATE("src", GST_PAD_SRC, GST_PAD_ALWAYS,
    GST_STATIC_CAPS_ANY);
static guint32 dummy0_46401;                           /* stat sink */
int __cdecl twc_ts_src_discard_ph(struct TwcTsPktHandler_s *self, guint8 *ts_pkt);
void __cdecl twc_ts_src_discard_destroy(struct TwcTsPktHandler_s *self);
/* twc_ts_src_discard (TwcTsSrc.c:82, .data 0x48d920) = { 0x43b8bc, 0x43b8c0 } */
static struct TwcTsPktHandler_s twc_ts_src_discard = {
  twc_ts_src_discard_ph, twc_ts_src_discard_destroy
};

/* twc_ts_src_discard_ph @ 0x43b8bc   [0x0043b8bc .. 0x0043b8bf]
 *   orig ../I2jGstLib/TwcTsSrc.c:73   DWARF .debug_info+0xdb39d
 *   Null packet-handler: drop the TS packet (returns 0 = keep scanning).
 */
int __cdecl twc_ts_src_discard_ph(struct TwcTsPktHandler_s *self, guint8 *ts_pkt)
{
  return 0;
}

/* twc_ts_src_discard_destroy @ 0x43b8c0   [0x0043b8c0 .. 0x0043b8c1]
 *   orig ../I2jGstLib/TwcTsSrc.c:78   DWARF .debug_info+0xdb3eb
 *   No-op destroy for the shared discard handler.
 */
void __cdecl twc_ts_src_discard_destroy(struct TwcTsPktHandler_s *self)
{
  ;
}

/* twc_ts_src_dmx_destroy @ 0x43b8c4   [0x0043b8c4 .. 0x0043b8c5]
 *   orig ../I2jGstLib/TwcTsSrc.c:433   DWARF .debug_info+0xdb429
 *   No-op destroy for the embedded ph_demux handler.
 */
void __cdecl twc_ts_src_dmx_destroy(struct TwcTsPktHandler_s *self)
{
  ;
}

/* twc_ts_src_mpe_udp_destroy @ 0x43b8c8   [0x0043b8c8 .. 0x0043b903]
 *   orig ../I2jGstLib/TwcTsSrc.c:562   DWARF .debug_info+0xdb465
 *   Destroy one MPE/UDP data handler: tear down its TwcTsMpeUdp, stop the
 *     shared TwcTsMpeTx when the last data PID is removed and free the
 *     handler.
 */
void __cdecl twc_ts_src_mpe_udp_destroy(struct TwcTsPktHandler_s *self_)
{
  TwcTsPhMpeUdp *self = (TwcTsPhMpeUdp *)self_;
  TwcTsSrc *src = self->src;

  TwcTsMpeUdp_Destroy(&self->mpe_udp);
  if ( src->num_data_pids-- == 1 )      /* last data PID gone */
    TwcTsMpeTx_Stop(&src->mpe_tx);
  g_free(self);
}

/* twc_ts_src_mpe_udp_ph @ 0x43b904   [0x0043b904 .. 0x0043b971]
 *   orig ../I2jGstLib/TwcTsSrc.c:482   DWARF .debug_info+0xdb4fc
 *   Packet handler of one data PID: feed the TS packet to TwcTsMpeUdp (MPE
 *     section reassembly) and forward completed UDP datagrams to the
 *     TwcTsMpeTx output and, when enabled, the pcap tap.
 */
int __cdecl twc_ts_src_mpe_udp_ph(struct TwcTsPktHandler_s *self_, guint8 *p)
{
  TwcTsPhMpeUdp *self = (TwcTsPhMpeUdp *)self_;
  TwcTsSrc *src = self->src;

  if ( TwcTsMpeUdp_HandlePacket(&self->mpe_udp, p) == 0 )
    return 0;
  TwcTsMpeTx_SendUdp(&src->mpe_tx, &self->mpe_udp, self->pid);
  if ( !src->pcap_enabled )
    return 0;
  TwcTsMpePcapTx_SendUdp(&src->pcap_tx, &self->mpe_udp);
  return 0;
}

/* twc_ts_src_class_intern_init @ 0x43b974   [0x0043b974 .. 0x0043bd77]
 *   orig ../I2jGstLib/TwcTsSrc.c:53   DWARF .debug_info+0xdb647
 *   G_DEFINE_TYPE intern-init with class_init inlined: cache the parent
 *     class, install GObject set/get_property + finalize, the 11 properties
 *     (see the inventory above), the src pad template, element metadata and
 *     the GstBaseSrc/GstPushSrc vfuncs start/stop/unlock/unlock_stop/create.
 */
void __cdecl twc_ts_src_class_intern_init(gpointer klass)
{
  /* Plain (unchecked) class-struct casts for the vfunc stores, checked
   * G_OBJECT_CLASS (g_type_check_class_cast(klass, 80)) where the binary
   * calls it -- before properties 1, 6, 7 and 10. */
  GObjectClass *gobject_class = (GObjectClass *)klass;
  GstElementClass *gstelement_class = (GstElementClass *)klass;
  GstBaseSrcClass *gstbasesrc_class = (GstBaseSrcClass *)klass;
  GstPushSrcClass *gstpushsrc_class = (GstPushSrcClass *)klass;
  const GParamFlags rw = G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS;   /* 227 */

  parent_class_8 = g_type_class_peek_parent(klass);
  gobject_class->set_property = twc_ts_src_set_property;
  gobject_class->get_property = twc_ts_src_get_property;
  gobject_class->finalize = twc_ts_src_finalize;
  g_object_class_install_property(G_OBJECT_CLASS(klass), 1,
    g_param_spec_int("port", "Port", "The port to receive the packets from, 0=allocate", 0, 0xFFFF, 1234, rw));
  g_object_class_install_property(gobject_class, 2,
    g_param_spec_string("multicast-group", "Multicast Group", "The Address of multicast group to join", "0.0.0.0", rw));
  g_object_class_install_property(gobject_class, 3,
    g_param_spec_string("multicast-iface", "Multicast Interface",
                        "The network interface on which to join the multicast group", NULL, rw));
  g_object_class_install_property(gobject_class, 4,
    g_param_spec_string("multicast-src", "Multicast Source IP", "The sender of the multicast", NULL, rw));
  g_object_class_install_property(gobject_class, 5,
    g_param_spec_string("uri", "URI",   /* .rdata 0x49d10e / 0x49d10a */
                        "URI in the form of udp://multicast_group:port", "udp://0.0.0.0:1234", rw));
  g_object_class_install_property(G_OBJECT_CLASS(klass), 6,
    g_param_spec_int("buffer-size", "Buffer Size", "Size of the kernel receive buffer in bytes, 0=default",
                     0, G_MAXINT, 0, rw));
  g_object_class_install_property(G_OBJECT_CLASS(klass), 7,
    g_param_spec_uint64("timeout", "Timeout", "Post a message after timeout nanoseconds (0 = disabled)",
                        0, G_MAXUINT64, 0, rw));
  g_object_class_install_property(gobject_class, 8,
    g_param_spec_boolean("auto-multicast", "Auto Multicast", "Automatically join/leave multicast groups", TRUE, rw));
  g_object_class_install_property(gobject_class, 9,
    g_param_spec_boolean("reuse", "Reuse", "Enable reuse of the port", TRUE, rw));
  g_object_class_install_property(G_OBJECT_CLASS(klass), 10,
    g_param_spec_uint("kill-packets", "Kill Packets", "Simulate packet loss", 0, G_MAXUINT, 0, rw));
  g_object_class_install_property(gobject_class, 11,
    g_param_spec_string("debug-str", "debug-str", "debug command", "" /* 0x49d248 */, G_PARAM_WRITABLE));
  gst_element_class_add_pad_template(gstelement_class, gst_static_pad_template_get(&srctemplate_0));
  gst_element_class_set_static_metadata(gstelement_class,
    "TS source",
    "TS Source",
    "Source Element for Transport Stream",
    "Michael Rubinstein");
  gstbasesrc_class->start = twc_ts_src_start;               /* +268 */
  gstbasesrc_class->stop = twc_ts_src_stop;                 /* +272 */
  gstbasesrc_class->unlock = twc_ts_src_unlock;             /* +296 */
  gstbasesrc_class->unlock_stop = twc_ts_src_unlock_stop;   /* +300 */
  gstpushsrc_class->create = twc_ts_src_create;             /* +404 */
}

/* twc_ts_src_dmx_ph @ 0x43bd78   [0x0043bd78 .. 0x0043bf62]
 *   orig ../I2jGstLib/TwcTsSrc.c:440   DWARF .debug_info+0xdbb8a
 *   Demux packet handler: copy TS packets into one 1316-byte GstBuffer from
 *     the 'TwcTsDmxPool' pool (7 packets, allocated/mapped lazily), stamp
 *     PTS/DTS from the pipeline clock and hand it upstream (returns 1 = buffer
 *     ready) on a unit start or when full.
 */
int __cdecl twc_ts_src_dmx_ph(struct TwcTsPktHandler_s *self_, guint8 *p)
{
  /* Rewritten with the DWARF TwcTsPhDemux layout (Hex-Rays indexed the
   * handler as an array of TwcTsPktHandler_s). */
  TwcTsPhDemux *self = (TwcTsPhDemux *)self_;
  TwcTsSrc *src = self->src;
  guint8 pusi = p[1] & 0x40;                 /* payload_unit_start_indicator */
  GstBuffer *buf;
  GstStructure *config;
  GstAllocationParams params;
  GstClockTime time;

  if ( self->dmx_room == 0 )
  {
    self->dmx_room = 70;                     /* 70 x 188 = 13160-byte buffers */
    buf = NULL;
    if ( src->dmx_bufferPool == NULL )
    {
      src->dmx_bufferPool = gst_buffer_pool_new();
      gst_object_set_name(GST_OBJECT(src->dmx_bufferPool), "TwcTsDmxPool");
      config = gst_buffer_pool_get_config(src->dmx_bufferPool);
      gst_buffer_pool_config_set_params(config, NULL, 13160, 0, 10);
      gst_allocation_params_init(&params);
      params.align = 15;
      params.prefix = 0;
      params.padding = 0;
      params.flags = 0;
      gst_buffer_pool_config_set_allocator(config, NULL, &params);
      gst_buffer_pool_set_config(src->dmx_bufferPool, config);
      gst_buffer_pool_set_active(src->dmx_bufferPool, TRUE);   /* 0x43bf3d: push 1 */
    }
    gst_buffer_pool_acquire_buffer(src->dmx_bufferPool, &buf, NULL);
    self->dmx_buf = buf;
    gst_buffer_map(buf, &self->dmx_map, GST_MAP_WRITE);
    self->dmx_p = self->dmx_map.data;
  }
  memcpy(self->dmx_p, p, 188);
  self->dmx_p += 188;
  if ( --self->dmx_room != 0 && !pusi )
    return 0;
  time = gst_clock_get_time(GST_ELEMENT_CLOCK(src));
  GST_BUFFER_PTS(self->dmx_buf) = time;
  GST_BUFFER_DTS(self->dmx_buf) = time;
  gst_buffer_unmap(self->dmx_buf, &self->dmx_map);
  gst_buffer_set_size(self->dmx_buf, self->dmx_p - self->dmx_map.data);
  self->dmx_room = 0;
  return 1;
}

/* twc_ts_sock_open @ 0x43bf64   [0x0043bf64 .. 0x0043c352]
 *   orig ../I2jGstLib/TwcTsSrc.c:270   DWARF .debug_info+0xdbdbf
 *   Open the UDP receive socket: WS2 startup, SO_RCVBUF/SO_REUSEADDR per
 *     properties, bind 0.0.0.0:port and IGMP-join the multicast group
 *     (IPPROTO_IP option 15 = IP_ADD_SOURCE_MEMBERSHIP, ip_mreq_source
 *     {group, multicast-src, multicast-iface}, when multicast-src is set;
 *     option 12 = IP_ADD_MEMBERSHIP, ip_mreq {group, multicast-iface},
 *     otherwise).  The join happens only when the group's first octet is
 *     224..239 and auto-multicast is TRUE; no TTL / IP_MULTICAST_IF /
 *     loopback option is set on this receive socket.
 *   6.15.1 (0x43d0fc): unchanged.  The Hex-Rays output of both builds is
 *     identical apart from variable names and the 217 -> 226 instruction
 *     growth is the -mstackrealign prologue/ebp frame; the DWARF line table
 *     is identical (TwcTsSrc.c:270..361).  No #if I2J_V615 needed.
 *   ABI (asm): register args twc_ts_sock_open in %eax, self in %eax
 */
gboolean twc_ts_sock_open(TwcTsSrc *self)
{
  SOCKET sock;
  SOCKET v3;
  u_short port;
  int v5;
  u_long v6;
  int v7;
  int Error;
  int v10;
  gchar *s;
  BOOL one[3];
  guint32 mreq_0[2];
  char mreq[4];
  unsigned int v15;
  unsigned int v16;
  struct sockaddr_in addr;
  WSADATA wsaData;

  sock = self->sock;
  if ( sock != -1 )
  {
    closesocket(sock);
    self->sock = -1;
  }
  WSAStartup(0x202u, &wsaData);
  v3 = socket(2, 2, 17);
  self->sock = v3;
  if ( v3 == -1 )
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(twctssrc_debug, 1, "../I2jGstLib/TwcTsSrc.c", "twc_ts_sock_open", 290, 0, "Can't create socket");
    return 0;
  }
  else
  {
    one[0] = self->buffer_size;
    if ( setsockopt(v3, 0xFFFF, 4098, (const char *)one, 4) != 0 && GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(
        twctssrc_debug,
        1,
        "../I2jGstLib/TwcTsSrc.c",
        "twc_ts_sock_open",
        302,
        0,
        "Can't set socket buffer size");
    if ( self->reuse != 0 )
    {
      one[0] = 1;
      if ( setsockopt(self->sock, 0xFFFF, 4, (const char *)one, 4) != 0 && GST_LEVEL_ERROR <= _gst_debug_min )
      {
        Error = WSAGetLastError();
        gst_debug_log(
          twctssrc_debug,
          1,
          "../I2jGstLib/TwcTsSrc.c",
          "twc_ts_sock_open",
          313,
          0,
          "ERROR setsockopt SO_REUSEADDR returned %d.",
          Error);
      }
    }
    port = self->port;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = 2;
    addr.sin_addr.S_un.S_addr = inet_addr("0.0.0.0");
    addr.sin_port = htons(port);
    if ( bind(self->sock, (const struct sockaddr *)&addr, 16) != 0 && GST_LEVEL_ERROR <= _gst_debug_min )
    {
      v5 = WSAGetLastError();
      gst_debug_log(
        twctssrc_debug,
        1,
        "../I2jGstLib/TwcTsSrc.c",
        "twc_ts_sock_open",
        325,
        0,
        "ERROR bind returned %d.",
        v5);
    }
    v6 = inet_addr(self->host);
    if ( (ntohl(v6) >> 24) - 224 <= 0xF && self->auto_multicast != 0 )
    {
      s = self->host;
      if ( self->multi_src != NULL )
      {
        *(guint32 *)mreq = inet_addr(s);
        v16 = inet_addr(self->multi_iface);
        v15 = inet_addr(self->multi_src);
        v7 = setsockopt(self->sock, 0, 15, mreq, 12);
      }
      else
      {
        mreq_0[0] = inet_addr(s);
        mreq_0[1] = inet_addr(self->multi_iface);
        v7 = setsockopt(self->sock, 0, 12, (const char *)mreq_0, 8);
      }
      if ( v7 == -1 && GST_LEVEL_ERROR <= _gst_debug_min )
      {
        v10 = WSAGetLastError();
        gst_debug_log(
          twctssrc_debug,
          1,
          "../I2jGstLib/TwcTsSrc.c",
          "twc_ts_sock_open",
          361,
          0,
          "ERROR mcast join returned %d.",
          v10);
      }
    }
    return 1;
  }
}

/* twc_ts_src_create @ 0x43c354   [0x0043c354 .. 0x0043c5f0]
 *   orig ../I2jGstLib/TwcTsSrc.c:582   DWARF .debug_info+0xdc346
 *   GstPushSrc create vfunc: recv 7-packet bursts into rx_buf, verify the
 *     0x47 sync byte and continuity counters (TwcTsCcChecker
 *     cc_errs/ts_pkts/num_cc_errs), honor the kill-packets drop counter and
 *     dispatch each non-null PID through pid_lut; ph_demux produces one output
 *     buffer at a time.
 */
GstFlowReturn __cdecl twc_ts_src_create(GstPushSrc *psrc, GstBuffer **outbuf)
{
  TwcTsSrc *self;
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
  struct TwcTsPktHandler_s *ph;  /* was s */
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
      if ( GST_LEVEL_WARNING <= _gst_debug_min )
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
        pid = _byteswap_ushort(*(guint16 *)(pkt + 1)) & 0x1FFF;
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
  return GST_FLOW_ERROR;
}

/* twc_ts_src_unlock_stop @ 0x43c5f0   [0x0043c5f0 .. 0x0043c690]
 *   orig ../I2jGstLib/TwcTsSrc.c:994   DWARF .debug_info+0xdc64a
 *   GstBaseSrc unlock_stop vfunc: only the type-check cast survives in the
 *     export (the recv loop polls self->stop; see twc_ts_src_stop).
 */
gboolean __cdecl twc_ts_src_unlock_stop(GstBaseSrc *bsrc)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v2 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v4);
  }
  g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  return 1;
}

/* tssrc_init @ 0x43c690   [0x0043c690 .. 0x0043c768]
 *   orig ../I2jGstLib/TwcTsSrc.c:1153   DWARF .debug_info+0xdc797
 *   Plugin init: create the 'twctssrc' debug category and register the
 *     TwcTsSrc element as 'twctssrc'.
 */
gboolean __cdecl tssrc_init(GstPlugin *plugin)
{
  int v2;
  int type;
  int v4;

  if ( twctssrc_debug == NULL )
    twctssrc_debug = (GstDebugCategory *)_gst_debug_category_new("twctssrc", 0, "Source Element for Transport Stream");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v2 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v4);
  }
  return gst_element_register(plugin, "twctssrc", 0, g_define_type_id__volatile_46085);
}

/* twc_ts_src_get_property @ 0x43c768   [0x0043c768 .. 0x0043c946]
 *   orig ../I2jGstLib/TwcTsSrc.c:897   DWARF .debug_info+0xdc906
 *   GObject get_property for ids 1..10
 *     (port/host/multi_iface/multi_src/uri/buffer-size/timeout/auto-
 *     multicast/reuse/kill-packets).
 */
void __cdecl twc_ts_src_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec)
{
  /* Rewritten from the Hex-Rays offsets against the DWARF TwcTsSrc layout;
   * TWC_TS_SRC(object) = checked cast with the inlined G_DEFINE_TYPE getter. */
  TwcTsSrc *self = (TwcTsSrc *)g_type_check_instance_cast((GTypeInstance *)object, twc_ts_src_get_type());

  switch ( prop_id )
  {
    case 1:  g_value_set_int(value, self->port); break;                   /* +468 */
    case 2:  g_value_set_string(value, self->host); break;                /* +464 */
    case 3:  g_value_set_string(value, self->multi_iface); break;         /* +472 */
    case 4:  g_value_set_string(value, self->multi_src); break;           /* +476 */
    case 5:  g_value_set_string(value, self->uri); break;                 /* +528 */
    case 6:  g_value_set_int(value, self->buffer_size); break;            /* +480 */
    case 7:  g_value_set_uint64(value, self->timeout); break;             /* +496 */
    case 8:  g_value_set_boolean(value, self->auto_multicast); break;     /* +484 */
    case 9:  g_value_set_boolean(value, self->reuse); break;              /* +488 */
    case 10: g_value_set_uint(value, self->kill_packets); break;          /* +504 */
    default:
      /* G_OBJECT_WARN_INVALID_PROPERTY_ID, original G_STRLOC kept */
      g_log(NULL, G_LOG_LEVEL_WARNING,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcTsSrc.c:945", "property", prop_id, pspec->name,
            g_type_name(G_PARAM_SPEC_TYPE(pspec)), g_type_name(G_OBJECT_TYPE(object)));
      break;
  }
}

/* twc_ts_src_unlock @ 0x43c948   [0x0043c948 .. 0x0043c9e8]
 *   orig ../I2jGstLib/TwcTsSrc.c:983   DWARF .debug_info+0xdcb4f
 *   GstBaseSrc unlock vfunc: type-check cast only in the export (as
 *     twc_ts_src_unlock_stop).
 */
gboolean __cdecl twc_ts_src_unlock(GstBaseSrc *bsrc)
{
  int v2;
  int type;
  int v4;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v2 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v4 = g_type_register_static_simple(type, v2, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v4);
  }
  g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  return 1;
}

/* twc_ts_src_stop @ 0x43c9e8   [0x0043c9e8 .. 0x0043cab4]
 *   orig ../I2jGstLib/TwcTsSrc.c:969   DWARF .debug_info+0xdcc97
 *   stop vfunc: set the stop flag and close the UDP socket.
 */
gboolean __cdecl twc_ts_src_stop(GstBaseSrc *bsrc)
{
  int v1;
  int v2;
  SOCKET s;
  int v5;
  int type;
  int v7;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v5 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v7 = g_type_register_static_simple(type, v5, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v7);
  }
  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v1) */
  v1 = g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v2 = v1;
  *(guint32 *)(v1 + 524) = 1;
  s = *(guint32 *)(v1 + 512);
  if ( s != -1 )
  {
    closesocket(s);
    *(guint32 *)(v2 + 512) = -1;
  }
  return 1;
}

/* twc_ts_src_start @ 0x43cab4   [0x0043cab4 .. 0x0043cb6c]
 *   orig ../I2jGstLib/TwcTsSrc.c:954   DWARF .debug_info+0xdce08
 *   start vfunc: clear the stop flag, force rx_pos to 'burst empty' and open
 *     the UDP socket via twc_ts_sock_open.
 */
gboolean __cdecl twc_ts_src_start(GstBaseSrc *bsrc)
{
  TwcTsSrc *v1;
  int v3;
  int type;
  int v5;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v3 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v5 = g_type_register_static_simple(type, v3, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v5);
  }
  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v1) */
  v1 = (TwcTsSrc *)g_type_check_instance_cast((TwcOutMgr *)bsrc, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v1->stop = 0;
  v1->rx_pos = 7;
  twc_ts_sock_open(v1);
  return 1;
}

/* twc_ts_src_finalize @ 0x43cb6c   [0x0043cb6c .. 0x0043cc44]
 *   orig ../I2jGstLib/TwcTsSrc.c:228   DWARF .debug_info+0xdcf60
 *   Free pid_lut and the TwcTsCcChecker, then chain up to the parent
 *     finalize.
 */
void __cdecl twc_ts_src_finalize(GObject *gobject)
{
  int v1;
  int v2;
  int v3;
  int v4;
  int type;
  int v6;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v4 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v6 = g_type_register_static_simple(type, v4, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v6);
  }
  /* INFERRED (marked): cast result was dropped by Hex-Rays (defines v1) */
  v1 = g_type_check_instance_cast((TwcOutMgr *)gobject, (TwcCcQueue *)g_define_type_id__volatile_46085);
  v2 = v1;
  g_free(*(TwcPrcMgr **)(v1 + 516));
  g_free(*(TwcPrcMgr **)(v2 + 1984));
  v3 = g_type_check_class_cast(parent_class_8, 80);
  (*(void (__cdecl **)(GObject *))(v3 + 24))(gobject);
}

/* twc_ts_src_init @ 0x43cc44   [0x0043cc44 .. 0x0043cd86]
 *   orig ../I2jGstLib/TwcTsSrc.c:193   DWARF .debug_info+0xdd161
 *   Instance init: default udp://0.0.0.0:1234 config, GST_FORMAT_TIME + live
 *     source, build the 8192-entry pid_lut (all -> discard, PIDs 0..0x1FFE ->
 *     ph_demux), wire the embedded ph_demux handler and allocate the
 *     TwcTsCcChecker.
 */
void __cdecl twc_ts_src_init(TwcTsSrc *self)
{
  struct TwcTsPktHandler_s **pid_lut;
  int v2;
  struct TwcTsPktHandler_s **v3;
  struct TwcTsPktHandler_s *v4;
  int i;
  struct TwcTsPktHandler_s **v6;
  struct TwcTsPktHandler_s *v7;
  TwcTsCcChecker *v8;

  self->uri = (gchar *)g_strdup_printf("udp://%s:%u", "0.0.0.0", 1234);
  self->host = (gchar *)g_strdup("0.0.0.0");
  self->port = 1234;
  self->multi_iface = (gchar *)g_strdup(0);
  self->buffer_size = 0;
  self->auto_multicast = 1;
  self->reuse = 1;
  self->sock = -1;
  gst_base_src_set_format(self, 3);
  gst_base_src_set_live(self, 1);
  pid_lut = (struct TwcTsPktHandler_s **)g_malloc0(0x8000);
  self->pid_lut = pid_lut;
  v2 = 0;
  while ( 1 )
  {
    v3 = &pid_lut[v2];
    v4 = *v3;
    *v3 = &twc_ts_src_discard;
    if ( v4 != NULL )
      v4->destroy(v4);
    if ( ++v2 == 0x2000 )
      break;
    pid_lut = self->pid_lut;
  }
  self->ph_demux.base.handle_pkt = twc_ts_src_dmx_ph;
  self->ph_demux.base.destroy = twc_ts_src_dmx_destroy;
  self->ph_demux.src = self;
  for ( i = 0; i != 0x1FFF; ++i )
  {
    v6 = &self->pid_lut[i];
    v7 = *v6;
    *v6 = &self->ph_demux.base;
    if ( v7 != NULL )
      v7->destroy(v7);
  }
  v8 = (TwcTsCcChecker *)g_malloc(73732);
  self->tsCcChecker = v8;
  TwcTsCcChecker_Init(v8);
}

/* twc_ts_src_get_type @ 0x43cd88   [0x0043cd88 .. 0x0043ce11]
 *   orig ../I2jGstLib/TwcTsSrc.c:53   DWARF .debug_info+0xdd34c
 *   G_DEFINE_TYPE_ONCE boilerplate registering 'TwcTsSrc' deriving from
 *     gst_push_src_get_type() (class 432 / instance 2000).
 */
GType twc_ts_src_get_type(void)
{
  int v1;
  int type;
  int v3;

  if ( g_atomic_pointer_get(&g_define_type_id__volatile_46085) == 0
    && g_once_init_enter(&g_define_type_id__volatile_46085) != 0 )
  {
    v1 = g_intern_static_string("TwcTsSrc");
    type = gst_push_src_get_type();
    v3 = g_type_register_static_simple(type, v1, 432, twc_ts_src_class_intern_init, 2000, twc_ts_src_init, 0);
    g_once_init_leave(&g_define_type_id__volatile_46085, v3);
  }
  return g_define_type_id__volatile_46085;
}

/* twc_ts_src_install_udp_data_pid @ 0x43ce14   [0x0043ce14 .. 0x0043cf4d]
 *   orig ../I2jGstLib/TwcTsSrc.c:502   DWARF .debug_info+0xdd435
 *   Register one MPE/UDP data PID: build its TwcTsPhMpeUdp handler
 *     (1500-byte datagrams, optional TwcTsMpeFilter list), start the shared
 *     TwcTsMpeTx (30000 bps) on the first PID and chain the handler into
 *     mpe_handlers and pid_lut[pid].
 */
int __cdecl twc_ts_src_install_udp_data_pid(TwcTsSrc *self, int pid, TwcTsMpeFilter *filters, int numFilters)
{
  int num_data_pids;
  TwcTsPhMpeUdp *v6;
  TwcTsPhMpeUdp *mpe_handlers;

  num_data_pids = self->num_data_pids;
  self->num_data_pids = num_data_pids + 1;
  if ( num_data_pids != 0 || (TwcTsMpeTx_Init(&self->mpe_tx, 30000, 0), TwcTsMpeTx_Start(&self->mpe_tx) == 0) )
  {
    v6 = (TwcTsPhMpeUdp *)g_malloc0(152);
    v6->base.handle_pkt = twc_ts_src_mpe_udp_ph;
    v6->base.destroy = twc_ts_src_mpe_udp_destroy;
    v6->src = self;
    v6->pid = pid;
    TwcTsMpeUdp_Init(&v6->mpe_udp, pid, 1500);
    if ( numFilters > 0 )
      TwcTsMpeUdp_SetFilters(&v6->mpe_udp, filters, numFilters);
    mpe_handlers = self->mpe_handlers;
    if ( mpe_handlers != NULL )
    {
      while ( mpe_handlers->next != NULL )
        mpe_handlers = mpe_handlers->next;
      mpe_handlers->next = v6;
    }
    else
    {
      self->mpe_handlers = v6;
    }
    self->pid_lut[pid] = &v6->base;
    return 0;
  }
  else
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(
        twctssrc_debug,
        1,
        "../I2jGstLib/TwcTsSrc.c",
        "twc_ts_src_install_udp_data_pid",
        519,
        self,
        "Can't create output socket");
    return -1;
  }
}

/* gst_udp_parse_uri @ 0x43cf50   [0x0043cf50 .. 0x0043d2f1]
 *   orig ../I2jGstLib/TwcTsSrc.c:1005   DWARF .debug_info+0xdd608
 *   Parse 'udp://[user@]host[:port]' (IPv4 and bracketed IPv6) into
 *     host/port; logs and returns FALSE on malformed URIs.
 */
gboolean __cdecl gst_udp_parse_uri(const gchar *uristr, gchar **host, guint16 *port)
{
  char *protocol;
  const char *location;
  TwcPrcMgr *v6;
  int v7;
  char *Str;
  char *v9;
  char *v10;
  gchar *v11;
  char *v12;
  const char *v13;
  TwcPrcMgr *v14;

  protocol = (char *)gst_uri_get_protocol(uristr);
  if ( protocol == NULL )
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
    {
      gst_debug_log(
        twctssrc_debug,
        1,
        "../I2jGstLib/TwcTsSrc.c",
        "gst_udp_parse_uri",
        1065,
        0,
        "error parsing uri %s: no protocol",
        uristr);
      return 0;
    }
    return 0;
  }
  if ( strcmp(protocol, "udp") != 0 )
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
    {
      v14 = (TwcPrcMgr *)protocol;
      gst_debug_log(
        twctssrc_debug,
        1,
        "../I2jGstLib/TwcTsSrc.c",
        "gst_udp_parse_uri",
        1071,
        0,
        "error parsing uri %s: wrong protocol (%s != udp)",
        uristr,
        protocol);
      g_free(v14);
    }
    else
    {
      g_free((TwcPrcMgr *)protocol);
    }
    return 0;
  }
  g_free((TwcPrcMgr *)protocol);
  location = (const char *)gst_uri_get_location(uristr);
  v6 = (TwcPrcMgr *)location;
  if ( location == NULL )
    return 0;
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twctssrc_debug,
      5,
      "../I2jGstLib/TwcTsSrc.c",
      "gst_udp_parse_uri",
      1023,
      0,
      "got location '%s'",
      location);
  v7 = g_strstr_len(v6, -1, "@");
  if ( v7 != 0 )
    Str = (char *)(v7 + 1);
  else
    Str = (char *)v6;
  if ( *Str != 91 )
  {
    if ( GST_LEVEL_DEBUG <= _gst_debug_min )
      gst_debug_log(
        twctssrc_debug,
        5,
        "../I2jGstLib/TwcTsSrc.c",
        "gst_udp_parse_uri",
        1042,
        0,
        "parse IPV4 address '%s'",
        Str);
    v9 = strrchr(Str, 58);
    v10 = v9;
    if ( v9 != NULL )
      v11 = (gchar *)g_strndup(Str, v9 - Str);
    else
      v11 = (gchar *)g_strdup(Str);
    *host = v11;
    goto LABEL_18;
  }
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(
      twctssrc_debug,
      5,
      "../I2jGstLib/TwcTsSrc.c",
      "gst_udp_parse_uri",
      1034,
      0,
      "parse IPV6 address '%s'",
      Str);
  v12 = strchr(Str, 93);
  v13 = v12;
  if ( v12 == NULL )
  {
    if ( GST_LEVEL_ERROR <= _gst_debug_min )
      gst_debug_log(
        twctssrc_debug,
        1,
        "../I2jGstLib/TwcTsSrc.c",
        "gst_udp_parse_uri",
        1077,
        0,
        "error parsing uri %s",
        uristr);
    g_free((TwcPrcMgr *)Str);
    return 0;
  }
  v11 = (gchar *)g_strndup(Str + 1, v12 - Str - 1);
  *host = v11;
  v10 = strrchr(v13, 58);
LABEL_18:
  if ( GST_LEVEL_DEBUG <= _gst_debug_min )
    gst_debug_log(twctssrc_debug, 5, "../I2jGstLib/TwcTsSrc.c", "gst_udp_parse_uri", 1051, 0, "host set to '%s'", v11);
  if ( v10 != NULL )
    *port = g_ascii_strtoll(v10 + 1, 0, 10);
  else
    *port = 0;
  g_free(v6);
  return 1;
}

/* twc_ts_src_set_property @ 0x43d2f4   [0x0043d2f4 .. 0x0043d970]
 *   orig ../I2jGstLib/TwcTsSrc.c:813   DWARF .debug_info+0xddbd3
 *   GObject set_property for ids 1..10 (socket config + uri rebuild); id 11
 *     (debug-str) splits 'cmd [arg]' and runs 'dump' / 'deststats <0|1>' /
 *     'wireshark [file.pcap]'.
 */
void __cdecl twc_ts_src_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec)
{
  /* Rewritten from the disassembly (0x43d2f4..0x43d970). */
  TwcTsSrc *self = (TwcTsSrc *)g_type_check_instance_cast((GTypeInstance *)object, twc_ts_src_get_type());
  const gchar *str;
  gchar *cmd, *arg, *host;
  guint16 port;
  gboolean enable;
  gchar *txt, *dbg;
  TwcTsPhMpeUdp *h;

  switch ( prop_id )
  {
    case 1:
      self->port = g_value_get_int(value);
      goto rebuild_uri;
    case 2:
      g_free(self->host);
      str = g_value_get_string(value);
      self->host = str != NULL ? g_strdup(str) : g_strdup("0.0.0.0");
rebuild_uri:                                       /* 0x43d4be */
      g_free(self->uri);
      self->uri = g_strdup_printf("udp://%s:%u", self->host, self->port);
      break;
    case 3:
      g_free(self->multi_iface);
      if ( g_value_get_string(value) != NULL )
        self->multi_iface = g_value_dup_string(value);
      else
        self->multi_iface = g_strdup(NULL);
      break;
    case 4:
      g_free(self->multi_src);
      if ( g_value_get_string(value) != NULL )
        self->multi_src = g_value_dup_string(value);
      else
        self->multi_src = NULL;
      break;
    case 5:
      /* twc_ts_set_uri(self, uri, NULL) inlined (../I2jGstLib/TwcTsSrc.c:728) */
      str = g_value_get_string(value);
      if ( gst_udp_parse_uri(str, &host, &port) )
      {
        if ( port == 0xFFFF )
          port = 1234;
        g_free(self->host);
        self->host = host;
        self->port = port;
        g_free(self->uri);
        self->uri = g_strdup(str);
      }
      else
      {
        /* GST_ELEMENT_ERROR(self, RESOURCE, SETTINGS, (NULL),
         *                   ("error parsing uri %s", uri)) -- expanded to keep
         * the original __FILE__/__LINE__ literals. */
        txt = _gst_element_error_printf(NULL);
        dbg = _gst_element_error_printf("error parsing uri %s", str);
        if ( txt != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
          gst_debug_log(twctssrc_debug, GST_LEVEL_WARNING, "../I2jGstLib/TwcTsSrc.c", "twc_ts_set_uri", 728,
                        (GObject *)self, "error: %s", txt);
        if ( dbg != NULL && GST_LEVEL_WARNING <= _gst_debug_min )
          gst_debug_log(twctssrc_debug, GST_LEVEL_WARNING, "../I2jGstLib/TwcTsSrc.c", "twc_ts_set_uri", 728,
                        (GObject *)self, "error: %s", dbg);
        gst_element_message_full(GST_ELEMENT(self), GST_MESSAGE_ERROR, GST_RESOURCE_ERROR,
                                 GST_RESOURCE_ERROR_SETTINGS, txt, dbg,
                                 "../I2jGstLib/TwcTsSrc.c", "twc_ts_set_uri", 728);
        g_set_error_literal(NULL, GST_URI_ERROR, GST_URI_ERROR_BAD_URI, "Could not parse UDP URI");
      }
      break;
    case 6:
      self->buffer_size = g_value_get_int(value);
      break;
    case 7:
      self->timeout = g_value_get_uint64(value);
      break;
    case 8:
      self->auto_multicast = g_value_get_boolean(value);
      break;
    case 9:
      self->reuse = g_value_get_boolean(value);
      break;
    case 10:
      self->kill_packets = g_value_get_uint(value);
      break;
    case 11:   /* debug-str: "cmd [arg]" */
      cmd = g_strdup(g_value_get_string(value));
      for ( arg = cmd; *arg != 0 && *arg != ' '; ++arg )
        ;
      while ( *arg == ' ' )
        *arg++ = 0;
      if ( g_str_equal(cmd, "dump") )
      {
        g_printerr("mc=%s:%d, if=%s, src=%s\n", self->host, self->port, self->multi_iface,
                   self->multi_src != NULL ? self->multi_src : "Not used");
        TwcTsCcChecker_Print(self->tsCcChecker);
        TwcTsCcChecker_Reset(self->tsCcChecker, 1, 1);
        for ( h = self->mpe_handlers; h != NULL; h = h->next )
          TwcTsMpeUdp_Dump(&h->mpe_udp);
        TwcTsMpeTx_Dump(&self->mpe_tx);
      }
      else if ( g_str_equal(cmd, "deststats") )
      {
        enable = TRUE;
        sscanf(arg, "%d", &enable);
        TwcTsMpeTx_DestStatsEnable(&self->mpe_tx, enable);
      }
      else if ( g_str_equal(cmd, "wireshark") )
      {
        if ( self->pcap_enabled )
        {
          self->pcap_enabled = FALSE;
          TwcTsMpePcapTx_Stop(&self->pcap_tx);
          g_printerr("TwcTsSrc: Closed wireshark file\n");
        }
        else
        {
          if ( *arg == 0 )
            arg = "wireshark.pcap";
          TwcTsMpePcapTx_Init(&self->pcap_tx, 0, arg);
          TwcTsMpePcapTx_Start(&self->pcap_tx);
          self->pcap_enabled = TRUE;
          g_printerr("TwcTsSrc: Opened %s\n", self->pcap_tx.fileName);
        }
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
      g_free(cmd);
      break;
    default:
      g_log(NULL, G_LOG_LEVEL_WARNING,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcTsSrc.c:888", "property", prop_id, pspec->name,
            g_type_name(G_PARAM_SPEC_TYPE(pspec)), g_type_name(G_OBJECT_TYPE(object)));
      break;
  }
}

/* twc_ts_src_route_pids @ 0x43d970   [0x0043d970 .. 0x0043d9c8]
 *   orig ../I2jGstLib/TwcTsSrc.c:1086   DWARF .debug_info+0xde3f8
 *   Point pid_lut[bgnPid..endPid] at ph_demux (pidUse == 1) or the discard
 *     handler, destroying whatever handler was installed.
 */
void __cdecl twc_ts_src_route_pids(TwcTsSrc *self, int bgnPid, int endPid, int pidUse, int prm)
{
  int v5;
  TwcTsPhDemux *p_ph_demux;
  int v7;
  struct TwcTsPktHandler_s **v8;
  struct TwcTsPktHandler_s *v9;

  v5 = bgnPid;
  if ( pidUse == 1 )
    p_ph_demux = &self->ph_demux;
  else
    p_ph_demux = (TwcTsPhDemux *)&twc_ts_src_discard;
  if ( bgnPid <= endPid )
  {
    v7 = bgnPid;
    do
    {
      v8 = &self->pid_lut[v7];
      v9 = *v8;
      *v8 = &p_ph_demux->base;
      if ( v9 != NULL )
        v9->destroy(v9);
      ++v5;
      ++v7;
    }
    while ( endPid >= v5 );
  }
}

/* twc_ts_src_get_stats_ptr @ 0x43d9c8   [0x0043d9c8 .. 0x0043da1e]
 *   orig ../I2jGstLib/TwcTsSrc.c:1120   DWARF .debug_info+0xde45c
 *   Return & of one health stat
 *     (TsInBits/TsInBuffs/TsInCcErrors/TsdBitsGoodTx/TsdNumGoodTx) or the
 *     dummy sink.
 */
guint32 *__cdecl twc_ts_src_get_stats_ptr(TwcTsSrc *self, TwcTsSrcStatsIx ix)
{
  guint32 *result;

  switch ( ix )
  {
    case TwcTsSrcStatsIx_TsInBits:
      result = &self->numTpInBits;
      break;
    case TwcTsSrcStatsIx_TsInBuffs:
      result = &self->numTpInBuffers;
      break;
    case TwcTsSrcStatsIx_TsInCcErrors:
      result = &self->tsCcChecker->num_cc_errs;
      break;
    case TwcTsSrcStatsIx_TsdBitsGoodTx:
      result = (guint32 *)&self->mpe_tx.bitsGoodTx;
      break;
    case TwcTsSrcStatsIx_TsdNumGoodTx:
      result = (guint32 *)&self->mpe_tx.numGoodTx;
      break;
    default:
      result = &dummy0_46401;
      break;
  }
  return result;
}

/* twc_ts_src_install @ 0x43da20   [0x0043da20 .. 0x0043da8b]
 *   orig ../I2jGstLib/TwcTsSrc.c:1166   DWARF .debug_info+0xde4c2
 *   Register 'twctssrc' as a static plugin (v0.0.1, LGPL, 'Twc',
 *     http://weather.com/).
 */
void twc_ts_src_install()
{
  /* gst_plugin_register_static(rank, version-of-API, name, description,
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
         "origin") == 0 )
    g_printerr("Failed to install TsSrc\n");
}

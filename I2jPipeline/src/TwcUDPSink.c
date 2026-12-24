/* TwcUDPSink.c
 * ============================================================================
 * "twcudpsink" GStreamer sink -- UDP/multicast MPEG-TS output.
 *
 * Purpose in the pipeline: the last element of the broadcast chain; ships
 * the finished transport stream to the modulator/uplink over UDP or
 * multicast using Winsock2.  See include/TwcUDPSink.h for the full element
 * contract (10 properties, one sink pad from `sinktemplate_0`).
 *
 * Behavior recovered from the code:
 *   - start(): WSAStartup(2.2), UDP socket, SO_SNDBUF = "buffer-size", and
 *     for multicast destinations (first address byte 224..239 -- the
 *     recovered test is (guint8)(b0 + 32) <= 15) IP_MULTICAST_IF and
 *     IP_MULTICAST_TTL.  Failures log "Failed to open UDP socket with error
 *     code: %d" / "Can't set OS buffer len" / "Can't set IF dest to %s,
 *     error=%d." / "Error setting mc ttl".
 *   - render(): first buffer disables GstBaseSink sync (self-pacing), then
 *     per buffer: bounded Sleep loop against the pipeline clock (1..5 ms
 *     steps, 30 tries), lateness bucketing (>3/10/50 ms -> lates1/2/3),
 *     "most late" watermark, per-destination IP_MULTICAST_IF retry, and
 *     sendto() of 1316-byte datagrams (7 TS packets).
 *   - 6.15.1 (render 0x420070, start 0x420b18): unchanged.  render grew
 *     285 -> 299 instructions only through -mstackrealign (realigned ebp
 *     frame, different tail duplication); its DWARF line set, callees and
 *     constants (1316, 30 tries, -3/-10/-50 ms buckets, 10 s log window,
 *     log lines 548/590) are the same as 6.14.1; Hex-Rays output of start,
 *     set/get_property and class init is identical apart from names.
 *
 * RECONSTRUCTION NOTE -- field access: the decompiler renders render()
 * through GstObject puns; the mapping is proven by the "dump" output
 * offsets and the direct-offset code of start/set_property, and is applied
 * below (pun spellings in comments):
 *   starting(+512)/if_not_ready(+516) = "object.last_sync" halves
 *   mcIface(+480) = "object.lock.i[1]"   discard(+484) = "object.name"
 *   sock(+488) = "object.parent"         saddr(+492) = "&object.flags"
 *   last_log(+520) = "object._gst_reserved"
 *   lates1/2/3(+528/+532/+536) = "state_lock.p / i[0] / i[1]"
 *   most_late(+544) = "*(_QWORD *)state_cond.i"
 *   num_sent(+552)/num_err(+556) = "state_cookie"/"target_state"
 * The late buckets are cumulative as recovered: margin <= -50 ms bumps only
 * lates3; (-50,-10) ms bumps lates2 and lates1; [-10,-3) ms bumps lates1.
 *
 * Traceability: binary I2JPipeline.exe, CU ../I2jGstLib/TwcUDPSink.c,
 * 11 functions at 0x0041f3e0..0x0042083b.  Original header: TwcUDPSink.h.
 * ============================================================================
 */

#include <string.h>
#include <stdio.h>
#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasesink.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "TwcUDPSink.h"

static gpointer parent_class_5 = NULL;   /* IDA name of the parent cache */
static GstDebugCategory *twc_udp_sink_debug = NULL;
static volatile gsize g_define_type_id__volatile = 0;

/* max UDP datagram payload used (7 * 188-byte TS packets) */
#define TWC_UDP_PAYLOAD 1316

/* file-scope sink pad template (DWARF data symbol `sinktemplate_0`; caps
 * string in .rdata NOT recovered) */
/* sinktemplate (TwcUDPSink.c:16, .data 0x48d440) */
static GstStaticPadTemplate sinktemplate_0 = GST_STATIC_PAD_TEMPLATE("sink", GST_PAD_SINK, GST_PAD_ALWAYS,
    GST_STATIC_CAPS_ANY);

/* forward decls for the vfuncs installed by class_init */
static void twc_udp_sink_set_property(GObject *object, guint prop_id,
                                      const GValue *value, GParamSpec *pspec);
static void twc_udp_sink_get_property(GObject *object, guint prop_id,
                                      GValue *value, GParamSpec *pspec);
static void twc_udp_sink_finalize(GObject *obj);
static gboolean twc_udp_sink_start(GstBaseSink *bsink);
static gboolean twc_udp_sink_stop(GstBaseSink *bsink);
static GstFlowReturn twc_udp_sink_render(GstBaseSink *bsink, GstBuffer *buf);

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_init                (GObject instance init)
 * ADDRESS  : 0x0041f3e0 .. 0x0041f421   (IDA ea 0x41f3e0)
 * SOURCE   : TwcUDPSink.c:139
 * SUMMARY  : Defaults matching the property defaults: port 1234, host NULL,
 *            SO_SNDBUF 1250000, multicast TTL 16, no interface, socket -1.
 * ------------------------------------------------------------------------- */
static void twc_udp_sink_init(TwcUDPSink *self)
{
  self->sock = -1;
  self->port = 1234;
  self->host = NULL;
  self->buffersize = 1250000;
  self->mcTtl = 16;
  self->mcIface = NULL;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_class_intern_init   (GObject class init)
 * ADDRESS  : 0x0041f424 .. 0x0041f853   (IDA ea 0x41f424)
 * SOURCE   : TwcUDPSink.c:45
 * SUMMARY  : Metadata ("TWC UDP Sink" / "UDP Sink" / "Sink for UDP Output
 *            Stream" / "jeff.riley@weather.com"), `sinktemplate_0` pad
 *            template, vfuncs start (+272) / stop (+276) / render (+312) of
 *            the basesink class, and the 10 properties documented in
 *            include/TwcUDPSink.h (param flags 227, or 225 for the
 *            read-only lates1/2/3, 2 for debug-str).
 * ------------------------------------------------------------------------- */
static void twc_udp_sink_class_intern_init(gpointer klass)
{
  GObjectClass *gobject_class = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)klass, G_TYPE_OBJECT);
  GstElementClass *element_class = (GstElementClass *)
      g_type_check_class_cast((GTypeClass *)klass, gst_element_get_type());
  GstBaseSinkClass *basesink_class = (GstBaseSinkClass *)
      g_type_check_class_cast((GTypeClass *)klass, gst_base_sink_get_type());
  GParamSpec *pspec;

  parent_class_5 = g_type_class_peek_parent(klass);
  gobject_class->set_property = twc_udp_sink_set_property;
  gobject_class->get_property = twc_udp_sink_get_property;
  gobject_class->finalize = twc_udp_sink_finalize;

  gst_element_class_set_static_metadata(element_class, "TWC UDP Sink",
                                        "UDP Sink",
                                        "Sink for UDP Output Stream",
                                        "jeff.riley@weather.com");
  gst_element_class_add_pad_template(element_class,
      gst_static_pad_template_get(&sinktemplate_0));

  _gst_debug_register_funcptr(twc_udp_sink_start, "twc_udp_sink_start");
  basesink_class->start  = twc_udp_sink_start;    /* +272 */
  _gst_debug_register_funcptr(twc_udp_sink_stop, "twc_udp_sink_stop");
  basesink_class->stop   = twc_udp_sink_stop;     /* +276 */
  _gst_debug_register_funcptr(twc_udp_sink_render, "twc_udp_sink_render");
  basesink_class->render = twc_udp_sink_render;   /* +312 */

  pspec = g_param_spec_int("port", "UDP Port", "UDP Port to broadcast on",
                           0, 0xFFFF, 1234, 227);
  g_object_class_install_property(gobject_class, 1, pspec);
  pspec = g_param_spec_string("host", "UDP Host", "UDP Host to broadcast to",
                              NULL, 227);
  g_object_class_install_property(gobject_class, 2, pspec);
  pspec = g_param_spec_int("buffer-size", "UDP buffer-size",
                           "UDP socket OS buffer size",
                           1500, 2000000, 1250000, 227);
  g_object_class_install_property(gobject_class, 3, pspec);
  pspec = g_param_spec_int("ttl-mc", "Multicast TTL", "Multicast Time to live",
                           1, 255, 16, 227);
  g_object_class_install_property(gobject_class, 4, pspec);
  pspec = g_param_spec_string("multicast-iface", "multicast-iface",
                              "IP of interface", NULL, 227);
  g_object_class_install_property(gobject_class, 5, pspec);
  pspec = g_param_spec_int("lates1", "lates1", "N packets gt thresh1",
                           0, 0x7FFFFFFF, 0, 225);
  g_object_class_install_property(gobject_class, 6, pspec);
  pspec = g_param_spec_int("lates2", "lates2", "N packets gt thresh2",
                           0, 0x7FFFFFFF, 0, 225);
  g_object_class_install_property(gobject_class, 7, pspec);
  pspec = g_param_spec_int("lates3", "lates3", "N packets gt thresh3",
                           0, 0x7FFFFFFF, 0, 225);
  g_object_class_install_property(gobject_class, 8, pspec);
  pspec = g_param_spec_boolean("discard", "discard", "Discard output",
                               0, 227);
  g_object_class_install_property(gobject_class, 9, pspec);
  pspec = g_param_spec_string("debug-str", "debug-str", "debug command",
                              "", 2);
  g_object_class_install_property(gobject_class, 10, pspec);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_render              (GstBaseSink vfunc)
 * ADDRESS  : 0x0041f854 .. 0x0041fcf2   (IDA ea 0x41f854)
 * SOURCE   : TwcUDPSink.c:407
 * SUMMARY  : Pace and transmit one buffer (see the file header for the
 *            recovered pacing/bucketing semantics).  Always returns
 *            GST_FLOW_OK -- late or failed sends are only counted.
 * ------------------------------------------------------------------------- */
static GstFlowReturn twc_udp_sink_render(GstBaseSink *bsink, GstBuffer *buf)
{
  TwcUDPSink *self = (TwcUDPSink *)bsink;
  GstMapInfo map;
  gint64 latency, margin;
  guint8 *p;
  int remaining;

  /* first render: take over pacing from GstBaseSink */
  if ( self->starting != 0 )                    /* pun: last_sync.lo */
  {
    self->starting = 0;
    gst_base_sink_set_sync(bsink, 0);
  }

  gst_buffer_map(buf, &map, GST_MAP_READ);
  latency = (gint64)gst_base_sink_get_latency(bsink)
          + (gint64)gst_base_sink_get_ts_offset(bsink);
  margin = (gint64)(buf->pts + latency)
         - (gint64)gst_clock_get_time(bsink->element.clock);

  /* bounded wait loop: sleep 1..5 ms steps until due (30 tries) */
  if ( margin > 0 )
  {
    int tries = 30;
    while ( 1 )
    {
      gint64 ms = margin / 1000000;
      if ( (unsigned int)ms != 0 )
      {
        if ( (int)ms > 5 )
          ms = 5;
      }
      else
      {
        ms = 1;
      }
      Sleep((DWORD)ms);
      margin = (gint64)(buf->pts + latency)
             - (gint64)gst_clock_get_time(bsink->element.clock);
      if ( margin <= 0 )
        break;
      if ( --tries == 0 )
        goto bucketize;
    }
  }

  /* lateness buckets (cumulative as recovered; see file header) */
  if ( margin < 0 )
  {
bucketize:
    if ( margin < -50000000 )
    {
      ++self->lates3;                            /* pun: state_lock.i[1] */
    }
    else if ( margin < -10000000 )
    {
      ++self->lates2;                            /* pun: state_lock.i[0] */
      if ( margin < -3000000 )
        ++self->lates1;                          /* pun: state_lock.p */
    }
    else if ( margin < -3000000 )
    {
      ++self->lates1;
    }
  }

  /* "most late" watermark (ns of lateness, reported positive) */
  {
    gint64 late = -margin;
    if ( late > (gint64)self->most_late )        /* pun: *(_QWORD *)state_cond.i */
      self->most_late = late;
  }

  /* multicast interface (re)bind, retried while if_not_ready */
  if ( self->if_not_ready != 0 )                 /* pun: last_sync.hi */
  {
    const char *iface = self->mcIface;           /* pun: object.lock.i[1] */
    if ( iface == NULL )
      goto send;
    {
      struct sockaddr_in addr;
      memset(&addr, 0, sizeof(addr));
      addr.sin_family = AF_INET;
      addr.sin_addr.s_addr = inet_addr(iface);
      addr.sin_port = htons(0);
      if ( setsockopt(self->sock, 0 /* IPPROTO_IP */,
                      9 /* IP_MULTICAST_IF */,
                      (const char *)&addr.sin_addr, 4) != 0 )
      {
        gint64 now = (gint64)gst_clock_get_time(bsink->element.clock);
        if ( self->last_log == 0                  /* pun: object._gst_reserved */
          || now - self->last_log > 10000000000LL )
        {
          if ( GST_LEVEL_ERROR <= _gst_debug_min )
            gst_debug_log(twc_udp_sink_debug, 1,
                          "../I2jGstLib/TwcUDPSink.c", "twc_udp_sink_render",
                          548, 0, "Can't set IF dest to %s, error=%d.",
                          self->mcIface, WSAGetLastError());
          self->last_log = now;
        }
        if ( self->if_not_ready != 0 )
          goto send;
      }
      else
      {
        self->if_not_ready = 0;
      }
    }
  }

send:
  p = map.data;
  remaining = (int)map.size;
  while ( remaining > 0 )
  {
    int chunk = (remaining <= TWC_UDP_PAYLOAD) ? remaining : TWC_UDP_PAYLOAD;
    if ( self->discard == 0 )                    /* pun: object.name */
    {
      int ret = sendto(self->sock,                /* pun: object.parent */
                       (const char *)p, chunk, 0,
                       (const struct sockaddr *)&self->saddr,  /* pun: object.flags */
                       16);
      ++self->num_sent;                          /* pun: state_cookie */
      if ( ret <= 0 )
      {
        /* rate-limited error log (same 10 s window as above) */
        int err = WSAGetLastError();
        gint64 now = (gint64)gst_clock_get_time(bsink->element.clock);
        if ( self->last_log == 0 || now - self->last_log > 10000000000LL )
        {
          if ( GST_LEVEL_WARNING <= _gst_debug_min )
            gst_debug_log(twc_udp_sink_debug, 2,
                          "../I2jGstLib/TwcUDPSink.c", "twc_udp_sink_render",
                          590, bsink, "Socket send error ret=%d, le=%d",
                          ret, err);
          self->last_log = now;
        }
        ++self->num_err;                         /* pun: target_state */
      }
    }
    p += chunk;
    remaining -= chunk;
  }

  gst_buffer_unmap(buf, &map);
  return GST_FLOW_OK;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_get_property
 * ADDRESS  : 0x0041fcf4 .. 0x0041fe9a   (IDA ea 0x41fcf4)
 * SOURCE   : TwcUDPSink.c:363
 * SUMMARY  : Property reads per the contract (invalid-id warning at c:398).
 * ------------------------------------------------------------------------- */
static void twc_udp_sink_get_property(GObject *object, guint prop_id,
                                      GValue *value, GParamSpec *pspec)
{
  TwcUDPSink *self = (TwcUDPSink *)object;

  switch ( prop_id )
  {
    case 1:  g_value_set_int(value, self->port); break;
    case 2:  g_value_set_string(value, self->host); break;
    case 3:  g_value_set_int(value, self->buffersize); break;
    case 4:  g_value_set_int(value, self->mcTtl); break;
    case 5:  g_value_set_string(value, self->mcIface); break;
    case 6:  g_value_set_int(value, self->lates1); break;
    case 7:  g_value_set_int(value, self->lates2); break;
    case 8:  g_value_set_int(value, self->lates3); break;
    case 9:  g_value_set_boolean(value, self->discard); break;
    default:
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcUDPSink.c:398",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_set_property
 * ADDRESS  : 0x0041fe9c .. 0x00420147   (IDA ea 0x41fe9c)
 * SOURCE   : TwcUDPSink.c:323
 * SUMMARY  : Property writes per the contract (host/mcIface are g_strdup'ed
 *            via g_value_dup_string).  "debug-str" `dump` prints the
 *            six-line statistics block and clears the most-late watermark;
 *            anything else prints "Unknown cmd".  Invalid-id warning c:354.
 * ------------------------------------------------------------------------- */
static void twc_udp_sink_set_property(GObject *object, guint prop_id,
                                      const GValue *value, GParamSpec *pspec)
{
  TwcUDPSink *self = (TwcUDPSink *)object;

  switch ( prop_id )
  {
    case 1:
      self->port = g_value_get_int(value);
      break;
    case 2:
      g_free(self->host);
      self->host = g_value_dup_string(value);
      break;
    case 3:
      self->buffersize = g_value_get_int(value);
      break;
    case 4:
      self->mcTtl = g_value_get_int(value);
      break;
    case 5:
      g_free(self->mcIface);
      self->mcIface = g_value_dup_string(value);
      break;
    case 9:
      self->discard = g_value_get_boolean(value);
      break;
    case 10:
    {
      /* debug console; the raw splits the command at the first space */
      const gchar *cmd0 = g_value_get_string(value);
      gchar *cmd = g_strdup(cmd0);
      gchar *arg = cmd;
      while ( *arg != 0 && *arg != ' ' )
        ++arg;
      *arg++ = 0;                                /* terminate the verb */
      if ( g_str_has_prefix(cmd, "dump") != 0 )
      {
        g_printerr("\n"
                   "N. Sent:               %u\n"
                   "N. Errors:             %u\n"
                   "N. Later than  3 ms:   %d\n"
                   "N. Later than 10 ms:   %d\n"
                   "N. Later than 50 ms:   %d\n"
                   "N. Latest ms:          %7.3f\n",
                   self->num_sent,
                   self->num_err,
                   self->lates1,
                   self->lates2,
                   self->lates3,
                   (double)self->most_late / 1000000.0);
        self->most_late = 0;
        self->last_log = 0;
      }
      else
      {
        g_printerr("Unknown cmd\n");
      }
      g_free(cmd);
      break;
    }
    default:
      g_log(0, 16,
            "%s: invalid %s id %u for \"%s\" of type `%s' in `%s'",
            "../I2jGstLib/TwcUDPSink.c:354",
            "property", prop_id, pspec->name,
            g_type_name(G_TYPE_FROM_INSTANCE(pspec)),
            g_type_name(G_TYPE_FROM_INSTANCE(object)));
      break;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : udpsink_init                     (GstPlugin plugin init)
 * ADDRESS  : 0x00420148 .. 0x00420220   (IDA ea 0x420148)
 * SOURCE   : TwcUDPSink.c:611
 * SUMMARY  : Create the "twcudpsink" debug category and register the
 *            element under GstBaseSink (class 400 / instance 560).
 * ------------------------------------------------------------------------- */
static gboolean udpsink_init(GstPlugin *plugin)
{
  if ( twc_udp_sink_debug == NULL )
    twc_udp_sink_debug = (GstDebugCategory *)
        _gst_debug_category_new("twcudpsink", 0, "Sink Element for UDP");
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_base_sink_get_type(), g_intern_static_string("TwcUDPSink"),
        400, twc_udp_sink_class_intern_init,
        560, (GInstanceInitFunc)twc_udp_sink_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return gst_element_register(plugin, "twcudpsink", 0,
                              (GType)g_define_type_id__volatile);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_stop                (GstBaseSink vfunc)
 * ADDRESS  : 0x00420220 .. 0x004202e0   (IDA ea 0x420220)
 * SOURCE   : TwcUDPSink.c:258
 * SUMMARY  : Close the socket (if open) and return TRUE.
 * ------------------------------------------------------------------------- */
static gboolean twc_udp_sink_stop(GstBaseSink *bsink)
{
  TwcUDPSink *self = (TwcUDPSink *)bsink;

  if ( self->sock != -1 )
  {
    closesocket(self->sock);
    self->sock = -1;
  }
  return 1;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_start               (GstBaseSink vfunc)
 * ADDRESS  : 0x004202e0 .. 0x00420686   (IDA ea 0x4202e0)
 * SOURCE   : TwcUDPSink.c:175
 * SUMMARY  : Open Winsock + the UDP socket and configure SO_SNDBUF and,
 *    for multicast destinations, IP_MULTICAST_IF / IP_MULTICAST_TTL
 *    (see the file header for the exact error messages).
 * ------------------------------------------------------------------------- */
static gboolean twc_udp_sink_start(GstBaseSink *bsink)
{
  TwcUDPSink *self = (TwcUDPSink *)bsink;
  WSADATA wsaData;

  self->starting = 1;
  memset(&wsaData, 0, sizeof(wsaData));
  WSAStartup(0x202u, &wsaData);
  self->sock = (int)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if ( self->sock == -1 )
  {
    if ( (_gst_debug_min < GST_LEVEL_ERROR) )
      return 0;
    gst_debug_log(twc_udp_sink_debug, 1,
                  "../I2jGstLib/TwcUDPSink.c", "twc_udp_sink_start", 202, 0,
                  "Failed to open UDP socket with error code: %d",
                  WSAGetLastError());
    return 0;
  }
  else
  {
    u_short port = (u_short)self->port;
    memset(&self->saddr, 0, sizeof(self->saddr));
    self->saddr.sin_family = AF_INET;
    self->saddr.sin_addr.s_addr = inet_addr(self->host);
    self->saddr.sin_port = htons(port);
    /* SO_SNDBUF = "buffer-size" (SOL_SOCKET 0xFFFF, optname 4097); a failure
     * fails start().  Present in both builds' Hex-Rays output (6.14.1, and
     * 6.15.1 twc_udp_sink_start 0x420b18, TwcUDPSink.c:216..220) but was
     * missing from the earlier reconstruction of this function. */
    if ( setsockopt(self->sock, 0xFFFF /* SOL_SOCKET */, 4097 /* SO_SNDBUF */,
                    (const char *)&self->buffersize, 4) != 0 )
    {
      if ( GST_LEVEL_ERROR <= _gst_debug_min )
        gst_debug_log(twc_udp_sink_debug, 1,
                      "../I2jGstLib/TwcUDPSink.c", "twc_udp_sink_start",
                      220, 0, "Can't set OS buffer len");
      return 0;
    }
    {
      unsigned char b0 = (unsigned char)self->saddr.sin_addr.s_addr;
      /* multicast test as recovered: first address byte in 224..239 */
      if ( (unsigned char)(b0 + 32) <= 0xFu )
      {
        if ( self->mcIface != NULL )
        {
          struct sockaddr_in addr;
          memset(&addr, 0, sizeof(addr));
          addr.sin_family = AF_INET;
          addr.sin_addr.s_addr = inet_addr(self->mcIface);
          addr.sin_port = htons(0);
          if ( setsockopt(self->sock, 0 /* IPPROTO_IP */,
                          9 /* IP_MULTICAST_IF */,
                          (const char *)&addr.sin_addr, 4) != 0 )
          {
            if ( GST_LEVEL_ERROR <= _gst_debug_min )
              gst_debug_log(twc_udp_sink_debug, 1,
                            "../I2jGstLib/TwcUDPSink.c", "twc_udp_sink_start",
                            235, 0, "Can't set IF dest to %s, error=%d.",
                            self->mcIface, WSAGetLastError());
            self->if_not_ready = 1;
          }
        }
        if ( self->mcTtl >= 0
          && setsockopt(self->sock, 0 /* IPPROTO_IP */,
                        10 /* IP_MULTICAST_TTL */,
                        (const char *)&self->mcTtl, 4) < 0 )
        {
          if ( GST_LEVEL_ERROR <= _gst_debug_min )
            gst_debug_log(twc_udp_sink_debug, 1,
                          "../I2jGstLib/TwcUDPSink.c", "twc_udp_sink_start",
                          247, 0, "Error setting mc ttl");
          return 0;
        }
      }
    }
    return 1;
  }
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_finalize
 * ADDRESS  : 0x00420688 .. 0x00420744   (IDA ea 0x420688)
 * SOURCE   : TwcUDPSink.c:154
 * SUMMARY  : Chain up to the GObject finalize (class slot +24).
 * ------------------------------------------------------------------------- */
static void twc_udp_sink_finalize(GObject *obj)
{
  GObjectClass *parent = (GObjectClass *)
      g_type_check_class_cast((GTypeClass *)parent_class_5, G_TYPE_OBJECT);
  parent->finalize(obj);
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_get_type
 * ADDRESS  : 0x00420744 .. 0x004207cd   (IDA ea 0x420744)
 * SOURCE   : TwcUDPSink.c:45
 * SUMMARY  : G_DEFINE_TYPE accessor: "TwcUDPSink" under GstBaseSink, class
 *            size 400, instance size 560.
 * ------------------------------------------------------------------------- */
GType twc_udp_sink_get_type(void)
{
  if ( g_atomic_pointer_get(&g_define_type_id__volatile) == 0
    && g_once_init_enter(&g_define_type_id__volatile) != 0 )
  {
    GType v = g_type_register_static_simple(
        gst_base_sink_get_type(), g_intern_static_string("TwcUDPSink"),
        400, twc_udp_sink_class_intern_init,
        560, (GInstanceInitFunc)twc_udp_sink_init, 0);
    g_once_init_leave(&g_define_type_id__volatile, v);
  }
  return (GType)g_define_type_id__volatile;
}

/* ---------------------------------------------------------------------------
 * FUNCTION : twc_udp_sink_install
 * ADDRESS  : 0x004207d0 .. 0x0042083b   (IDA ea 0x4207d0)
 * SOURCE   : TwcUDPSink.c:621
 * SUMMARY  : gst_plugin_register_static() wrapper for plugin "twcudpsink"
 *            ("Sink Element for UDP").
 * ------------------------------------------------------------------------- */
void twc_udp_sink_install(void)
{
  if ( gst_plugin_register_static(
         1,
         0,
         "twcudpsink",
         "Sink Element for UDP",
         udpsink_init,
         "0.0.1",
         "LGPL",
         "Twc",
         "http://weather.com/",
         "origin") == 0 )
    g_printerr("Failed to install TwcUDPSink\n");
}

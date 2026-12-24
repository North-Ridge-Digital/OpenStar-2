/* TwcUDPSink.h -- reconstructed from DWARF (original:
 * ../I2jGstLib/TwcUDPSink.h, decl lines 25..62).
 *
 * Purpose: "twcudpsink" GStreamer sink (GstBaseSink subclass) that ships the
 * finished MPEG-TS over UDP/multicast using Winsock2 (WSAStartup/socket/
 * sendto).  Handles pacing itself (bounded Sleep loop against the pipeline
 * clock instead of GstBaseSink sync after the first render), splits buffers
 * into 1316-byte datagrams (7 TS packets), optionally sets
 * IP_MULTICAST_IF / IP_MULTICAST_TTL, and keeps late/error statistics
 * exposed through properties and the debug-str console.
 *
 * GStreamer contract (element "twcudpsink", plugin "twcudpsink", static init
 * udpsink_init / install twc_udp_sink_install):
 *   metadata : long-name "TWC UDP Sink", class "UDP Sink",
 *              description "Sink for UDP Output Stream",
 *              author "jeff.riley@weather.com",
 *   pads     : one sink pad from static template `sinktemplate_0`,
 *   vfuncs   : start / stop (GstBaseSink), render (GstBaseSink),
 *              set_property / get_property / finalize (GObject),
 *   properties (prop_id 1..10; flags 227 unless noted):
 *     1 "port"            int    [0..0xFFFF], default 1234
 *     2 "host"            string, default NULL   -- destination address
 *     3 "buffer-size"     int    [1500..2000000], default 1250000 (SO_SNDBUF)
 *     4 "ttl-mc"          int    [1..255], default 16  -- multicast TTL
 *     5 "multicast-iface" string, default NULL   -- IP_MULTICAST_IF address
 *     6 "lates1"          int (flags 225, read-only), default 0
 *                         -- packets later than threshold 1 (3 ms)
 *     7 "lates2"          int (flags 225), default 0 -- later than 10 ms
 *     8 "lates3"          int (flags 225), default 0 -- later than 50 ms
 *     9 "discard"         boolean, default FALSE
 *    10 "debug-str"       string, default "" (0x49521C), flags 2 --
 *                         command `dump` prints N. Sent / N. Errors /
 *                         late buckets / latest ms and clears most_late
 *
 * Binary traceability: I2JPipeline.exe, CU ../I2jGstLib/TwcUDPSink.c
 * (11 functions at 0x0041f3e0..0x0042083b).  Instance "struct _TwcUDPSink"
 * (size 560) / class "struct _TwcUDPSinkClass" (size 400) are DWARF-exact.
 */
#ifndef TWC_UDP_SINK_H
#define TWC_UDP_SINK_H

#include <glib.h>
#include <gst/gst.h>
#include <gst/base/gstbasesink.h>
#include <winsock2.h>   /* SOCKET, struct sockaddr_in */
#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */

#ifdef __cplusplus
extern "C" {
#endif




/* --- API ----------------------------------------------------------------- */
GType twc_udp_sink_get_type(void);
void  twc_udp_sink_install(void);   /* static plugin glue */

#ifdef __cplusplus
}
#endif
#endif /* TWC_UDP_SINK_H */

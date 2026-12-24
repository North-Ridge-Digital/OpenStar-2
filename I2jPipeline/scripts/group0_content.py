#!/usr/bin/env python3
"""Authored refinement content for source group 0 (see group0_refine.py).

Per CU:
  title          one-line role (also the src file header line 2)
  file_header    multi-line file header comment body (purpose, key data
                 structures, GStreamer hookup, inventories, decompiler notes)
  includes       real-world include set (angle brackets); the CU's own
                 reconstructed header is added automatically as "name.h"
  header_title   first line of include/name.h
  header_comment body of the include/name.h comment
  summaries      {function name -> one-line summary}
  notes          {function name -> [(regex anchor, comment)]} inline comments
                 inserted before the first matching body line
  renames        {function name -> {old identifier -> new}} (only applied where
                 the semantics is clear from the decompilation; see summaries)
"""

FILES = {}

# ===========================================================================
FILES["TwcSys.c"] = {
    "title": "pipeline-wide registration hooks for the TwcShm/Viz shared-memory "
             "client (I2JR_libtsii/TwcShm)",
    "header_title": "TwcSys registration hooks (shared-memory client + pipeline)",
    "header_comment": """\
TwcSys.c exposes three registration hooks used by the I2jPipeline host to bind
the shared-memory Viz client (TwcVizGst, the TSII host-card link) and the
pipeline object into the library-visible globals of the TwcShm library.

Objects (file statics, see src/TwcSys.c):
  * pipeline    -- the running I2JPipeline (set once by main() at startup)
  * vizGstClient -- TwcVizGstClient, the shm client carrying the two timestamp
                    words (system + Viz) used for VITC/PTS alignment

TwcSys_GetVitcPts() reads the pair of TwcVizGstTimestamp words out of the shm
area, optionally under the client's TwcShmMutex.""",
    "includes": ["glib.h", "TwcVizGst.h"],
    "summaries": {
        "TwcSys_GetVitcPts":
            "copy the shm timestamp[0]=system / timestamp[1]=Viz pair out of the "
            "Viz shm area (optionally locked); -1 if no client is registered",
        "TwcSys_RegisterPipeline":
            "store the I2JPipeline pointer in the file static 'pipeline' (called "
            "from main())",
        "TwcSys_RegisterTwcVizGstClient":
            "store the TwcVizGstClient pointer in the file static 'vizGstClient'",
    },
    "notes": {
        "TwcSys_RegisterPipeline": [
            (r"pipeline = ",
             "param type is guint8 * in DWARF (opaque handle); the body casts to "
             "I2JPipeline * [type from DWARF struct I2JPipeline_s]"),
        ],
    },
}

# ===========================================================================
FILES["TwcVitc.c"] = {
    "title": "SMPTE VITC <-> serial timecode conversions + wall-clock TOD -> VITC "
             "(I2JR_libtsii/TwcShm)",
    "header_title": "VITC / serial-timecode conversions (30 Hz, NDF + drop-frame)",
    "header_comment": """\
Pure timecode math shared over TwcShm (original tree: I2JR_libtsii/TwcShm).

Packed VITC word layout used throughout (as decoded by the BYTE* macros):
    bits 31..24  hours        (HIBYTE)
    bits 23..16  minutes      (BYTE2)
    bits 15..8   seconds      (BYTE1)
    bits 7..0    frames       (low byte)

"Serial TC" is a frame counter since midnight: 108000 frames/hour (30*3600),
1800/minute, 30/second, non-drop; drop-frame uses the SMPTE 30000/1001 cadence
(17982 frames per 10 minutes = 18000-18, 107892 per hour, 1798 per minute,
frames 00 and 01 dropped at the start of each minute except every 10th).
Wrap constants in serialTcToVitc: 0x278D00 = 2592000 = frames/day non-drop,
0x2782E0 = 2588400 = frames/day drop-frame.

vitcToSerialTcNoChecks uses a register-argument ABI in the binary
(__usercall: vitc in eax, drop in edx) because it is static and inlined-adjacent;
the reconstructed prototype is the DWARF one.""",
    "includes": ["glib.h", "windows.h", "stdio.h"],
    "summaries": {
        "vitcToSerialTcNoChecks":
            "unchecked packed-VITC -> serial frame count (NDF or drop-frame math)",
        "vitcToSerialTc":
            "validate a packed VITC word (frames<=29, seconds<=59, hours<=23, "
            "drop-frame illegal values) and convert to serial TC; (unsigned)-1 "
            "on invalid input",
        "vitcToNextValidSerialTc":
            "repair an out-of-range VITC (roll fields up, force frames>=2 in the "
            "drop-frame minute holes) and return its serial TC",
        "serialTcToVitc":
            "serial frame count -> packed VITC word (modulo a day; NDF or "
            "drop-frame cadence)",
        "VitcFromTod":
            "build a VITC word from the Windows wall clock (GetSystemTime), "
            "applying the 1000/1001 NTSC pull-down adjustment and drop-frame "
            "hole repair; prints 'VitcFromTod: vitc bad' when the result would "
            "be illegal",
    },
    "notes": {
        "vitcToSerialTcNoChecks": [
            (r"108000 \*",
             "NDF: frames = 108000*hh + 1800*mm + 30*ss + ff (constants per field)"),
        ],
        "VitcFromTod": [
            (r"GetSystemTime",
             "[INFERRED] 30*(ms + 1000*(sec + 60*(min %% 10)))/1001 converts "
             "wall-clock 1/100 s to 30/1001 s NTSC frames within each 10-minute "
             "drop-frame block"),
        ],
    },
}

# ===========================================================================
FILES["mpegtsmux_aac.c"] = {
    "title": "ADTS header synthesis for the TS muxer's AAC stream "
             "(I2jGstLib/mpegtsmux)",
    "header_title": "mpegtsmux AAC ADTS preparation",
    "header_comment": """\
One helper used by the TWC fork of the GStreamer MPEG-TS muxer
(struct TwcMpegTsMux, per-pad MpegTsPadData) to wrap raw AAC access units with
a 7-byte ADTS header before packetization.

Input codec_data is the 2-byte MPEG-4 AudioSpecificConfig as decoded by the
code (field names per DWARF):
    byte0 bits 3..2, +1          -> obj_type   (logged "object type")
    byte0 bits 1..0 | byte1 bit7 -> rate_idx   (logged "Rate index")
    byte1 bits 6..3              -> channels   (logged "channels")

ADTS header emitted (7 bytes): 0xFF, 0xF1 (=-15), then obj_type / rate_idx /
channels bitfields and the frame length (= payload + 7) split across bytes 3..5,
buffer fullness 0x7FF, and 0xFC in byte 6.

The gst_buffer_copy_into()/gst_buffer_fill() calls appear argument-less in the
Hex-Rays output (the 32-bit decompiler could not type the varargs-adjacent
prototypes); the data flow is unambiguous: a freshly allocated out_size buffer
receives the 7 header bytes followed by the original payload copy.""",
    "includes": ["glib.h", "gst/gst.h"],
    "summaries": {
        "mpegtsmux_prepare_aac":
            "allocate an output buffer = payload + 7 bytes, synthesize the ADTS "
            "header from the AudioSpecificConfig codec_data and copy payload "
            "behind it",
    },
    "notes": {
        "mpegtsmux_prepare_aac": [
            (r"gst_buffer_copy_into",
             "[INFERRED] Hex-Rays lost this call's arguments (unknown prototype): "
             "it copies buf -> out buffer; see decomp_raw for the asm-level pushes"),
            (r"adts_header\[0\] = ",
             "ADTS syncword 0xFFF, MPEG-4, layer 0, no CRC protection"),
            (r"\*codec_data & 0xC",
             "[INFERRED] 'codec_data' is the mapped data pointer of "
             "data->codec_data (GstMapInfo.data); Hex-Rays lost the assignment"),
        ],
    },
    "renames": {
        "mpegtsmux_prepare_aac": {
            "v3": "out",
            "v13": "codec_data",
            "v5": "channels",
            "v6": "rate_idx",
        },
    },
}

# ===========================================================================
FILES["TwcCcDebug.c"] = {
    "title": "CEA-608 closed-caption trace/debug printer (I2jGstLib)",
    "header_title": "closed-caption debug tracer",
    "header_comment": """\
Tiny debug sink that prints CEA-608 caption data as it flows through the
pipeline (used while bring-up-testing caption paths; output goes to stderr
through g_printerr()).

TwcCcDebug state: chan (current caption channel, -1 until first code) and
sawCC (a channel-switch control code was seen since the last print).

TwcCcDebug_Trace feeds one caption character pair (c1, c2) as delivered by the
CC decoder: control codes (c1 & 0x7F <= 0x1F) carry channel select in bit 3 and
raise sawCC; printable text is accumulated (non-printables replaced by '.') and
printed with "%s".

TwcCcDebug_TraceRaw walks the VBI CCData triplets (TwcMpeg.h CCData_t: one
valid/type/rsvd byte + payload[2]) and dumps valid pairs as
"cc:,%d,%d,%d,%02X,%02X,%c%c" (pts-ms, index, field, raw bytes, printable).

Note: the isprint()-style tests come out of <ctype.h> macro expansion
(___mb_cur_max / __pctype / _isctype are the MinGW MSVCRT internals); the
g_ascii_table lookups are glib's macro expansion for g_ascii_isprint().""",
    "includes": ["glib.h", "TwcMpeg.h"],
    "summaries": {
        "TwcCcDebug_Init":
            "reset state: chan = -1 (no channel seen yet)",
        "TwcCcDebug_Trace":
            "process one caption char pair: channel-select control codes update "
            "chan/sawCC; printable text is accumulated and printed via g_printerr",
        "TwcCcDebug_TraceRaw":
            "dump each valid CCData pair of a VBI record with its PTS in ms",
    },
    "replacements": [
        (r"&unk_493900", '"/"'),
        (r"&unk_493902", '"%s"'),
        (r"\(char\)vbi->CCData\[v3\]",
         "(char)*(guint8 *)&vbi->CCData[v3]"),
    ],
    "notes": {
        "TwcCcDebug_Trace": [
            (r'g_printerr\("/"',
             "[INFERRED] unnamed string data recovered from the binary: '/' at "
             "0x493900 -- separator printed once when a caption channel switch "
             "was seen (decompiler label was &unk_493900)"),
        ],
        "TwcCcDebug_TraceRaw": [
            (r"g_ascii_table",
             "g_ascii_isprint() macro expansion (glib ascii table bit 0x40)"),
            (r"\*\(guint8 \*\)&vbi->CCData",
             "[INFERRED] the decompiler's '(char) struct' type-pun: the asm "
             "loads the flags byte at CCData[i] (+0: type/valid/rsvd bitfields)"),
        ],
    },
}

# ===========================================================================
FILES["TwcEss.c"] = {
    "title": "TwcEss GObject base class: elementary-stream output slot API "
             "(vtable: link_pad/get_pad/set_bps/set_ccq/discard/open)",
    "header_title": "TwcEss base class (elementary-stream output slots)",
    "header_comment": """\
TwcEss is the TWC GObject base class (GType "TwcEss", derived from G_TYPE_OBJECT
via G_DEFINE_TYPE-style registration) that models one *elementary stream output*
inside the encoder path: it owns named output slots (TwcEssPadId: ENC0..DPI,
see enum TwcEssPadId in TwcEss.h) and knows how to link a source pad to a slot
for a given (pgm, pid), report per-PID bitrates (bps) to the downstream TS mux,
attach the master closed-caption queue (TwcCcQueue) and discard output.

class_init installs the default (debug-stub) virtual methods into
TwcEssClass vtable slots (offsets in dwords from the class struct):
    +17 link_pad   +18 set_bps   +19 get_pad   +20 set_ccq   +21 open
    +22 discard
Subclasses (TwcBarAvBin and friends) override them; the *_NN suffixes in the
raw function names (get_pad_6, set_ccq_5, ...) are IDA's per-CU disambiguation
of the static _get_pad/_set_ccq/... helpers -- the DWARF names are the
underscore-prefixed ones used here.

The twc_ess_*() public wrappers are one-instruction tail dispatchers: they jump
through the instance's class vtable slot with the arguments passing through
untouched (this is why Hex-Rays prints them argument-less).""",
    "includes": ["glib.h", "gst/gst.h"],
    "extra_statics": [
        "static const gchar *CSWTCH_20[];  /* Hex-Rays name of the compiler-generated\n"
        " * pad-name string table indexed by TwcEssPadId (values live in .rdata;\n"
        " * 'unknown_out_tee' is the fallback past TWC_ESS_PAD_ID_DPI) [NOT-RECOVERED\n"
        " * as a named DWARF object: compiler-emitted CSWTCH table] */",
    ],
    "summaries": {
        "_set_bps": "base vfunc set_bps: accept and ignore (returns TRUE)",
        "twc_ess_init": "instance init: no fields (all state lives in subclasses)",
        "twc_ess_class_intern_init":
            "GClassInitFunc: cache parent class and fill the TwcEssClass vtable "
            "slots with the static default vfuncs",
        "_discard": "base vfunc discard: warn 'Ess(base class) discard called'",
        "_set_ccq": "base vfunc set_ccq: warn 'Ess(base class) set_ccq called'",
        "_get_pad": "base vfunc get_pad: warn and return NULL",
        "_link_pad": "base vfunc link_pad: warn and return FALSE",
        "twc_ess_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"TwcEss\"",
        "twc_ess_new": "g_object_new(TWC_TYPE_ESS) constructor",
        "twc_ess_open": "tail-dispatch to TwcEssClass vfunc open (slot +21)",
        "twc_ess_link_pad": "tail-dispatch to vfunc link_pad (slot +17)",
        "twc_ess_set_bps": "tail-dispatch to vfunc set_bps (slot +18)",
        "twc_ess_get_pad": "tail-dispatch to vfunc get_pad (slot +19)",
        "twc_ess_set_ccq": "tail-dispatch to vfunc set_ccq (slot +20)",
        "twc_ess_discard": "tail-dispatch to vfunc discard (slot +22)",
        "twc_ess_get_pad_name":
            "canonical tee/pad base name for a TwcEssPadId (static name table; "
            "'unknown_out_tee' past TWC_ESS_PAD_ID_DPI)",
    },
    "notes": {
        "twc_ess_open": [
            (r"\(\(gboolean \(\*\)\(void\)\)",
             "[INFERRED] tail call through the vtable slot -- arguments (self, "
             "bin) pass through as at the call site; Hex-Rays prints the thunk "
             "argument-less because the compiler emitted a jmp"),
        ],
        "twc_ess_get_pad_name": [
            (r"CSWTCH_20",
             "Hex-Rays name for the compiler-generated static pad-name string "
             "table indexed by TwcEssPadId"),
        ],
    },
}

# ===========================================================================
FILES["TwcMultiOutMgr.c"] = {
    "title": "TwcMultiOutMgr: composite TwcOutMgr that fans one output slot out "
             "to several child output managers through a GStreamer tee",
    "header_title": "TwcMultiOutMgr composite output manager",
    "header_comment": """\
TwcMultiOutMgr is a TwcOutMgr subclass (GType "TwcMultiOutMgr") that groups N
child TwcOutMgr instances (twc_multi_out_mgr_attach_output_mgr, max 8) and
presents them as ONE output manager upstream: each requested output slot
(TwcOutMgrPadId) is answered by

  * exactly one child interested in the slot  -> delegate straight to the child
  * several children interested in the slot   -> insert a GStreamer "tee"
    element named "mom_%s_%d" (pad base name, instance serial) into the
    pipeline bin, hand the tee's sink as the slot pad and link one request pad
    ("src_%u") per interested child
  * no child interested                        -> NULL pad

Operations (open/set_ccq/set_a52q/discard) broadcast to every child
(twc_out_mgr_* on each children[i]); uses_pad_id is the OR over the children.

Key fields (DWARF struct TwcMultiOutMgr_s, see include/TwcMultiOutMgr.h):
children[8] at +68, num_children at +100, bin at +12; per-slot caches for
'got' flag / tee / pad follow the TwcOutMgr base. The raw bodies access these
via the i386 decompiler's slot-idiom (*((_DWORD *)&v2[1].base.ref_count +
padId)) -- offsets in the DWARF struct match (see include_raw/types_twc.h).

File statics: n_moms_16179 is the instance serial counter assigned in
twc_multi_out_mgr_init (self->inst).""",
    "includes": ["glib.h", "gst/gst.h"],
    "summaries": {
        "twc_multi_out_mgr_init":
            "instance init: stamp self->inst from the n_moms serial counter and "
            "post-increment it",
        "twc_multi_out_mgr_class_intern_init":
            "GClassInitFunc: cache parent class, override the TwcOutMgr vtable "
            "(uses_pad_id/get_pad/open/set_ccq/set_a52q/discard)",
        "_discard": "vfunc: broadcast twc_out_mgr_discard to all children",
        "_set_a52q": "vfunc: broadcast twc_out_mgr_set_a52q (A/52 metadata queue)",
        "_set_ccq": "vfunc: broadcast twc_out_mgr_set_ccq (closed-caption queue)",
        "_open":
            "vfunc: remember the target GstBin (+12) and return TRUE (children "
            "are opened separately)",
        "_get_pad":
            "vfunc: resolve a TwcOutMgrPadId to a GstPad -- delegate to the only "
            "interested child, or build a 'tee' fan-out (named mom_%s_%d) when "
            "several children want the slot; caches the result per slot",
        "_uses_pad_id":
            "vfunc: TRUE if any child reports twc_out_mgr_uses_pad_id for the slot",
        "twc_multi_out_mgr_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"TwcMultiOutMgr\" "
            "(subclass of TwcOutMgr)",
        "twc_multi_out_mgr_new": "g_object_new(TWC_TYPE_MULTI_OUT_MGR) constructor",
        "twc_multi_out_mgr_attach_output_mgr":
            "append out_mgr to children[] (TRUE; no bounds check visible in DWARF)",
    },
    "notes": {
        "_get_pad": [
            (r"base\.ref_count \+ padId\) == 0",
             "[INFERRED] per-slot 'already resolved' flag; the decompiler's "
             "&v2[N].base.ref_count idiom indexes the TwcMultiOutMgr_s slot "
             "arrays (see include/TwcMultiOutMgr.h offsets)"),
            (r"gst_pad_link\(request_pad\)",
             "[INFERRED] Hex-Rays lost this call's arguments (prototype typed "
             "1-arg): links the tee request pad to the child's slot pad"),
        ],
    },
}

# ===========================================================================
FILES["TwcStarDataBin.c"] = {
    "title": "TwcStarDataBin: GstBin-style container that receives Star data "
             "(Viz/graphics side-channel) PIDs from the broadcast TS",
    "header_title": "Star-data receive bin (twctssrc -> fakesink)",
    "header_comment": """\
TwcStarDataBin (GType "TwcStarDataBin", plain GObject base) builds and owns a
small GStreamer bin that pulls *Star data* -- the side-channel UDP/MPE data the
IntelliStar 2 HD uses for Viz graphics and other host traffic -- out of the
broadcast transport stream:

    twctssrc ("ts_udp_src%s", TwcTsSrc)  ->  fakesink ("ts_demux%s")

The twctssrc element does the work: it is configured with the broadcast input
(uri / multicast-iface / multicast-src, reuse=TRUE, buffer-size=6750000,
do-timestamp=TRUE), all PIDs are routed to the data path
(twc_ts_src_route_pids(0, 8190, 0, 0)) and each Star data PID is installed
with its TwcTsMpeFilter table (twc_ts_src_install_udp_data_pid). The trailing
"fakesink" leg merely drains the demuxed elementary side.

Per-PID state (starDataPid[8]: pid/filters/numFilters) is registered through
twc_star_data_bin_install_star_pid (max 8; "TwcStarDataBin: Too many star data
pids"). Stats counters are borrowed from the TwcTsSrc
(twc_star_data_bin_get_stats_ptr maps TwcStarDataBinStatsIx -> TwcTsSrcStatsIx).

Note on the raw: self->sfx is set from decompiler label &unk_49DC21 -- the
byte at 0x49DC21 in the binary is a NUL, i.e. the empty string (the element
name suffix is empty by default); "ts_udp_src" / "ts_demux" are the separate
literal prefixes.  _open is vtable slot +17 of TwcBarAvBin's base class.""",
    "includes": ["glib.h", "gst/gst.h"],
    "summaries": {
        "twc_star_data_bin_init":
            "instance init: name=\"StarDataBin1\", sfx=\"\" (0x49DC21), "
            "traceFlags=0",
        "twc_star_data_bin_class_intern_init":
            "GClassInitFunc: cache parent; install _open at vtable slot +17 and "
            "chain dispose/finalize to the parent class",
        "twc_star_data_bin_finalize":
            "chain up to the parent GObject finalize vfunc",
        "twc_star_data_bin_dispose":
            "unref the built bin (+24 ref_count slot) once, then chain up",
        "_open":
            "build the bin: twctssrc (uri/multicast/reuse/buffer-size/"
            "do-timestamp properties, PID routing + Star PIDs) linked to a "
            "fakesink; asserts on missing elements, TRUE on link success",
        "twc_star_data_bin_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"TwcStarDataBin\"",
        "twc_star_data_bin_new": "g_object_new(TWC_TYPE_STAR_DATA_BIN) constructor",
        "twc_star_data_bin_destroy": "g_object_unref(self) convenience (thunk)",
        "twc_star_data_bin_install_star_pid":
            "register one Star data PID + its TwcTsMpeFilter table (max 8)",
        "twc_star_data_bin_open":
            "tail-dispatch to the base-class _open vfunc (slot +17)",
        "twc_star_data_bin_get_stats_ptr":
            "map a TwcStarDataBinStatsIx counter to the underlying TwcTsSrc "
            "counter (twc_ts_src_get_stats_ptr); a dummy counter for unknown ids",
    },
    "replacements": [
        (r"object\[3\]\.ref_count = 0;",
         "*(guint *)&object[3].ref_count = 0;"),
        (r"\(char \*\)&unk_49DC21", '(char *)""'),
        (r"&unk_49DC21", '""'),
    ],
    "notes": {
        "_open": [
            (r"gst_bin_add_many",
             "[INFERRED] Hex-Rays garbled the cast chain around this call "
             "(gst_bin_get_type/g_type_check_instance_cast noise); the asm adds "
             "ts_udp_src + ts_demux to the bin"),
        ],
        "twc_star_data_bin_dispose": [
            (r"\*\(guint \*\)&object\[3\]\.ref_count",
             "[INFERRED] decompiler field-slot idiom (GObject array indexing on a "
             "TwcStarDataBin field); ref_count is const-qualified in DWARF so the "
             "write goes through a cast"),
        ],
    },
}

# ===========================================================================
FILES["TwcPadMonitor.c"] = {
    "title": "TwcPadMonitor: per-pad buffer/event statistics probes + buffer-pool "
             "inventory for the 'pools'/'probes' console commands",
    "header_title": "pad statistics probes (TwcPadMonitor / TwcPadMonitorMgr)",
    "header_comment": """\
Light-weight instrumentation for the I2jPipeline console diagnostics ("probes",
"pools", "probeflags" debug commands feed TwcPadMonitorMgr_PrintStatsProbes /
TwcPadMonitor_PrintPools / TwcPadMonitorMgr_UpdateFlags).

TwcPadMonitor is a plain struct (not a GObject; g_malloc0(64)) hung on a GstPad
via gst_pad_add_probe(pad, 144, TwcPadMonitor_probe, mon, 0):
mask 144 = GST_PAD_PROBE_TYPE_BUFFER (0x10) | GST_PAD_PROBE_TYPE_EVENT_DOWNSTREAM
(0x80).  Per monitored pad it keeps: name, flags (bit0=print every buffer,
bit1=quiet, bit2=apply clock offset), buffer count, pooled count, last pts,
last-print state, latency (from the GST_EVENT_LATENCY event: type word 56321).

TwcPadMonitor_probe:
  * BUFFER probes update the running time and, when bit0 is set, print
    "Probe %s: pts=..., dts=..., dur=..., ff=..., rff=..." (the Y/N + T/B flag
    strings live at 0x48F0E4..0x48F0EB in the binary).
  * a running-time jump larger than 0x23C34600 - 100000000 ns prints
    "Time jump on %s, ...".
  * buffers are attributed to their GstBufferPool; pools are tracked in the
    global bp_hash under bp_lock with a weak ref (Bp_Unregister) so pool
    teardown cleans up.

TwcPadMonitorMgr aggregates up to max_mons monitors (indexed by PID) plus a
GSList of all stats_probes. TwcPadMonitor_Print prints one monitor's row
(n, pooled, dt or absolute t, latency, delta, rate) and advances its
last-print snapshot.

The time values are printed as %u:%02u:%02u.%09u by dividing the 64-bit ns
value by 0x3B9ACA00 (1e9), 0xDF8475800 (60e9), 0x34630B8A000 (3600e9); the
decompiler renders the 64-bit math with __PAIR64__ and _mm_* temporaries
(kept verbatim; see the [GST-DEBUG-GUARD]/Hex-Rays notes).""",
    "includes": ["glib.h", "gst/gst.h"],
    "summaries": {
        "Bp_Unregister":
            "GWeakNotify: drop a destroyed GstBufferPool from the global bp_hash",
        "TwcPadMonitor_probe":
            "the pad probe: per-buffer accounting, optional buffer print, "
            "running-time jump detection, latency-event capture, buffer-pool "
            "registration with weak refs; returns GST_PAD_PROBE_OK",
        "TwcPadMonitor_PrintPools":
            "print the tracked GstBufferPool inventory table "
            "(min/max/size/N/MB) with a 'Total' row",
        "TwcPadMonitor_Print":
            "print one monitor's stats row (n, pooled, dt or t=hh:mm:ss.ns, "
            "latency, delta[, rate]) and snapshot the counters",
        "TwcPadMonitorMgr_Init":
            "zero-init a manager for max_mons PID-indexed monitors on a GstBin",
        "TwcPadMonitorMgr_InstallStatsProbe":
            "allocate a TwcPadMonitor on a pad, install the probe (mask 144), "
            "list + optional PID-index it",
        "TwcPadMonitorMgr_InstallStatsProbeByElement":
            "same, resolving the pad by element + pad name first",
        "TwcPadMonitorMgr_InstallStatsProbeByBinAndName":
            "same, resolving the element by name inside a GstBin first",
        "TwcPadMonitorMgr_InstallStatsProbeByName":
            "same, resolving the element by name inside the manager's bin",
        "TwcPadMonitorMgr_FindProbeByName":
            "linear search of stats_probes by monitor name",
        "TwcPadMonitorMgr_PrintStatsProbes":
            "print 'Clock Time' from the pipeline clock, then every monitor's row",
        "TwcPadMonitorMgr_UpdateFlags":
            "flags = ~clear & (set | flags) across all monitors (console "
            "'probeflags' command)",
    },
    "replacements": [
        (r"\(const char \*\)&unk_48F231", "(const char *)\"\""),
        (r"&unk_48F231", '""'),
        (r"\(&off_48F0E4 \+ 2\)", '"N"'),
        (r"\(&off_48F0E8 \+ 2\)", '"B"'),
        (r"\(const char \*\)&off_48F0E4", '(const char *)"Y"'),
        (r"\(const char \*\)&off_48F0E8", '(const char *)"T"'),
        (r"\(_BYTE \*\)&off_48F0E4", '(const char *)"Y"'),
        (r"\(_BYTE \*\)&off_48F0E8", '(const char *)"T"'),
        (r"&off_48F0E4", '"Y"'),
        (r"&off_48F0E8", '"T"'),
        (r"\(TwcOutMgrPadId\)padName", "padName"),
        (r"\(int\)a3 - a2\[12\]", "(int)a3 - (int)a2[12]"),
    ],
    "notes": {
        "TwcPadMonitor_Print": [
            (r"if \( a3 > 0 \)",
             "[INFERRED] register-arg ABI kept from the decompilation "
             "(refTime in esi:edi); a2 is Hex-Rays' const char ** view of the "
             "TwcPadMonitor struct (DWARF: TwcPadMonitor *self) -- its 4-byte "
             "slots are read both as strings and as integers, so slot casts "
             "(unsigned int)a2[N] are kept and one int-slot subtraction is "
             "cast explicitly"),
        ],
        "TwcPadMonitor_probe": [
            (r'"Y"',
             "[INFERRED] flag strings recovered from the binary: 'Y' at 0x48F0E4, "
             "'N' at 0x48F0E6, 'T' at 0x48F0E8, 'B' at 0x48F0EA (ff=%s, rff=%s "
             "columns); decompiler labels were off_48F0E4/off_48F0E8"),
        ],
        "TwcPadMonitorMgr_InstallStatsProbeByElement": [
            (r"padName\)",
             "[INFERRED] decompiler cast noise (TwcOutMgrPadId) on the pad-name "
             "argument removed; gst_element_get_static_pad takes const gchar *"),
        ],
        "TwcPadMonitor_PrintPools": [
            (r"m128i_i64\[0\] \* 0\.00000095367432",
             "[INFERRED] * (1/2^20) = bytes -> MB conversion via the "
             "decompiler's double/int64 temporary"),
        ],
    },
}

# ===========================================================================
FILES["TwcTsMpe.c"] = {
    "title": "TwcTsMpeUdp/TwcTsMpeTx/TwcTsMpePcapTx: MPE-over-TS UDP datagram "
             "reassembly, UDP re-transmission and PCAP capture",
    "header_comment": """\
Datagram plumbing for the Star-data / DPI paths (MPE = multi-protocol
encapsulation: UDP datagrams carried in DSM-CC sections of the TS).

  TwcTsMpeUdp    -- reassembles one UDP datagram per configured PID from TS
                    packets (continuity tracking -> numCcErrors, section
                    completeness -> numIncomplete/numBadLen, per-destination
                    stats). Each instance carries a TwcTsMpeFilter table that
                    decides which datagrams it wants (filter on dst
                    mcBgn/mcEnd/portBgn/portEnd -- see the
                    "Filter pid,mcBgn,mcEnd,portBgn,portEnd" command help).
  TwcTsMpeTx     -- sends completed datagrams out over a Winsock UDP socket
                    (per-destination TTL/broadcast options and byte/packet
                    counters); TwcTsMpeTx_Se_Compare sorts destination stats.
  TwcTsMpePcapTx -- debug tap writing the datagrams to a PCAP file ("wb").

Dump() prints the "pid/maxUdpLen/numTpPkts/numGoodUdpPkts/..." stat block;
TwcTx_DestStatsEnable toggles the "Destinations:" per-endpoint printout
("%25s %10u %6.1f" rows). Errors print as "TwcTsMpe: ..." messages.

The originals come from I2jGstLib/TwcTsMpe.[ch]; socket calls are Winsock2.""",
    "title_short": "",
    "includes": ["glib.h", "winsock2.h", "stdio.h"],
    "summaries": {
        "TwcTsMpeUdp_Init":
            "init a reassembly slot for one PID (max datagram maxUdpLen), "
            "zero its counters",
        "TwcTsMpeUdp_SetFilters":
            "attach the TwcTsMpeFilter acceptance table (numFilters entries)",
        "TwcTsMpeUdp_Destroy":
            "free the reassembly buffer and counters of one slot",
        "TwcTsMpeUdp_HandlePacket":
            "feed one TS packet of the PID: continuity/length checks, section "
            "reassembly, UDP header extraction; 1 = a good datagram was "
            "completed into self->udp",
        "TwcTsMpeUdp_Dump":
            "print the pid/maxUdpLen/counter stat block (and last src/dst)",
        "TwcTsMpeTx_Init":
            "init a UDP sender: socket buffer size + TTL config slots",
        "TwcTsMpeTx_Start":
            "WSAStartup + create/configure the UDP socket (ttl, mc ttl, "
            "broadcast, sockTxBufLen); 0 on success",
        "TwcTsMpeTx_Stop":
            "tear the socket down",
        "TwcTsMpeTx_SendUdp":
            "send one reassembled datagram to its destination, updating the "
            "per-destination stats for the given pid",
        "TwcTx_DestStatsEnable":
            "enable/disable per-destination Tx statistics collection",
        "TwcTsMpeTx_Dump":
            "print the sender config + the 'Destinations:' per-endpoint table",
        "TwcTsMpeTx_Se_Compare":
            "qsort comparator over destination stat entries (by address/port)",
        "TwcTsMpePcapTx_Init":
            "open a PCAP capture file (option/filename) for the datagram tap",
        "TwcTsMpePcapTx_Start": "start capturing (0 on success)",
        "TwcTsMpePcapTx_Stop": "stop capturing / close the capture file",
        "TwcTsMpePcapTx_SendUdp":
            "write one datagram to the PCAP file",
    },
    "notes": {
        "TwcTsMpeUdp_HandlePacket": [
            (r"numCcErrors",
             "MPE sections ride in TS packets of self->pid; the counter names "
             "are the DWARF fields (see include/TwcTsMpe.h)"),
        ],
        "TwcTsMpeTx_Dump": [
            (r"\(\(int \*\)self\)\[5\]",
             "[INFERRED] the body reads TwcTsMpeTx fields as 4-byte slots "
             "through the parameter (decompiler typing; DWARF param: "
             "TwcTsMpeTx *self) -- slot 5 holds the destination-stats hash "
             "table"),
            (r"%25s %10u %6\.1f",
             "[INFERRED] per-destination printout: the third column is a "
             "byte-rate derived from the packed 64-bit counter split across "
             "the two 32-bit stats slots; one divisor is cast through gint64 "
             "to undo the decompiler's pointer typing"),
        ],
    },
    "replacements": [
        (r"\(double\)v4->pl_ports->vid_inp_sel",
         "(double)(gint64)v4->pl_ports->vid_inp_sel"),
        (r"if \( self\[5\] != 0 \)", "if ( ((int *)self)[5] != 0 )"),
        (r"g_hash_table_iter_init\(&iter, self\[5\]\)",
         "g_hash_table_iter_init(&iter, *(GHashTable **)((int *)self + 5))"),
    ],
}

# ===========================================================================
FILES["TwcGfxSrc.c"] = {
    "title": "twcgfxsrc: GStreamer push source producing Viz graphics frames "
             "from the TwcVizGst shared memory",
    "header_comment": """\
GStreamer element "twcgfxsrc" (GstPushSrc subclass, plugin metadata
"Source Element for Viz Graphics" / long name "Source/TwcVizGfx", element
rank from gfxsrc_init/plugin registration: twc_gfx_src_install()).
Classification "Source", author "Michael Rubinstein <mrubinstein@weather.com>",
origin http://weather.com/, licence LGPL, version 0.0.1.

It pulls composited graphics frames out of the Viz host side-channel
(TwcVizGstClient shared memory, attached with TwcGfxSrc_SetVizGstClient) and
emits one GstBuffer per frame (twc_gfx_src_create): buffers are wrapped around
the shm frame slot with a destroy-notify that returns the slot
(twc_gfx_src_buffer_destroy_notify). Timing follows the shm timestamps
("framesAhead=%d"); stale frames are dropped ("TwcGfxSrc: drop buf, now=%d,
age=%d ms.") and blank frames are announced ("Blank frame ts=%d ms.");
a resync prints "GfxSrc: Resync".

Properties (get/set_property, IDs via file-local enum in the original .c):
    vidWidth / vidHeight   -- output frame dimensions
    vidOffset / audOffset  -- A/V offsets applied to buffer timestamps
    (property names as shipped; see twc_gfx_src_get/set_property)

Caps: fixed to the shm frame format (twc_gfx_src_get_caps); unlock/unlock_stop
implement the GstBaseSrc unblocking protocol so create() can be interrupted
between frames; start/stop arm/disarm the frame pump.""",
    "includes": ["glib.h", "gst/gst.h", "gst/base/gstpushsrc.h", "TwcVizGst.h"],
    "summaries": {
        "twc_gfx_src_class_intern_init":
            "GClassInitFunc: install the GstBaseSrc/GstPushSrc vfuncs "
            "(create/get_caps/start/stop/unlock/unlock_stop) + get/set_property",
        "gfxsrc_init":
            "plugin init: register the twcgfxsrc element with GStreamer "
            "(prints 'Failed to install GfxSrc' on error)",
        "twc_gfx_src_buffer_destroy_notify":
            "GDestroyNotify: return the shm frame slot once downstream is "
            "done with the buffer",
        "twc_gfx_src_create":
            "GstPushSrc create vfunc: wait for the next Viz frame in shm, "
            "wrap it in a buffer (with drop/resync/blank handling)",
        "twc_gfx_src_finalize": "free the instance state on object destruction",
        "twc_gfx_src_get_caps":
            "GstBaseSrc get_caps vfunc: the shm frame caps (optionally "
            "filtered)",
        "twc_gfx_src_get_property": "GObject property getter (vidWidth/Height/"
            "vidOffset/audOffset)",
        "twc_gfx_src_init": "instance init: defaults for the frame-pump state",
        "twc_gfx_src_install": "one-time element registration helper",
        "twc_gfx_src_set_property": "GObject property setter",
        "twc_gfx_src_start": "GstBaseSrc start vfunc: arm the frame pump",
        "twc_gfx_src_stop": "GstBaseSrc stop vfunc: disarm and flush",
        "twc_gfx_src_unlock": "unblock create() (shutdown of the wait)",
        "twc_gfx_src_unlock_stop": "re-arm the wait after an unlock",
        "twc_gfx_src_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"TwcGfxSrc\"",
        "TwcGfxSrc_SetVizGstClient":
            "attach the TwcVizGstClient (shared-memory frame source)",
    },
    "notes": {
        "twc_gfx_src_create": [
            (r"framesAhead=",
             "frame pacing debug print (frames ahead of the shm clock)"),
        ],
        "TwcGfxSrc_SetVizGstClient": [
            (r"struct _TwcVizGstClient \*",
             "DWARF struct tag kept (typedef TwcVizGstClient lives in "
             "TwcVizGst.h)"),
        ],
    },
    "replacements": [
        (r"(?<!struct )\b_TwcVizGstClient \*", "struct _TwcVizGstClient *"),
    ],
}

# ===========================================================================
FILES["TwcVideoAyuvToNv12.c"] = {
    "title": "twcvideoayuvtonv12: GstVideoFilter converting packed AYUV to "
             "NV12 with trims and pluggable chroma siting",
    "header_comment": """\
GStreamer element "twcvideoayuvtonv12" ("Video Format Converter", origin
http://weather.com/): a GstVideoFilter that converts packed 32-bit AYUV input
to planar NV12 output for the Mistral/encoder path.

Caps negotiation (twc_video_ayuvtonv12_transform_caps / fixate_caps /
transform_dimension_value): AYUV<->NV12 with width/height passthrough;
set_info validates the pair ("input and output formats do not match").
transform_frame does the conversion row by row with the configured chroma
algorithm; transform_meta/filter_meta forward metadata selectively.

ELEMENT PROPERTIES (g_object_class_install_property; PROP_* ids from the
file-local enum, DWARF):
    trim-left  (PROP_TRIM_LEFT,  int, default 0) -- pixels trimmed left
    trim-right (PROP_TRIM_RIGHT, int, default 0) -- pixels trimmed right
    pad-bottom (PROP_PAD_BOTTOM, int, default 0) -- "Pad Botom of frame" rows
    chroma-alg (PROP_CHROMA_ALG, int, default 0) -- "Chroma Algroithm" selector

Per-frame CPU cost is printed in debug builds:
"twcvideoayuvtonv12 CPU: %5.3f ms/frame, %5.3f%%". finalize frees the
conversion tables.""",
    "includes": ["glib.h", "gst/gst.h", "gst/video/video.h",
                 "gst/base/gstbasetransform.h", "gst/video/gstvideofilter.h"],
    "extra_statics": [
        "/* SIMD shuffle constants recovered from the binary .rdata\n"
        " * (PSHUFB masks selecting chroma bytes out of packed AYUV): */",
        "static const __m128i xmmword_4A0110 = { .m128i_i8 = {\n"
        "    (char)0x80,(char)0x80,(char)0x80,(char)0x80,(char)0x80,(char)0x80,"
        "(char)0x80,(char)0x80,\n"
        "    (char)0x80,(char)0x80,(char)0x80,(char)0x80,0x01,0x05,0x09,0x0d } };",
        "static const __m128i xmmword_4A0120 = { .m128i_i8 = {\n"
        "    (char)0x80,(char)0x80,(char)0x80,(char)0x80,(char)0x80,(char)0x80,"
        "(char)0x80,(char)0x80,\n"
        "    (char)0x80,(char)0x80,(char)0x80,(char)0x80,0x02,0x03,0x0a,0x0b } };",
    ],
    "summaries": {
        "twc_video_ayuvtonv12_class_intern_init":
            "GClassInitFunc: install the transform vfuncs + the four properties",
        "twc_video_ayuvtonv12_filter_meta":
            "GstBaseTransform filter_meta: decide which input metadata APIs "
            "are worth copying to the output",
        "twc_video_ayuvtonv12_finalize": "free the instance conversion tables",
        "twc_video_ayuvtonv12_fixate_caps":
            "fixate output caps against the input AYUV geometry",
        "twc_video_ayuvtonv12_get_property":
            "getter for trim-left/trim-right/pad-bottom/chroma-alg",
        "twc_video_ayuvtonv12_init": "instance init: defaults (trims 0)",
        "twc_video_ayuvtonv12_install": "one-time element registration helper",
        "twc_video_ayuvtonv12_set_property":
            "setter for trim-left/trim-right/pad-bottom/chroma-alg",
        "twc_video_ayuvtonv12_set_info":
            "validate + store the input/output GstVideoInfo pair",
        "twc_video_ayuvtonv12_transform_caps":
            "AYUV<->NV12 caps transform with width/height passthrough",
        "twc_video_ayuvtonv12_transform_dimension_value":
            "helper adjusting one caps dimension for the format delta",
        "twc_video_ayuvtonv12_transform_frame":
            "the AYUV -> NV12 conversion (row loop with chroma siting + "
            "trims/pad)",
        "twc_video_ayuvtonv12_transform_meta":
            "copy allowed metadata from input to output buffer",
        "twc_video_ayuvtonv12_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"TwcVideoAyuvToNv12\"",
        "plugin_init": "GstPluginInit: register the twcvideoayuvtonv12 element",
    },
    "replacements": [
        (r"GMutex v24", "guint64 v24"),
        (r"= \(GMutex\)\(", "= (guint64)("),
        (r"\(GMutex \*\)", "(guint64 *)"),
        (r"v24\.i\[0\]", "(int)v24"),
        (r"v22 = ticksPerSec;", "v22.QuadPart = ticksPerSec;"),
        (r"ticksPerSec\.QuadPart == 0", "ticksPerSec == 0"),
        (r"QueryPerformanceFrequency\(&ticksPerSec\)",
         "QueryPerformanceFrequency((PLARGE_INTEGER)&ticksPerSec)"),
        (r"\(g_class \+ filter", "((int)g_class + filter"),
        (r"4 \* g_class", "4 * (int)g_class"),
    ],
    "notes": {
        "twc_video_ayuvtonv12_transform_frame": [
            (r"guint64 v24",
             "[INFERRED] the frame-CPU accumulator: Hex-Rays typed this 64-bit "
             "temporary as GMutex (DWARF union); normalized to guint64 -- "
             "v24.i[0] reads its low 32 bits"),
            (r"g_class",
             "[INFERRED] 'g_class' holds a row-stride/count value, not a "
             "GTypeClass pointer (decompiler name kept from the register "
             "allocation); cast to int for the stride math"),
        ],
        "twc_video_ayuvtonv12_set_info": [
            (r"QueryPerformanceCounter",
             "Win32 perf-counter timing for the 'CPU: ms/frame' print; "
             "ticksPerSec is the file-scope cache of "
             "QueryPerformanceFrequency (LARGE_INTEGER aliasing kept from the "
             "decompilation)"),
        ],
    },
}

# ===========================================================================
FILES["gstdbyenc.c"] = {
    "title": "dbyenc GStreamer element: Dolby Digital (AC-3) audio encoder "
             "(GstAudioEncoder subclass wrapping the TWC Ac3Enc)",
    "header_comment": """\
GStreamer element "dbyenc" ("GstDbyEnc", origin http://weather.com/): a
GstAudioEncoder subclass that encodes PCM to Dolby Digital (AC-3) through the
in-house TwcAc3Enc (I2jGstLib/DolbyEncoder/TwcAc3Enc.c). Output caps
"audio/x-ac3"; input is linear PCM (gst_dby_enc_getcaps).

ELEMENT PROPERTIES -- 42 GObject properties (PROP_* ids are the file-local
enum, DWARF; install order == id). The complete id list is in the
"File-local enum" block of src/gstdbyenc.c; the property names/nicks/nicks
recovered from the g_param_spec_* calls are:

  debug-str        "debug command"    -- PROP_DEBUG_STR command string
  bitstream-mode                      -- enum (PROP_BITSTREAM_MODE)
  dialnorm / "dial-norm"      uint  0..31     default 24  ("Dialog normalization in -db")
  center-mix-level                    -- enum
  surround-mix-level   "Surround Downmix level"      enum
  dolby-surround-mode "Dolby surround mode"         enum
  production-mix-level "Production mixing level"    uint 0..31   default 25
  extended-bitstream-1 "Extended bitstream 1"       boolean, default TRUE
  LtRt-center-mix-level / LtRt-surround-mix-level   enums, default 4
  LoRo-center-mix-level / LoRo-surround-mix-level   enums, default 4
  extended-bitstream-2 "Extended bitstream 2"       boolean, default TRUE
  dolby-surround-ex-mode / dolby-headphone-mode     enums, default 0
  surround-phase-shift "90 degree phase shift"      boolean, default FALSE
  surround-attenuation-filter                       boolean, default FALSE
  DRC-line-profile / DRC-RF-profile                enums, default 1
  bitrate "bit-rate"   uint 32000..640000  default 448000
  fixed-stereo-enc     boolean, default FALSE
  adc-type, bandwidth-filter, channel-bandwidth, channel-map, channel-mask,
  coding-mode, copyrighted, coupling, dec-acmod, dec-lfeon, deemphasis-filter,
  delay, dialnorm, lang, pcm-delay, byte-swap-ac3 ... (remaining ids of the
  42-entry PROP_* enum; enum-typed specs use lazy GEnumValue registrations
  "enum_type_46788..." compiler statics)

DRC modes / downmix selectors use the GEnumValue tables ("GstDbyEncDrcOpt"
etc.); "auto" is the automatic DRC option. dec-acmod/dec-lfeon mirror the
decoder status; byte-swap-ac3 toggles endian swap of the bitstream.

gst_dby_enc_handle_frame pushes PCM through the encoder and emits A/52
frames ("Preparing..."-style debug via PROP_DEBUG_STR); pre_push tags output
buffers; sink_event handles EOS/flush. twc_dby_enc_install() registers the
element; twc_dby_enc_plugin_init is the GstPluginInit entry.

Traceability: DWARF CU ../I2jGstLib/DolbyEncoder/gstdbyenc.c; instance struct
GstDbyEnc (gstdbyenc.h) + channel-map table DbyChanMapEnt (declared in this
.c at line 40).""",
    "includes": ["glib.h", "gst/gst.h", "gst/audio/audio.h",
                 "gst/audio/gstaudioencoder.h", "TwcDolbyDecoderApi.h"],
    "summaries": {
        "gst_dby_enc_apply_parameters":
            "push the 42 property values into the TwcAc3Enc configuration for "
            "the negotiated GstAudioInfo",
        "gst_dby_enc_class_intern_init":
            "GClassInitFunc: parent class cache + GstAudioEncoder vfuncs "
            "(start/stop/set_format/getcaps/handle_frame/pre_push/sink_event/"
            "finalize) + get/set_property + the property table",
        "gst_dby_enc_finalize": "free encoder state on object destruction",
        "gst_dby_enc_get_property":
            "GObject getter across the 42-property table (invalid id -> "
            "G_PARAM_SPEC warning)",
        "gst_dby_enc_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"GstDbyEnc\"",
        "gst_dby_enc_getcaps":
            "GstAudioEncoder getcaps: PCM in, audio/x-ac3 out (filtered)",
        "gst_dby_enc_handle_frame":
            "encode one PCM input buffer into AC-3 output buffer(s)",
        "gst_dby_enc_init": "instance init: encoder defaults",
        "gst_dby_enc_pre_push":
            "GstAudioEncoder pre_push: final buffer metadata/flags before push",
        "gst_dby_enc_set_format":
            "negotiated input format -> encoder setup (apply_parameters)",
        "gst_dby_enc_set_property":
            "GObject setter across the property table (side-effect: live "
            "re-apply to the encoder)",
        "gst_dby_enc_sink_event": "handle sink events (EOS/flush/tag)",
        "gst_dby_enc_start": "open the TwcAc3Enc encoder instance",
        "gst_dby_enc_stop": "close and free the encoder instance",
        "twc_dby_enc_install": "one-time element registration helper",
        "twc_dby_enc_plugin_init": "GstPluginInit: register the dbyenc element",
    },
    "notes": {
        "gst_dby_enc_class_intern_init": [
            (r"enum_type_",
             "lazy GEnumValue registrations for the enum-typed properties "
             "(GstDbyEncDrcOpt et al.; compiler-generated statics)"),
        ],
    },
    "extra_statics": [
        "static const gchar *CSWTCH_91[];  /* compiler-generated string table\n"
        " * (values in .rdata; [NOT-RECOVERED] as a named DWARF object) */",
    ],
    "replacements": [
        (r"\(int\)&unk_4996FE", '(gpointer)""'),
        (r"\(int\)&unk_49E560", '(gpointer)""'),
        (r"&unk_4996FE", '""'),
    ],
}

# ===========================================================================
FILES["TwcDbyDec.c"] = {
    "title": "twcdbydec GStreamer element: Dolby Digital (AC-3) decoder with "
             "DRC modes and stereo downmix (GstAudioDecoder subclass over the "
             "DolbyDec SDK)",
    "header_comment": """\
GStreamer element "twcdbydec" ("TwcDbyDec"): GstAudioDecoder subclass decoding
AC-3 ("DolbyDecoderPool" instance pool) through the Dolby decoder SDK
(TwcDolbyDecoderApi / dby_dec_api). Supports dynamic-range compression modes,
stereo downmix selection and error concealment; decoded PCM is copied out in
2/6/N-channel x 16/32-bit variants (twc_dby_dec_copy_out_*).

ELEMENT PROPERTIES (9; PROP_* ids from the file-local enum, DWARF; spec
names/nicks/defaults recovered from the g_param_spec_* calls):
    debug-str   (PROP_DEBUG_STR,   string)  blurb "debug command"
    drc-mode    (PROP_DRC_MODE,    enum)    "Dynamic Range Compression Mode"
    stereo-downmix (PROP_STEREO_DOWNMIX, enum) "Type of downmixing"
    drc-high    (PROP_DRC_HIGH,    uint 0..100, default 100)
                "Dynamic range high factor in %"
    drc-low     (PROP_DRC_LOW,     uint 0..100, default 100)
                "Dynamic range low factor in %"
    pcm-scale   (PROP_PCM_SCALE,   int -26..-20, default -20) "PCM Scale Factor"
    error-conceal-enable (PROP_ERROR_CONCEAL_ENABLE, boolean, default TRUE)
                "Error Concealment Enable"
    error-conceal-max-repeats (PROP_ERROR_CONCEAL_MAX_REPEATS,
                uint 0..(guint)-1, default 60) "Error concealment max repeats"
    fixed-stereo-enc (PROP_FIXED_STEREO_ENC, boolean, default FALSE)

Runtime API folded into the decoder: twc_dby_dec_api_apply_dyn_params re-applies
the dynamic parameters (DRC/scale) to the SDK; twc_dby_dec_process_ac3_header
parses the AC-3 sync frame for rate/channels ("rate"/"channels" debug);
twc_dby_dec_find_compatible_downstream_format negotiates output caps.
SDK errors print "Set output param failed with %d", "Set process param failed
with %d", "processtimeslice error: %d", "add bytes failed with %d".

Element lifecycle: twc_dby_dec_install() / twc_dby_dec_plugin_init register the
element ("twcdbydec"); start/stop manage the SDK instance pool; handle_frame
decodes one AC-3 frame per input buffer; pre_push stamps the output buffer.""",
    "includes": ["glib.h", "gst/gst.h", "gst/audio/audio.h",
                 "gst/audio/gstaudiodecoder.h", "dby_dec_api.h"],
    "summaries": {
        "twc_dby_dec_api_apply_dyn_params":
            "re-apply the dynamic parameters (DRC mode/high/low, pcm-scale) to "
            "the Dolby SDK instance",
        "twc_dby_dec_class_intern_init":
            "GClassInitFunc: GstAudioDecoder vfuncs + get/set_property + the "
            "9-entry property table",
        "twc_dby_dec_copy_out_2_s16": "copy 2-channel S16 PCM to the output buffer",
        "twc_dby_dec_copy_out_2_s32": "copy 2-channel S32 PCM to the output buffer",
        "twc_dby_dec_copy_out_6_s16": "copy 6-channel (5.1) S16 PCM out",
        "twc_dby_dec_copy_out_6_s32": "copy 6-channel (5.1) S32 PCM out",
        "twc_dby_dec_copy_out_dummy": "no-op copy-out (unhandled layout)",
        "twc_dby_dec_copy_out_n_s16": "copy N-channel S16 PCM out",
        "twc_dby_dec_copy_out_n_s32": "copy N-channel S32 PCM out",
        "twc_dby_dec_get_property":
            "getter across the 9 properties (invalid id -> warning naming the "
            "property)",
        "twc_dby_dec_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of \"TwcDbyDec\"",
        "twc_dby_dec_handle_frame":
            "decode one AC-3 access unit to PCM (SDK processtimeslice + "
            "copy_out dispatch)",
        "twc_dby_dec_init": "instance init: defaults (error concealment on, ...)",
        "twc_dby_dec_install": "one-time element registration helper",
        "twc_dby_dec_plugin_init": "GstPluginInit: register the twcdbydec element",
        "twc_dby_dec_pre_push":
            "GstAudioDecoder pre_push: stamp output buffer before push",
        "twc_dby_dec_set_format":
            "input caps -> configure the SDK (rate/channels/format)",
        "twc_dby_dec_set_property":
            "setter across the 9 properties; dynamic ones re-applied live via "
            "twc_dby_dec_api_apply_dyn_params",
        "twc_dby_dec_start": "acquire a decoder from the DolbyDecoderPool",
        "twc_dby_dec_stop": "release the decoder back to the pool",
    },
    "notes": {
        "twc_dby_dec_process_ac3_header": [
            (r"rate",
             "AC-3 sync-frame header parse: fscod/frmsizecod -> sample rate, "
             "acmod/lfeon -> channel count (fields per DWARF struct "
             "TwcA52b_ebsi_s)"),
        ],
    },
    "replacements": [
        (r"\(int\)&unk_49E560", '(gpointer)""'),
        (r"&unk_49E560", '""'),
        (r"\*v8\+\+ = ", "*(guint8 *)v8++ = "),
        (r"\b_TwcDolbyDecoderApi_udc_addbytes\b", "udc_addbytes"),
        (r"ticksPerSec\.u\.HighPart", "HIDWORD(ticksPerSec)"),
        (r"ticksPerSec\.u\.LowPart", "LODWORD(ticksPerSec)"),
        (r"= ticksPerSec;", ".QuadPart = ticksPerSec;"),
        (r"ticksPerSec\.QuadPart == 0", "ticksPerSec == 0"),
    ],
}

# ===========================================================================
FILES["TwcInputSelector.c"] = {
    "title": "twc-input-selector GStreamer element: N-to-1 input stream selector "
             "with timed switching, sticky-event forwarding and buffer caching",
    "header_comment": """\
GStreamer element "twc-input-selector" ("An input stream selector element",
origin http://weather.com/): a fork/extension of the gst-plugins-base
inputselector, with TWC additions for frame-accurate switches between the
broadcast/file/graphics legs of the pipeline.

Two GTypes: TwcInputSelector (the element) and TwcSelectorPad (its request
pads). Public control API (also reachable from I2jPipeline's console):
    TwcInputSelector_TimedSwitch(sel, pad, switch_time)  -- switch at running time
    TwcInputSelector_TimedSwitchPending(sel)            -- query pending switch
    TwcInputSelector_SwitchNextFrom(sel, from_pad)      -- advance to the next pad
    TwcInputSelector_FlushPad(sel, pad, flush)          -- flush control

ELEMENT PROPERTIES (element, PROP_* ids from the file-local enum, DWARF):
    n-pads        (PROP_N_PADS,        uint  ro)  "Number of Pads"
    active-pad    (PROP_ACTIVE_PAD,    object)    "Active pad"
    sync-streams  (PROP_SYNC_STREAMS,  boolean, default TRUE)  "Sync Streams"
    sync-mode     (PROP_SYNC_MODE,     enum, default 0)  "Sync mode"
                  (GstInputSelectorSyncMode, TwcInputSelector.h:66)
    cache-buffers (PROP_CACHE_BUFFERS, boolean, default FALSE) "Cache Buffers"

PAD PROPERTIES (TwcSelectorPad, PROP_PAD_* ids):
    running-time (PROP_PAD_RUNNING_TIME) running time of the pad
    tags         (PROP_PAD_TAGS, boxed)  "Tags"
    active       (PROP_PAD_ACTIVE, boolean, default FALSE) "Active"
    always-ok    (PROP_PAD_ALWAYS_OK, boolean, default TRUE) "Always OK"

SIGNALS (file-local SIGNAL_* enum):
    "block"  (SIGNAL_BLOCK)  -- emitted around blocking/switch transitions
    "switch" (SIGNAL_SWITCH) -- emitted when the active pad changes

Buffer flow: gst_selector_pad_chain on each sink pad; non-active pads cache
buffers ("Cache Buffers" mode: gst_selector_pad_cache_buffer, "Freeing cached
buffers", gst_input_selector_cleanup_old_cached_buffers) so the switch can
replay from cache without a gap. gst_input_selector_wait_running_time blocks
pushing until the pad's running time catches up ("running time: ..." /
"peer latency min/max..." debug). Sticky events are re-sent per pad
(forward_sticky_events / gst_selector_pad_iterate_linked_pads); latency is
aggregated through the gst_input_selector_query path. TwcEvtFwd_EvalEventType
classifies GstEventTypes into the TwcEvtFwd forwarding policy
(TwcEvtFwd_ShouldFwd).""",
    "includes": ["glib.h", "gst/gst.h"],
    "summaries": {
        "TwcEvtFwd_EvalEventType":
            "map a GstEventType to its TwcEvtFwd forwarding policy class",
        "TwcEvtFwd_ShouldFwd":
            "TRUE when events of this type must be forwarded across a switch",
        "TwcInputSelector_FlushPad":
            "flush one pad's queue/cache (public control API)",
        "TwcInputSelector_SwitchNextFrom":
            "schedule a switch to the pad following from_pad",
        "TwcInputSelector_TimedSwitch":
            "switch to pad at the given running time (frame-accurate)",
        "TwcInputSelector_TimedSwitchPending":
            "TRUE while a timed switch is still pending",
        "forward_sticky_events":
            "GstPadForeachFunction pushing sticky events to the newly linked "
            "downstream side",
        "gst_input_selector_activate_sinkpad":
            "resolve which sinkpad becomes active (or the default)",
        "gst_input_selector_active_pad_changed":
            "notify handler keeping the 'active-pad' property and the pad "
            "state in sync",
        "gst_input_selector_block":
            "block all sinkpads (returns the block generation time)",
        "gst_input_selector_change_state":
            "GstElement state change vfunc",
        "gst_input_selector_class_intern_init":
            "GClassInitFunc: element vfuncs + properties + signals",
        "gst_input_selector_dispose": "drop pad/object references",
        "gst_input_selector_event":
            "src-pad event handler (latency/seek/tag aggregation)",
        "gst_input_selector_finalize": "free the selector state",
        "gst_input_selector_get_property":
            "getter for n-pads/active-pad/sync-streams/sync-mode/cache-buffers",
        "gst_input_selector_init": "instance init: defaults, pad list",
        "gst_input_selector_query":
            "src-pad query handler (latency/position/duration aggregation)",
        "gst_input_selector_release_pad": "release a request pad",
        "gst_input_selector_request_new_pad": "create a TwcSelectorPad request pad",
        "gst_input_selector_set_active_pad":
            "switch the active pad (emits the 'switch' signal)",
        "gst_input_selector_set_property":
            "setter for the element properties",
        "gst_selector_pad_chain":
            "chain function on a selector pad: forward/cache/drop per active "
            "state and sync mode",
        "gst_selector_pad_class_intern_init":
            "GClassInitFunc for TwcSelectorPad (pad properties)",
        "gst_selector_pad_event":
            "per-pad event handler (sticky-event bookkeeping, segment)",
        "gst_selector_pad_finalize": "free per-pad state incl. cached buffers",
        "gst_selector_pad_get_property":
            "getter for running-time/tags/active/always-ok",
        "gst_selector_pad_get_running_time":
            "running time of the next buffer on this pad",
        "gst_selector_pad_init": "instance init for a selector pad",
        "gst_selector_pad_iterate_linked_pads":
            "GstPadIterateLinkedPadsFunction for the selector's src side",
        "gst_selector_pad_query": "per-pad query handler (running-time etc.)",
        "gst_selector_pad_set_property":
            "setter for running-time/tags/active/always-ok",
        "plugin_init": "GstPluginInit: register twc-input-selector",
        "twc_input_selector_install": "one-time element registration helper",
    },
    "notes": {
        "gst_selector_pad_chain": [
            (r"cache_buffer",
             "buffer caching path for cache-buffers mode: non-active pads stash "
             "buffers (bounded) and replay them across a switch"),
        ],
    },
    "replacements": [
        (r"\(v9 & v8\)", "((guint32)v9 & (guint32)v8)"),
        (r"\(v8 & control_bindings\)",
         "((guint32)v8 & (guint32)control_bindings)"),
    ],
}

# ===========================================================================
FILES["mpegtsbase.c"] = {
    "title": "TwcMpegTSDemuxBase: shared base class for the TWC MPEG-TS demuxers "
             "(PSI table handling, program/stream bookkeeping, push+pull modes)",
    "header_comment": """\
"twcmpegtsdemuxbase" is the GObject base class behind the TWC fork of the
GStreamer MPEG-TS demuxers (tsdemux/mpegtsparse live in sibling CUs). It owns
the TS packet loop, PSI (PAT/PMT) parsing and the program/stream model; the
subclasses fill in the pad creation through the callbacks table
(GstMpegTSBaseCallbacks, declared ../I2jGstLib/TwcPcr.c:41 -- the TwcPcr
integration point).

ELEMENT PROPERTY (ARG_* ids from the file-local enum, DWARF):
    dpi-pids (PROP_DPI_PIDS=1, string) -- "Send DPI for, comma separated ..."
      PID list carved out for DPI/SCTE data

SIGNAL:
    "set-callbacks" (SIGNAL_SET_CALLBACKS) -- vfunc-style callbacks install
      (also reachable as mpegts_base_set_callbacks)

Data model (GstStructure fields surfaced in debug):
    programs: { program-number, pcr-pid, streams: [ { pid, stream-type, ... } ] }

Processing: mpegts_base_loop pulls in pull mode ("wrong BASE_MODE_PUSHING mode
in pull loop"), mpegts_base_chain pushes in push mode; sections are collected
per PID (mpegts_base_is_psi) and dispatched to mpegts_base_handle_psi
(mpegts_base_apply_pat / apply_pmt add/remove programs and streams;
"program_number : %d, pmt_pid : %d"). Seeks: mpegts_base_handle_seek_event
("subclass has no seek implementation", "upstream handled SEEK event",
"sending flush stop"); sink_activate/sink_activate_mode switch push/pull;
change_state resets on PAUSED->READY. Descriptors are exposed with
mpegts_get_descriptor_from_program/stream. The element rank/registration is in
gst_mpegtsbase_plugin_init.""",
    "includes": ["glib.h", "gst/gst.h"],
    "summaries": {
        "foreach_pid_in_program":
            "GHFunc visiting each stream PID of one program (PIDLookup helper)",
        "gst_mpegtsbase_plugin_init": "GstPluginInit registration entry",
        "mpegts_base_add_program":
            "create/return the TwcMpegTSDemuxBaseProgram for program_number "
            "(PMT pid)",
        "mpegts_base_chain": "GstPad chain function (push-mode TS input)",
        "mpegts_base_change_state": "GstElement state change vfunc",
        "mpegts_base_class_intern_init":
            "GClassInitFunc: vtable + dpi-pids property + set-callbacks signal",
        "mpegts_base_deactivate_program": "tear a program's streams down",
        "mpegts_base_dispose": "drop program table references",
        "mpegts_base_finalize": "free the program table",
        "mpegts_base_free_program": "free one program + its streams",
        "mpegts_base_get_program": "lookup program by program number",
        "mpegts_base_get_property": "getter for dpi-pids",
        "mpegts_base_get_type":
            "G_DEFINE_TYPE-style lazy GType registration of "
            "\"TwcMpegTSDemuxBase\"",
        "mpegts_base_handle_psi":
            "dispatch a completed PSI section (PAT/PMT apply)",
        "mpegts_base_handle_seek_event":
            "seek handling for the base (subclass override point)",
        "mpegts_base_init": "instance init: program table, packetizer state",
        "mpegts_base_loop":
            "GstPad loop function: pull-mode TS reading ('wrong BASE_MODE_PUSHING "
            "mode in pull loop' on misuse)",
        "mpegts_base_program_add_stream":
            "register one stream (pid/stream_type + stream_info) in a program",
        "mpegts_base_program_remove_stream": "remove one stream from a program",
        "mpegts_base_remove_program": "remove a program by number",
        "mpegts_base_reset": "flush all state (programs, streams, packetizer)",
        "mpegts_base_set_callbacks":
            "install the subclass callbacks (GstMpegTSBaseCallbacks)",
        "mpegts_base_set_property": "setter for dpi-pids",
        "mpegts_base_sink_activate": "GstPad activate vfunc",
        "mpegts_base_sink_activate_mode": "switch push/pull activation",
        "mpegts_base_sink_event": "sink events (FLUSH/EOS/SEGMENT/tags)",
        "mpegts_get_descriptor_from_program":
            "find a descriptor by tag in the program's descriptor loop",
        "mpegts_get_descriptor_from_stream":
            "find a descriptor by tag in the stream's descriptor loop",
        "remove_each_program":
            "GHFunc removing programs during reset (mpegts_base_reset)",
    },
    "notes": {
        "mpegts_base_handle_psi": [
            (r"apply_pat",
             "PAT processing adds/removes programs; PMT processing walks the "
             "stream loop ('streams' / 'program-number' / 'pcr-pid' structures)"),
        ],
    },
    "replacements": [
        (r"\(int\)&unk_4A4714", '(gpointer)""'),
        (r"&unk_4A4714", '""'),
    ],
}

# ===========================================================================
FILES["I2JPipeline.c"] = {
    "title": "I2jPipeline main application: command line, GStreamer pipeline "
             "orchestration, console/telnet debug commands, health/latency "
             "instrumentation",
    "header_comment": """\
The IntelliStar 2 HD transport-stream pipeline application (console PE32;
version string "6.14.1 10/16/2015", build banner "Built Oct 16 2015 12:00:20").
It wires the I2jGstLib elements (TwcInputSelector, TwcDbyDec, dbyenc,
twcvideoayuvtonv12, twcgfxsrc, the TS mux/demux forks, TwcStarDataBin, the
output managers) into a GStreamer pipeline driven from a GLib main loop, and
hosts the debug consoles.

Startup (main): TwcSys_RegisterThread/RegisterPipeline, GStreamer init,
ProcessCommandLine (option tables checked with IntVar_Init/IntVar_Check; help
texts include "Waste memory (in MB)", "Write graph of pipeline to file
<details x>.", "Test exception handler", "MPTS Changes to tee EM Audio and DPI
outputs to unique PIDS when in hd+sd mode..."), pipeline construction, the
GstBus watches (handle_message / on_stream_status), the 1 Hz timer (OneHz),
the health/instrumentation probes (TwcPadMonitorMgr_*) and finally the main
loop. Cleanup() is the [noreturn] orderly-shutdown path.

CONSOLE COMMANDS (ConsoleCommand / TelnetCommand dispatch; command names are
the shipped strings -- the PROP_DEBUG_STR "debug command" property feeds the
same dispatcher):
    status, ver, args, threads, threadsall, threadpri, trace, udtrace,
    seitrace, pos, pcr, mem, pools, probes, probesoff, probeflags, probeds,
    queues, queuelog, elements, einfo, prop, dump, dot, sleep, viz, vizfast,
    mixerperf, flashpop, waste, crash, break, ready, play, pause, udp, ts%d,
    encrates, vitc, p (status lines use "%-10s: %s\n")
plus the argv-like subcommands CMD_status / CMD_vitc / CMD_viz / CMD_encrates
and the "bcstpgmx key,ts,pgm,vidpid,audpid" / "Filter pid,mcBgn,mcEnd,
portBgn,portEnd" configuration forms (ParseDataPids -> I2JPipelineDataPid
filter lists for the Star data bridge; PipelineTs2.cfg / Ts2Enabled side).

I2jPipeline_TsErrGen_* implement the TS error-injector test thread (drop N
packets / switch stream); I2jPipeline_JoinEncoderMulticast manages the encoder
multicast group; I2jPipeline_bcst_overlay_probe + I2jPipeline_bin_do_latency_
func are the GstPadProbe latency instrumentation; DisplaySummary prints the
"%-10s: %s" block under a mask; LogClock prints the clock; vitcSnAligned
validates VITC serial alignment (I2JR_libtsii/TwcShm/TwcVitc.c math).
Telnet* hooks TwcTelnet console clients; TwcSys_RegisterThread/
TwcSys_RemoveDeadThreads track worker threads for the threads commands;
_GetNielsenSid/_GetOmForList/I2jPipeline_AnfSwitchNielsenSid drive Nielsen SID
switching on ANF; _LaunchHelperProcess spawns helper processes
(I2jPipelineUtil.exe); dummy_ret_int/dummy_ret_intp are link anchors.""",
    "includes": ["glib.h", "gst/gst.h", "windows.h", "winsock2.h", "stdio.h",
                 "stdlib.h", "string.h"],
    "local_includes": ["TwcSys.h", "TwcVitc.h", "TwcPadMonitor.h", "TwcTsMpe.h",
                       "TwcStarDataBin.h", "TwcEss.h", "TwcMultiOutMgr.h"],
    "extra_statics": [
        "static const char *wild;  /* [INFERRED] parameter of the inlined CMD_*\n"
        " * helpers (e.g. CMD_threads(self, wild)) whose bodies Hex-Rays folded\n"
        " * into the command dispatch; the value is not recoverable here */",
    ],
    "replacements": [
        (r"\bdummy_int_wk(\s*)=(?!=)", r"*(int *)&dummy_int_wk\1="),
        (r"\w+ = \(I2JPipeline \*\)g_assertion_message_expr\(",
         "g_assertion_message_expr("),
        (r"\(&off_4AAB44 \+ 2\)", '"N"'),
        (r"\(const char \*\)&off_4AAB44", '(const char *)"Y"'),
        (r"\(guint8 \*\)&off_4AAB44", '(const char *)"Y"'),
        (r"&off_4AAB44", '"Y"'),
    ],
    "summaries": {
        "CMD_encrates": "console: print/adjust encoder rates",
        "CMD_status": "console: print pipeline status lines",
        "CMD_vitc": "console: print the current VITC/timecode state",
        "CMD_viz": "console: print the Viz graphics state",
        "Cleanup": "noreturn orderly shutdown: stop pipeline, log reason, exit",
        "ConsoleCommand": "dispatch one console/telnet command line",
        "DisplaySummary": "print the '%-10s: %s' summary block under mask",
        "I2jPipeline_AnfSwitchNielsenSid":
            "switch the Nielsen SID at the given PTS when ANF toggles",
        "I2jPipeline_ConsoleHandler":
            "Win32 console ctrl handler (Ctrl-C etc.) -> Cleanup",
        "I2jPipeline_DistributeTraceFlags":
            "fan the trace/debug flags out to the elements (debug-str "
            "properties)",
        "I2jPipeline_JoinEncoderMulticast":
            "join/leave the encoder output multicast group",
        "I2jPipeline_TsErrGen_Drop": "error-injector: drop N TS packets",
        "I2jPipeline_TsErrGen_SetStream": "error-injector: pick the target stream",
        "I2jPipeline_TsErrGen_Start": "spawn the error-injector thread",
        "I2jPipeline_TsErrGen_Thread": "error-injector worker (CreateThread)",
        "I2jPipeline_VizLevelUnlocked":
            "TRUE when the Viz level allows graphics to advance",
        "I2jPipeline_bcst_overlay_probe":
            "GstPadProbe on the broadcast overlay path (latency marks)",
        "I2jPipeline_bin_do_latency_func":
            "GstBin 'do-latency' handler: recompute pipeline latency",
        "IntVar_Check": "validate one command-line int option against its table",
        "IntVar_Init": "initialize a command-line int option table",
        "LogClock": "print the pipeline clock snapshot",
        "OneHz": "GLib 1 Hz timer: health bookkeeping + periodic prints",
        "ParseDataPids":
            "parse the 'Filter pid,mcBgn,mcEnd,portBgn,portEnd' lists into "
            "I2JPipelineDataPid chains",
        "ProcessCommandLine": "command-line/option-file parsing and validation",
        "TelnetCommand": "telnet console: dispatch one command line",
        "TelnetConnectStatus": "telnet console: client connect/disconnect log",
        "TelnetGPrintFunc_print": "g_print sink redirected to the telnet consoles",
        "TelnetGPrintFunc_printerr": "g_printerr sink redirected to telnet",
        "TwcSys_RegisterThread": "register a worker thread for the threads cmd",
        "TwcSys_RemoveDeadThreads": "reap finished thread registrations",
        "_GetNielsenSid": "pick the Nielsen SID for HD/ANF combinations",
        "_GetOmForList": "find the TwcOutMgr owning an output list node",
        "_LaunchHelperProcess": "CreateProcess wrapper for helper executables",
        "bcst_decode_bin_cb":
            "decode-bin callback for the broadcast input leg (reason/p1 codes)",
        "dummy_ret_int": "link anchor returning its argument",
        "dummy_ret_intp": "link anchor returning a pointer-sized sentinel",
        "handle_keyboard": "GIOChannel stdin handler -> ConsoleCommand",
        "handle_message": "GstBus sync handler: errors/EOS/application messages",
        "keyboard_help": "console helper printing a command's help text",
        "main": "application entry: init, build, run the GLib main loop",
        "on_stream_status": "GstBus handler for stream-status messages",
        "vitcSnAligned":
            "TRUE when the VITC serial number is aligned to alignSecs",
    },
    "notes": {
        "main": [
            (r"Built Oct 16 2015",
             "build banner + version string '6.14.1 10/16/2015' (see 'ver' "
             "command)"),
        ],
        "ConsoleCommand": [
            (r"keyboard_help",
             "command dispatch table: names are the shipped strings listed in "
             "the file header"),
        ],
    },
}

#!/usr/bin/env python3
# Refine-group-1 helper: mechanically normalize the raw Hex-Rays export of
# mpegtspacketizer.c into src/mpegtspacketizer.c with compact traceability
# banners and a hand-authored file header.  Argument lists lost by the
# decompiler are documented, not invented (see the header).
import os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402

SRC = os.path.join(i2jpaths.raw_dir("hd"), "mpegtspacketizer.c")
DST = i2jpaths.repo("src", "mpegtspacketizer.c")

HEADER = r'''/* ===========================================================================
 * mpegtspacketizer.c -- MPEG-TS packetizer: TS packet parsing, PSI section
 *                       assembly and PCR-based PTS<->running-time mapping.
 *
 * Purpose in the pipeline
 * -----------------------
 * The transport-stream "front end" of the TWC mpegtsdemux (TwcMpegTSDemuxBase):
 * it takes raw TS byte streams, discovers the packet size (188/192/204), syncs
 * to packet boundaries, parses packet headers and adaptation fields (PCR/OPCR),
 * reassembles PSI sections (PAT/PMT/CAT/NIT/SDT/EIT/TDT/TOT) with per-subtable
 * versioning and CRC tracking, converts DVB encoded text to UTF-8, and
 * maintains per-PCR-PID observation windows that map PTS/DTS to the output
 * timeline (skew/offset correction).  TWC extended the upstream GStreamer
 * packetizer with the "pcr_received" callback plumbing and the
 * "adj_pts_by_skew" flag (see TwcMpegTSDemuxPacketizer2 below).
 *
 * Key data structures
 * -------------------
 * TwcMpegTSDemuxPacketizer2  -- the packetizer object (adapter, per-PID
 *                     MpegTSPacketizerStream table, packet-size discovery
 *                     state, pcr_received callback + callback_data,
 *                     adj_pts_by_skew, private state).
 * MpegTSPacketizerStream     -- per-PID section assembly state.
 * MpegTSPacketizerPacket     -- one parsed TS packet (payload window, PCR,
 *                     OPCR, byte offset, origts).
 * MpegTSPacketizerSection    -- one assembled PSI section (table_id,
 *                     version, crc, subtable extension).
 * MpegTSPacketizerStreamSubtable -- seen-(table,crc,version) record used to
 *                     suppress re-delivery of unchanged sections.
 * MpegTSPCR                  -- per-PCR-PID observation window (512-sample
 *                     skew window, base/last PCR state, offset bookkeeping).
 * LocalIconvCode             -- DVB text encoding selector (first-byte of
 *                     the text unit per EN 300 468).
 *
 * GStreamer hooks
 * ---------------
 * No element of its own: mpegts_packetizer_get_type registers the plain
 * GObject type "MpegTSPacketizer2" (TWC class name TwcMpegTSDemuxPacketizer2)
 * used by mpegtsbase.c/tsdemux.c.  The debug category is "mpegtspacketizer"
 * ("MPEG transport stream parser").
 *
 * Traceability
 * ------------
 * Binary : G:/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe
 *          (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, image base 0x400000)
 * CU     : ../I2jGstLib/mpegtsdemux/mpegtspacketizer.c (36 exported
 *          functions; statics fully inlined at build time and therefore
 *          without standalone code in the binary (DWARF decl lines only):
 *          mpegts_packetizer_class_init (:367), mpegts_packetizer_stream_new
 *          (:335), mpegts_packetizer_stream_subtable_new (:321),
 *          mpegts_packetizer_clear_section (:347), mpegts_packetizer_stream_free
 *          (:356), flush_observations (:293), mpegts_packetizer_compute_pcr
 *          (:460), mpegts_packetizer_parse_adaptation_field_control (:475),
 *          get_encoding (:2993), mpegts_packetizer_resync (:3313),
 *          calculate_skew (:3395), record_pcr (:3650) -- their logic appears
 *          inside the callers below).
 * Raw    : decomp_raw/hd/mpegtspacketizer.c (Hex-Rays 9.4 export)
 *
 * FIDELITY NOTES (read before using this file)
 * --------------------------------------------
 * 1. Bodies are the decompiled code with only mechanical normalization:
 *    Hex-Rays integer types mapped to glib types, __usercall signatures made
 *    ordinary C, nullptr->NULL, qmemcpy->memcpy, and the Hex-Rays byte/pair
 *    idioms (LOBYTE/BYTE1/LODWORD/HIDWORD/__PAIR64__/__ROR2__ ...) provided
 *    as exact-semantics macros in the compatibility block below.  Labels,
 *    temporaries and the decompiler's control flow are kept as exported.
 * 2. ~100 call sites (GValue/GstStructure varargs such as gst_structure_new(),
 *    gst_structure_id_set(), g_value_array_append(), g_string_new_len(),
 *    g_iconv_open(), g_convert_with_iconv() ...) LOST THEIR ARGUMENT LISTS in
 *    the decompilation.  Each such call is left argument-less and marked
 *    ARGS-LOST-IN-DECOMPILATION; the arguments are visible in the local
 *    assignments immediately above the call in most cases.  This file
 *    therefore does NOT pass gcc -fsyntax-only at those sites by design:
 *    reconstructing the varargs would be guesswork (the task forbids inventing
 *    semantics).  See .ida/g1_syntax_log.txt for the gate
 *    record.  Upstream gst-plugins-bad gst/mpegtsdemux/mpegtspacketizer.c is
 *    the reference for the original argument lists (the TWC fork matches it
 *    except for the PCR/skew/callback extensions).
 * 3. File-scope data (QUARK_* field quarks, iconvtablename[], debug category,
 *    .rdata label operands like unk_4A58B8) is auto-declared at the top from
 *    use; the quark *values* are the string names assigned in _init_local.
 * =========================================================================== */

#include <string.h>
#include <glib.h>
#include <gst/gst.h>

/* ---- Hex-Rays idiom compatibility (exact decompiler semantics) ----------
 * INFER: these macros spell out the decompiler's builtins; they change no
 * semantics, they only make the exported expressions compilable. */
#define LOBYTE(x)  (*((guint8 *)&(x) + 0))
#define BYTE1(x)   (*((guint8 *)&(x) + 1))
#define BYTE2(x)   (*((guint8 *)&(x) + 2))
#define HIBYTE(x)  (*((guint8 *)&(x) + 3))
#define LOWORD(x)  (*((guint16 *)&(x) + 0))
#define HIWORD(x)  (*((guint16 *)&(x) + 1))
#define LODWORD(x) (*((guint32 *)&(x) + 0))
#define HIDWORD(x) (*((guint32 *)&(x) + 1))
#define __PAIR64__(hi, lo)  (((guint64)(guint32)(hi) << 32) | (guint32)(lo))
#define __SPAIR64__(hi, lo) (((gint64)(gint32)(hi) << 32) | (guint32)(lo))
#define __SPAIR32__(hi, lo) (((gint32)(gint16)(hi) << 16) | (guint16)(lo))
#define __ROR2__(x, n) \
  ((guint16)(((guint16)(x) >> (n)) | ((guint16)(x) << (16 - (n)))))
#ifndef _GIConv
typedef GIConv _GIConv;
#endif

/* ---- file-scope data declared from use (IDA data labels; contents not
 * fully recovered -- see fidelity note 3) ------------------------------- */
static GstDebugCategory *mpegts_packetizer_debug; /* "mpegtspacketizer" */
static gpointer mpegts_packetizer_parent_class;   /* G_DEFINE_TYPE parent */
'''

FIXUPS_NAME = {"init_local": "_init_local"}

SUMMARY = {
 "mpegts_packetizer_stream_subtable_compare":
   "GCompareFunc for the per-stream seen-subtable list (compares the 32-bit\n"
   " * record with its version byte masked out).",
 "get_pcr_table":
   "Fetch/create the MpegTSPCR observation table of one PCR PID (lazily\n"
   " * allocated, all timestamps preset to -1).",
 "convert_to_utf8":
   "Filter DVB text control bytes (0x86/0x87/0x8A -> newline) and iconv the\n"
   " * result to UTF-8.",
 "_init_local":
   "One-time setup: debug category and the QUARK_* field-name quark table\n"
   " * used by all PSI parsers below.",
 "mpegts_packetizer_class_intern_init":
   "G_DEFINE_TYPE class hook: 9344-byte instance private, dispose/finalize.",
 "mpegts_packetizer_finalize":
   "Chain up the parent (GObject) finalize.",
 "parse_tdt_tot_common":
   "Shared TDT/TOT section builder (NOTE: decompilation fragment -- the\n"
   " * gst_structure_new() argument list and the parameters are lost to an\n"
   " * .isra/.part split; see fidelity note 2).",
 "mpegts_packetizer_parse_descriptors":
   "Parse the PSI descriptor loop into a GValueArray of GString descriptors\n"
   " * (raw .isra.3 variant: only the buffer cursor pair survives).",
 "get_encoding_and_convert":
   "Detect the DVB text encoding from the leading selector byte and convert\n"
   " * the text to UTF-8 (per-encoding GIConv cache in the private struct).",
 "mpegts_packetizer_dispose":
   "Release adapter/streams/PCR state, chain up parent dispose.",
 "mpegts_packetizer_init":
   "Instance init: adapter, stream table, PCR/skew plumbing defaults.",
 "mpegts_packetizer_compute_pcr":
   "Decode a 6-byte adaptation-field PCR/OPCR into 27 MHz ticks",
 "mpegts_packetizer_parse_adaptation_field_control":
   "Parse a packet's adaptation field (discontinuity, PCR/OPCR, splicing).",
 "mpegts_packetizer_parse_packet":
   "Parse one TS packet header + payload window into MpegTSPacketizerPacket.",
 "mpegts_packetizer_parse_section_header":
   "Parse a PSI section header (table_id, length, version, CRC fields).",
 "mpegts_packetizer_parse_cat":
   "Parse the Conditional Access Table into a GstStructure ('cat').",
 "mpegts_packetizer_parse_pat":
   "Parse the Program Association Table ('pat': program-number -> pid).",
 "mpegts_packetizer_parse_pmt":
   "Parse the Program Map Table ('pmt': streams, PCR PID, descriptors).",
 "mpegts_packetizer_parse_nit":
   "Parse the Network Information Table (transports/delivery descriptors).",
 "mpegts_packetizer_parse_sdt":
   "Parse the Service Description Table (services, names, providers).",
 "mpegts_packetizer_parse_eit":
   "Parse the Event Information Table (events, extended descriptions).",
 "mpegts_packetizer_parse_tdt":
   "Parse the Time Date Table via parse_tdt_tot_common.",
 "mpegts_packetizer_parse_tot":
   "Parse the Time Offset Table via parse_tdt_tot_common.",
 "mpegts_packetizer_clear":
   "Free all per-PID stream/section state and PCR tables.",
 "mpegts_packetizer_flush":
   "Reset the byte adapter and packet-size discovery state.",
 "mpegts_packetizer_new":
   "Constructor (G_DEFINE_TYPE instance).",
 "mpegts_packetizer_remove_stream":
   "Drop the stream/section state of one PID.",
 "mpegts_try_discover_packet_size":
   "Detect the TS packet size (188/192/204) from the sync cadence.",
 "mpegts_packetizer_push":
   "Append a buffer to the input adapter (GST_DEBUG funnel).",
 "mpegts_packetizer_has_packets":
   "TRUE while complete packets remain in the adapter.",
 "mpegts_packetizer_next_packet":
   "Return the next parsed TS packet (sync + parse_packet + section feed).",
 "mpegts_packetizer_process_next_packet":
   "Advance the adapter over one packet and drive section assembly.",
 "mpegts_packetizer_clear_packet":
   "Release a packet's section/payload references.",
 "mpegts_packetizer_push_section":
   "Assemble PSI sections across packets; dedupe via the seen-subtable list.",
 "mpegts_packetizer_get_seen_pcr":
   "Number of PCR observation tables currently allocated.",
 "mpegts_packetizer_offset_to_ts":
   "Map a byte offset of a PCR PID to output running time.",
 "mpegts_packetizer_pts_to_ts":
   "Map a stream PTS/DTS to output running time (PCR skew corrected).",
 "mpegts_packetizer_ts_to_offset":
   "Map output running time back to a byte offset of a PCR PID.",
 "mpegts_packetizer_set_reference_offset":
   "Set the byte offset that anchors the offset<->time mapping.",
}

BANNER_RE = re.compile(
    r"/\* =+\n"
    r" \* FUNCTION : (?P<name>[\w~]+)\n"
    r" \* ADDRESS  : 0x(?P<lo>[0-9A-Fa-f]+) \.\. 0x(?P<hi>[0-9A-Fa-f]+)\s+\(IDA ea 0x(?P<ea>[0-9A-Fa-f]+)\)\n"
    r" \* SOURCE   : (?P<src>[^\s]+):(?P<line>\d+)[^\n]*\n"
    r" \* DWARF    : [^\n]*\n"
    r" \* STATUS   : [^\n]*\n"
    r" \* =+ \*/\n")

def repl_banner(m):
    name = m.group("name")
    summary = SUMMARY.get(name, "(see DWARF name)")
    return (
        "/* ---------------------------------------------------------------------------\n"
        f" * {name}  @ 0x{m.group('lo')} .. 0x{m.group('hi')}\n"
        f" * (src {m.group('src')}:{m.group('line')})\n"
        f" * {summary}\n"
        " * --------------------------------------------------------------------------- */\n")

TYPEMAP = [
    (r"\bunsigned __int64\b", "guint64"),
    (r"\bunsigned __int16\b", "guint16"),
    (r"\bunsigned __int32\b", "guint32"),
    (r"\bunsigned __int8\b", "guint8"),
    (r"\b__int64\b", "gint64"),
    (r"\b__int32\b", "gint32"),
    (r"\b__int16\b", "gint16"),
    (r"\b__int8\b", "gint8"),
    (r"\b_BOOL\b", "gboolean"),
    (r"\b_DWORD\b", "guint32"),
    (r"\b_WORD\b", "guint16"),
    (r"\b_BYTE\b", "guint8"),
    (r"\b_QWORD\b", "guint64"),
    (r"\bLONGLONG\b", "gint64"),
    (r"\bnullptr\b", "NULL"),
]

CALLEE_RE = re.compile(r"\b([a-zA-Z_][a-zA-Z0-9_]*)\(\)(;|\s*[),])")

def main():
    text = open(SRC, encoding="utf-8", errors="replace").read()

    # 1. banners -> compact traceability + summary
    text = BANNER_RE.sub(repl_banner, text)

    # 2. signatures: drop __cdecl/__stdcall/__noreturn, fold __usercall regs
    text = text.replace("__usercall ", "").replace("__cdecl ", "")
    text = text.replace("__stdcall ", "").replace("__noreturn ", "")
    text = re.sub(r"@\s*<\s*\w+\s*>", "", text)

    # 3. type normalization (multiword first)
    for pat, rep in TYPEMAP:
        text = re.sub(pat, rep, text)

    # 4. misc idioms
    text = text.replace("qmemcpy", "memcpy")
    text = text.replace("__debugbreak()", "DebugBreak()")
    text = re.sub(r"\(int\)(&?\"[^\"]*\")", r"\1", text)     # (int)"str" -> "str"
    text = re.sub(r"\(int\)(&unk_\w+)", r"(gpointer)\1", text)
    text = re.sub(r"\(int\)([a-zA-Z_]\w+)", r"\1", text)     # (int)var -> var

    # 5. name fixups
    for old, new in FIXUPS_NAME.items():
        text = re.sub(r"\b" + old + r"\b", new, text)

    # 6. mark argument-lost calls (leave them argument-less)
    def repl_call(m):
        return f"{m.group(1)}(/* ARGS-LOST-IN-DECOMPILATION */){m.group(2)}"
    text = CALLEE_RE.sub(repl_call, text)

    # 7. auto-declare data labels and quark globals from use
    data_syms = sorted(set(re.findall(r"\b(unk_[0-9A-Fa-f]+|xmmword_[0-9A-Fa-f]+|byte_[0-9A-Fa-f]+|word_[0-9A-Fa-f]+|dummy\d*_[0-9A-Fa-f]+)\b", text)))
    quarks = sorted(set(re.findall(r"\bQUARK_[A-Z0-9_]+\b", text)))
    tables = sorted(set(re.findall(r"\biconvtablename\b", text)))
    volatiles = sorted(set(re.findall(r"\bg_define_type_id__volatile_\d+\b", text)))
    decls = ["", "/* ---- data symbols referenced by the decompilation ---- */"]
    for s in data_syms:
        decls.append(f"extern const unsigned char {s}[];   /* IDA data label */")
    for q in quarks:
        decls.append(f"static GQuark {q};")
    if tables:
        decls.append("static const gchar *iconvtablename[22];   /* _ICONV_MAX entries (names not recovered) */")
    for v in volatiles:
        decls.append(f"static volatile gsize {v};   /* G_DEFINE_TYPE registration latch */")
    header = HEADER + "\n".join(decls) + "\n"

    # strip the raw file's old header comment (first 9 lines incl. functions count)
    body = text.split("\n", 10)[-1]
    open(DST, "w", encoding="utf-8").write(header + body)
    print("wrote", DST, "data syms:", len(data_syms), "quarks:", len(quarks))

if __name__ == "__main__":
    main()

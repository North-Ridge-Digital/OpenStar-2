#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// IntelliStar 2 narration ("VocalLocal"): how a vocal code such as
// "D2:DA02:X1201110021:S110021:TL50:W09R02:P9071" becomes phrase audio.
// Reconstructed from the unit's controller sources and checked against the
// unit's own derived records and built phrase files (docs/NARRATION_EVIDENCE.md):
//
//   AudioCodeParser.CreateAudioSeqFromVocalCode / AddSimpleAudioSeq
//       (TWC.I2Libs/Util/DataAccess/AudioCodeParser.cs, TWC.I2FSharpLib DataProcessor)
//   VocalClipManager.GenerateVocalClips, ClipGroup.Valid, ClipGroupEntry.Exists
//       (TWC.I2Libs/PlaylistManagement)
//   TWC.SE.Audio AudioComposer / WaveSource / WaveWriter (i2-jroland-checkout)
//
// The assembly is a pure function of (audio sequence list, VocalSequence
// table, clip-duration lookup), so it runs without any disk in tests.
namespace videlicet::narration {

// ---- minimal XML (the configuration files are plain element/attribute XML) ------------------
struct XmlElement {
    std::string name,text;
    std::vector<std::pair<std::string,std::string>> attributes;
    std::vector<XmlElement> children;
    const std::string* attribute(std::string_view key) const;
    const XmlElement* child(std::string_view tag) const;
    std::vector<const XmlElement*> descendants(std::string_view tag) const; // document order
};
XmlElement parse_xml(std::string_view text); // throws std::runtime_error

// ---- AudioConfig: AudioClipConfig.xml, mapping tables, AudioIntroConfig.xml ------------------
// One <audioSeq code=".."> of a vocal sequence: the clips (paths as the DAL stores them: the
// config dir with '/', then '\' + the mapping value) in playback order.
struct AudioSeq {
    std::string code;
    std::vector<std::string> clips;
};

class AudioConfig {
public:
    // Reads a file of the AudioConfig folder by name (case-insensitive on disk, as on Windows).
    using FileReader=std::function<std::optional<std::string>(const std::string& file_name)>;
    // sd_universe: the unit's StarFlags.xml carries Domestic_SD_Universe, which rewrites every
    // "domestic/" prefix to "domesticSD/" (AudioCodeParser.CheckForDomesticSDFlag).
    AudioConfig(FileReader reader,bool sd_universe);
    static AudioConfig from_directory(const std::filesystem::path& audio_config_dir,bool sd_universe);
    static bool sd_universe_from_star_flags(const std::filesystem::path& star_flags_xml);

    bool sd_universe() const {return sd_;}
    // AudioCodeParser.GetAudioClipPath: nullopt when there is no entry, no mapping table or no key.
    std::optional<std::string> clip_path(const std::string& primary,const std::string& secondary,
                                         const std::string& value,std::vector<std::string>* log=nullptr) const;
    // AudioIntroConfig section ("CurrentObservations", "DaypartForecast", "MORecord", "DDRecord"):
    // DataProcessor.addSimpleAudioSeq, with getClipPath's domestic/ -> domesticSD/ rewrite.
    std::vector<AudioSeq> intro(const std::string& section) const;
    struct Entry {std::string primary,secondary,dir,mapping;};
    const std::vector<Entry>& entries() const {return entries_;}
    // Mapping table by file name (nullptr when the file is missing).
    const std::map<std::string,std::string>* mapping(const std::string& file_name) const;
    std::vector<std::string> sections() const;
private:
    FileReader reader_;
    bool sd_;
    std::vector<Entry> entries_;
    std::map<std::pair<std::string,std::string>,std::size_t> index_;
    std::map<std::string,std::vector<std::pair<std::string,std::string>>> intros_;
    mutable std::map<std::string,std::optional<std::map<std::string,std::string>>> mappings_;
};

// AudioCodeParser.CreateAudioSeqFromVocalCode: "A..:B..:" split on ':' ; each part scanned with
// ([a-zA-Z]+)(-?[0-9]+). The first pair names the primary code; later pairs are secondary codes
// whose clips follow the primary clip. Unresolvable parts are dropped (logged).
std::vector<AudioSeq> seqs_from_vocal_code(const AudioConfig& config,std::string_view vocal_code,
                                           std::vector<std::string>* log=nullptr);

// ---- VocalSequence tables (Managed/DataCuts/VocalSequence/*.xml) ---------------------------
struct GroupEntry {
    std::string code;
    bool required=false;
};
struct ClipGroup {std::vector<GroupEntry> entries;};
struct VocalSequence {
    std::string src_rec,dst_rec;
    std::vector<int> max_durations;   // seconds, sorted descending as VocalSequence.SortVocalClips does
    std::vector<ClipGroup> groups;    // file order
};
VocalSequence parse_vocal_sequence(std::string_view xml);

// ---- audio files ------------------------------------------------------------------------------
// What TWC.SE.Audio.WaveSource learns from a file header.
struct WavInfo {
    bool exists=false;
    bool supported=false;           // WaveSourceFactory.IsSupported: RIFF/WAVE with 2 or 6 channels
    std::string error;
    unsigned channels=0,rate=0,bits=0;
    std::uint64_t data_bytes=0;
    // WaveFileReader.TotalTime: TimeSpan.FromSeconds(length/avg bytes per second), which rounds
    // to whole milliseconds (.NET Framework). AudioComposer.TotalTime is the sum of these.
    std::int64_t milliseconds() const;
};
using InfoProvider=std::function<WavInfo(const std::string& path)>;
WavInfo read_wav_info(const std::filesystem::path& path);

// ---- GenerateVocalClips -----------------------------------------------------------------------
struct PhraseClip {
    std::string code;     // audioSeq code that supplied the file
    std::string file;     // full path (audio root + stored path)
    double start=0,end=0; // seconds within the built phrase
};
struct BuiltClip {
    int index=0;              // vocalClip index (0 longest slot ... one per VocalSequence slot)
    int max_duration=0;       // slot length in seconds
    std::int64_t milliseconds=0;
    bool shared=false;        // reuses the previous slot's phrase file (it fits this slot too)
    std::vector<std::string> codes;   // clip group entries in final (post-sort) order: <audioCodes>
    std::vector<PhraseClip> parts;    // empty entries (no files) contribute nothing
    unsigned channels=0;              // AudioComposer.MaxChannels
    double seconds() const {return double(milliseconds)/1000.0;}
};
struct BuildResult {
    std::vector<BuiltClip> clips;
    std::vector<std::string> log;
    std::vector<std::string> missing;  // clip files named by the sequences that are not on disk
    std::string error;                 // non-empty: the original aborts the whole record (no vocalClips)
};
// ClipGroupIsValid + BuildVocalClip over the slots. audio_root is Config.VizAudioRoot.
BuildResult build_vocal_clips(const VocalSequence& table,const std::vector<AudioSeq>& seqs,
                              const std::string& audio_root,const InfoProvider& info);

// WaveWriter(48000, 16, MaxChannels) fed by AudioComposer.Produce: the clips' PCM back to back,
// NAudio header (RIFF, 18-byte fmt chunk, data). false and *error when a source cannot be
// copied without ACM conversion (other rate, bit depth or channel count).
bool write_phrase_wav(const BuiltClip& clip,const std::filesystem::path& out,std::string* error);

// Seconds as TimeSpan.TotalSeconds.ToString("N2") renders a millisecond-exact value.
std::string format_seconds_n2(std::int64_t milliseconds);
// The derived record text of VocalClipManager.WriteVocalClipRecords (the DAL's
// Derived*VocalClips documents): <key>, <procTm>, <vocalCd>, <vocalClips>, <audioClipGroups>.
std::string derived_record_xml(const std::string& record_name,const std::string& key,const std::string& proc_tm,
                               const std::string& vocal_code,const BuildResult& built,
                               const std::function<std::string(const BuiltClip&)>& clip_file);

// ---- products ---------------------------------------------------------------------------------
enum class Kind {observation,daypart,daypart_composite,headline};
const char* kind_name(Kind);
std::optional<Kind> parse_kind(std::string_view);
struct KindInfo {
    const char* sequence_file;   // Managed/DataCuts/VocalSequence/<file>
    const char* intro_section;   // AudioIntroConfig section, or empty
    const char* derived_record;  // DAL record name written by VocalClipManager
};
KindInfo kind_info(Kind);

struct Unit {
    std::filesystem::path managed;     // ...\TWC\i2\Managed
    std::filesystem::path audio_root;  // ...\vizrt\viz\data\audio
    std::optional<bool> sd_universe;   // default: Managed/Config/StarFlags.xml
};

struct Narration {
    Kind kind=Kind::observation;
    std::string vocal_code;
    std::vector<AudioSeq> seqs;      // intro sequences first, then the vocal code's
    BuildResult built;
    std::vector<std::filesystem::path> files; // written phrase files (one per BuiltClip, shared ones repeat)
};
// One unit's AudioConfig, VocalSequence tables and clip headers, read once: many records can be planned
// against it (a vocal code costs microseconds; loading the 4000-entry mapping tables does not).
class Session {
public:
    explicit Session(Unit unit);
    Narration plan(Kind kind,std::string_view vocal_code);
    Narration build(Kind kind,std::string_view vocal_code,const std::filesystem::path& out_dir,const std::string& prefix="VocalClip");
    const Unit& unit() const {return unit_;}
private:
    Unit unit_;
    AudioConfig config_;
    std::map<int,std::optional<VocalSequence>> tables_;
    std::map<std::string,WavInfo> info_;
};
// Intro sequences + code sequences + clip group selection (no files written).
Narration plan_narration(const Unit& unit,Kind kind,std::string_view vocal_code);
// plan_narration, then the phrase WAVs are written to out_dir as <prefix><n>.wav (shared slots reuse
// the file). An error clears the clips as the original's catch does.
Narration build_narration(const Unit& unit,Kind kind,std::string_view vocal_code,
                          const std::filesystem::path& out_dir,const std::string& prefix="VocalClip");

// VizI2Audio.ResolveAudioClip: the first vocalClipN whose length (in 1/30 s frames) fits the span,
// or the first one at all when truncation is allowed. nullopt when none fits.
std::optional<std::size_t> pick_variant(const std::vector<double>& lengths_seconds,double span_frames,bool allow_truncate);

// Catalogue of an AudioConfig against the clip folders.
struct InventoryRow {
    std::string primary,secondary,dir,mapping;
    bool mapping_found=false;
    std::size_t mapped=0,present=0;
    std::vector<std::string> missing;
    std::size_t files_in_dir=0,unmapped_files=0;
};
struct Inventory {
    std::vector<InventoryRow> rows;
    std::map<std::string,std::size_t> formats;     // "wav 48000 Hz 16-bit 6ch" -> clip count
    std::map<std::string,std::size_t> extensions;  // by extension over the mapped directories
    std::size_t intro_total=0,intro_present=0;
    std::vector<std::string> intro_missing;
};
Inventory take_inventory(const Unit& unit);

} // namespace videlicet::narration

#pragma once
#include "videlicet/scene.hpp"
#include "videlicet/runtime.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Viz 2.8 sound path (docs/AUDIO_EVIDENCE.md): stage SOUND tracks
// (AN_SOUND_CHANNEL 45AF40 / AN_CHANNEL_SOUND 42CAD0), the VIZSound clip
// mixer as the Star/Matrox output path uses it (VIZSoundMixManualMatrox
// 517D40), and the I2AudioControl DEVICE*4 input ducker.
namespace videlicet::audio {

constexpr unsigned output_rate=48000; // MP3Buffer::Open 51D960: Matrox output is 48000 only.

// Decoded PCM, one float lane per output side, at the file's own rate.
// Demux*_2_Float: 16-bit samples scale by 1/32767; mono feeds both sides.
struct Clip {
    unsigned rate=output_rate;
    std::vector<float> left,right;
    double seconds() const {return rate?double(left.size())/rate:0.0;}
};
// Uncompressed WAVE (format tag 1 or 0xFFFE); other files return nullopt
// with a reason. MP3 decoding is not reconstructed.
std::optional<Clip> load_clip(const std::filesystem::path& path,std::string* error=nullptr);
// Resample 5239A0: linear interpolation at OldRate/NewRate steps.
Clip resample(const Clip& clip,unsigned rate);
// 16-bit PCM stereo WAVE writer for exported mixes.
void write_wav(const std::filesystem::path& path,const std::vector<float>& interleaved_stereo,unsigned rate);
// VIZSoundGain 519190: level in (0,1) maps to -0.5*log10(1-level); other
// levels (including 0 and 1) pass through unchanged.
float gain_from_level(float level);

// VIZSound track buffers (MP3Buffer) for the Star/Matrox mix path. Commands
// apply at the field they are issued; the original queues them to its sound
// thread (SCommandIn) and applies them there.
class Mixer {
public:
    using Resolver=std::function<std::filesystem::path(const std::string&)>;
    explicit Mixer(Resolver resolve={});
    // VIZGetTrack 51A310: a new buffer, optionally linked to a parent track
    // whose gain it inherits (m_fParentGain).
    int get_track(int parent=-1);
    void release_track(int parent);
    // VIZSoundOpen 518D20: false for an empty name or the same file already open.
    bool open(int track,const std::string& name);
    // VIZSoundGetPlayTime 5197F0, in seconds; nullopt when nothing is open.
    std::optional<double> play_time(int track) const;
    void set_in_out(int track,double in,double out); // VIZSoundSetInOutTime 516DF0
    void seek(int track,double seconds);              // VIZSoundSeek 5159F0 (file position)
    void play(int track);                             // VIZSoundPlay 515820
    void stop(int track);                             // VIZSoundStop 515980
    void gain(int track,float level);                 // VIZSoundGain 519190
    void pan(int track,float level);                  // VIZSoundPan 519590 (stored; see mix)
    // api__everest_sound_volume 5E8960 (percent/100) with the volume decoupled:
    // the Star board attenuates its live input by this factor.
    void set_input_gain(float gain) {input_gain_=gain;}
    float input_gain() const {return input_gain_;}
    // Optional live-input stand-in (the STAR program feed); looped.
    void set_input(std::shared_ptr<const Clip> input) {input_=std::move(input);input_position_=0;}
    // Adds frames of 48 kHz stereo into out (interleaved, 2*frames values).
    // The Matrox path sums L/R scaled by own*parent gain; pan is not applied.
    void mix(float* out,std::size_t frames);
    bool playing(int track) const;
    double position(int track) const;
    float effective_gain(int track) const;
    const std::vector<std::string>& messages() const {return messages_;}
    std::vector<std::string> take_messages() {return std::exchange(messages_,{});}
private:
    struct MusicStream;
    struct Buffer {
        int parent=-1;
        std::string file;
        std::shared_ptr<const Clip> clip;
        std::shared_ptr<MusicStream> stream;
        double in=0,out=0,position=0;
        bool open=false,playing=false;
        float gain=1,parent_gain=1,pan=0; // MP3Buffer::MP3Buffer 51D2B0 defaults.
    };
    Buffer* buffer(int track);
    const Buffer* buffer(int track) const;
    Resolver resolve_;
    std::vector<Buffer> buffers_;
    std::map<std::filesystem::path,std::shared_ptr<const Clip>> cache_;
    float input_gain_=1;
    std::shared_ptr<const Clip> input_;
    std::size_t input_position_=0;
    std::vector<std::string> messages_;
};

// One stage SOUND object: AN_SOUND_CHANNEL with its clip (AN_CHANNEL_SOUND),
// volume and balance channels. Times are director-local seconds.
class SoundTrack {
public:
    struct Key {
        int id=0;                 // OBJECTBASE system number, assigned by the caller.
        double time=0;
        std::string name,clipname;
        float start=0,end=0,duration=0;
        int status=0;             // 0 idle, 1 cued, 2 playing, 3 done, 5 paused.
        int buffer=-1;            // playback_track
    };
    struct FloatKey {int id=0;double time=0;float value=0;scene::Keyframe source;};

    SoundTrack(const scene::SoundTrack& source,Mixer& mixer,const std::function<int()>& next_id);
    std::size_t channel() const {return channel_;}       // zero-based; "Track" shows +1.
    int parent_buffer() const {return parent_;}
    // AN_KEY_SOUND::Load 450E40 for every key: open + in/out on its own buffer.
    void load(Mixer& mixer);
    // AN_SOUND_CHANNEL::Animate 45AF40 (only while has_animation).
    void animate(double time,Mixer& mixer);
    // AN_CHANNEL_SOUND::Reset 42CCD0 (forward).
    void reset(double time,Mixer& mixer);
    void stop_all(Mixer& mixer);   // AN_CHANNEL_SOUND::StopAllTracks 42D050
    void pause_all(Mixer& mixer);  // AN_CHANNEL_SOUND::PauseAllTracks 42D0B0
    // Get_animation_start/end 45B4E0/45B5C0 without the director offset;
    // nullopt start when no channel has keys. Also refreshes has_animation.
    std::optional<double> animation_start() const;
    double animation_end();
    bool has_animation() const {return has_animation_;}

    // Runtime key editing through commands.
    Key& add_key(double time,Mixer& mixer,const std::function<int()>& next_id); // Add_key 417110 (0.01 s tolerance)
    bool delete_key(int id);
    Key* key(int id);
    const std::vector<Key>& keys() const {return keys_;}
    // AN_KEY_SOUND::command 450590 CLIPNAME SET; false when the file is missing.
    bool set_clipname(Key& key,const std::string& path,Mixer& mixer,const std::function<bool(const std::string&)>& exists);
    void set_start(Key& key,float value,Mixer& mixer); // set_timecode_start 44FEB0
    void set_end(Key& key,float value,Mixer& mixer);   // set_timecode_end 44FEF0
    enum class Lane {volume,balance};
    FloatKey& add_float_key(Lane lane,double time,const std::function<int()>& next_id);
    bool delete_float_key(Lane lane,int id);
    FloatKey* float_key(Lane lane,int id);
    void set_float_value(Lane lane,FloatKey& key,float value);
    const std::vector<FloatKey>& float_keys(Lane lane) const {return lane==Lane::volume?volume_:balance_;}
    double last_update_time() const {return last_update_;}
private:
    void rebuild(Lane lane);
    std::optional<float> sample(Lane lane,double time) const;
    std::size_t channel_=0;
    int parent_=-1;
    std::vector<Key> keys_;
    std::vector<FloatKey> volume_,balance_;
    scene::Channel volume_channel_,balance_channel_;
    std::optional<runtime::FloatTrack> volume_track_,balance_track_;
    double last_update_=-1e300;
    bool has_animation_=false;
};

// I2AudioControl.evp (DEVICE*4 "I2 Audio Control"): ducks the live input
// while controller-scheduled clips play.
class InputDucker {
public:
    // PlayUntil changed callback 10001360: "<playlist>-HH:MM:SS:FF*<volume>"
    // or "<playlist>-HH:MM:SS:FF" (volume 20); frames count 30 per second.
    void play_until(std::string_view value);
    void cancel_playlist(std::string_view playlist); // CancelPlaylist callback
    void reset() {entries_.clear();}                // Reset push button 10002280
    // PLUGIN_EXEC_PER_CYCLE 10001780: target is the minimum active volume
    // (100 when idle); expired entries are erased; the level slews at most
    // 30 per cycle. Returns the new level (percent).
    float cycle(std::optional<std::uint32_t> timecode_frames);
    float level() const {return level_;}
    struct Entry {std::string playlist;std::int32_t end_frames=0,volume=0;};
    const std::vector<Entry>& entries() const {return entries_;}
private:
    std::vector<Entry> entries_;
    float level_=100;
};

} // namespace videlicet::audio

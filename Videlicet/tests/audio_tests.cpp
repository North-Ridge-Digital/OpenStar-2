#include "videlicet/audio.hpp"
#include "videlicet/peak.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace videlicet;

namespace {
void require(bool ok,const std::string& message) {if(!ok) throw std::runtime_error(message);}
bool near(double a,double b,double tolerance=1e-4) {return std::fabs(a-b)<=tolerance;}

std::filesystem::path temp_dir() {
    auto dir=std::filesystem::current_path()/"audio_test_out"; // ctest runs in the build directory, not the system temp
    std::filesystem::create_directories(dir);
    return dir;
}
// Constant-valued stereo clip at 48 kHz.
std::filesystem::path constant_clip(const std::string& name,float value,double seconds) {
    const auto path=temp_dir()/name;
    std::vector<float> samples(static_cast<std::size_t>(seconds*48000)*2,value);
    audio::write_wav(path,samples,48000);
    return path;
}

void test_gain_law() {
    // VIZSoundGain 519190.
    require(audio::gain_from_level(0.0f)==0.0f,"level 0 passes through");
    require(audio::gain_from_level(1.0f)==1.0f,"level 1 passes through");
    require(audio::gain_from_level(1.5f)==1.5f,"levels above 1 pass through");
    require(near(audio::gain_from_level(0.5f),-0.5*std::log10(0.5)),"level 0.5 maps through -0.5*log10(1-level)");
    require(near(audio::gain_from_level(0.99f),1.0,1e-3),"level 0.99 reaches unity");
}

void test_wav_round_trip_and_resample() {
    const auto path=temp_dir()/"ramp.wav";
    std::vector<float> ramp;
    for(int i=0;i<100;++i) {ramp.push_back(float(i)/200.0f);ramp.push_back(-float(i)/200.0f);}
    audio::write_wav(path,ramp,24000);
    std::string error;
    const auto clip=audio::load_clip(path,&error);
    require(clip.has_value(),"16-bit stereo WAVE loads: "+error);
    require(clip->rate==24000 && clip->left.size()==100,"rate and frame count");
    require(near(clip->left[50],0.25,1.0/32767) && near(clip->right[50],-0.25,1.0/32767),"Demux16 scales by 1/32767");
    // Resample 5239A0: linear interpolation at OldRate/NewRate steps.
    const auto up=audio::resample(*clip,48000);
    require(up.rate==48000 && up.left.size()==200,"upsampled length");
    require(near(up.left[1],(clip->left[0]+clip->left[1])/2,1e-6),"midpoint is linear interpolation");
    require(!audio::load_clip(temp_dir()/"missing.mp3",&error) && error=="MP3 decoding not reconstructed","mp3 is reported");
    std::ofstream(temp_dir()/"x.aif")<<"FORM";
    require(!audio::load_clip(temp_dir()/"x.aif",&error) && error=="Not known File Type!","unknown extension");
}

void test_mono_duplication() {
    const auto path=temp_dir()/"mono.wav";
    std::ofstream out(path,std::ios::binary);
    const auto put32=[&](std::uint32_t v){for(int k=0;k<4;++k) out.put(char(v>>(8*k)));};
    const auto put16=[&](std::uint16_t v){out.put(char(v));out.put(char(v>>8));};
    out.write("RIFF",4);put32(36+4);out.write("WAVE",4);
    out.write("fmt ",4);put32(16);put16(1);put16(1);put32(16000);put32(32000);put16(2);put16(16);
    out.write("data",4);put32(4);put16(16384);put16(static_cast<std::uint16_t>(-16384));
    out.close();
    const auto clip=audio::load_clip(path);
    require(clip && clip->left.size()==2,"mono clip loads");
    require(clip->left==clip->right,"DemuxMono16 feeds both sides");
}

void test_six_channel_fold_down() {
    // The HD unit's VocalLocal phrases are 6-channel (FL FR FC LFE SL SR) with the voice mostly on FC; the stereo
    // preview folds FC into both sides at -3 dB and ignores the other lanes.
    const auto path=temp_dir()/"six.wav";
    std::ofstream out(path,std::ios::binary);
    const auto put32=[&](std::uint32_t v){for(int k=0;k<4;++k) out.put(char(v>>(8*k)));};
    const auto put16=[&](std::int16_t v){out.put(char(v));out.put(char(v>>8));};
    out.write("RIFF",4);put32(36+12);out.write("WAVE",4);
    out.write("fmt ",4);put32(16);put16(1);put16(6);put32(48000);put32(48000*12);put16(12);put16(16);
    out.write("data",4);put32(12);
    const std::int16_t frame[6]={3277,6554,16384,9999,9999,9999}; // FL .1, FR .2, FC .5, others ignored
    for(const auto v:frame) put16(v);
    out.close();
    const auto clip=audio::load_clip(path);
    require(clip && clip->left.size()==1,"6-channel clip loads");
    require(near(clip->left[0],0.1+0.5*0.70710678,2e-3) && near(clip->right[0],0.2+0.5*0.70710678,2e-3),"centre folds into L and R at -3 dB");
}

void test_music_stream() {
    const auto path=temp_dir()/"music.wav";
    constexpr unsigned frames=720000;
    std::ofstream out(path,std::ios::binary);
    const auto put16=[&](unsigned v){out.put(char(v));out.put(char(v>>8));};
    const auto put32=[&](unsigned v){put16(v);put16(v>>16);};
    out.write("RIFF",4);put32(36+frames*12);out.write("WAVEfmt ",8);put32(16);
    put16(1);put16(6);put32(48000);put32(576000);put16(12);put16(16);
    out.write("data",4);put32(frames*12);
    put16(32767);put16(0);put16(0);put16(0);put16(0);put16(0);
    out.seekp(44+(frames-1)*12);
    put16(0);put16(32767);put16(16384);put16(0);put16(0);put16(0);
    out.close();
    audio::Mixer mixer;
    const auto track=mixer.get_track();
    require(mixer.open(track,path.string()) && near(*mixer.play_time(track),15),"music duration");
    mixer.play(track);
    float first[2]={};mixer.mix(first,1);
    require(first[0]==1 && first[1]==0,"first music sample");
    mixer.seek(track,double(frames-1)/48000);
    float last[4]={};mixer.mix(last,2);
    require(near(last[0],0.35355,0.0001) && last[1]==1 && last[2]==0 && last[3]==0,"stream seek, fold-down and EOF");
    mixer.seek(track,0);
    float rewind[2]={};mixer.mix(rewind,1);
    require(rewind[0]==1 && rewind[1]==0,"music rewind");
}

void test_mixer() {
    audio::Mixer mixer;
    const auto file=constant_clip("half.wav",0.5f,1.0).string();
    const int parent=mixer.get_track();
    const int child=mixer.get_track(parent);
    require(mixer.open(child,file),"clip opens");
    const int other=mixer.get_track(),other_child=mixer.get_track(other);
    require(mixer.open(other_child,file),"shared clip opens");
    mixer.play(other_child);
    mixer.release_track(other);
    require(!mixer.playing(other_child) && !mixer.play_time(other_child) && mixer.play_time(child),
            "unloading a track must release its children and preserve other owners");
    require(!mixer.open(child,file),"reopening the same file is a no-op (VIZSoundOpen)");
    require(near(*mixer.play_time(child),1.0,1e-3),"play time is the clip length");
    require(mixer.effective_gain(child)==1.0f,"MP3Buffer default gains are 1");
    mixer.gain(parent,0.5f);
    require(near(mixer.effective_gain(child),-0.5*std::log10(0.5)),"parent gain reaches children (m_fParentGain)");
    mixer.gain(parent,1.0f);
    std::vector<float> out(2*480,0.0f);
    mixer.mix(out.data(),480);
    require(out[0]==0.0f,"a stopped track is silent");
    mixer.play(child);
    mixer.pan(parent,-1.0f);
    std::fill(out.begin(),out.end(),0.0f);
    mixer.mix(out.data(),480);
    require(near(out[0],0.5,1e-3) && near(out[1],0.5,1e-3),"playing track sums at unit gain; pan is not applied on the Matrox path");
    mixer.set_in_out(child,0.0,0.005); // position is 0.01 s after one playing block
    std::fill(out.begin(),out.end(),0.0f);
    mixer.mix(out.data(),480);
    require(out[0]==0.0f,"reading stops at the out point");
}

scene::Channel constant_channel(float value,float end) {
    scene::Channel c;
    scene::Keyframe a;a.time=0;a.value={value};
    scene::Keyframe b;b.time=end;b.value={value};
    c.keys={a,b};
    return c;
}

void test_sound_track_state_machine() {
    audio::Mixer mixer;
    const auto file=constant_clip("track.wav",0.25f,1.0).string();
    scene::SoundTrack source;source.director="Audio";source.channel=0;
    source.clips.push_back({1.0,"first",file,0.0f,1.0f});
    source.clips.push_back({3.0,"second",file,0.0f,1.0f});
    source.volume=constant_channel(100,0.5f);
    int next=100;
    audio::SoundTrack track(source,mixer,[&]{return next++;});
    track.load(mixer);
    require(track.has_animation(),"tracks with keys animate");
    require(near(track.animation_end(),4.0),"end is the last key time plus its duration");
    require(near(*track.animation_start(),0.0),"start includes the volume channel");
    const auto& keys=track.keys();
    // 42CAD0: a future key is cued once (status 0 -> 1) and nothing else acts.
    track.animate(0.5,mixer);
    require(keys[0].status==1 && keys[1].status==0,"only the first future key is cued");
    require(near(mixer.position(keys[0].buffer),0.0),"cue seeks to the clip start");
    track.animate(1.0,mixer);
    require(keys[0].status==2 && mixer.playing(keys[0].buffer),"cued key plays at its time");
    std::vector<float> out(2*48,0.0f);
    mixer.mix(out.data(),48);
    require(near(out[0],0.25,1e-3),"volume 100 keeps unity gain");
    track.animate(2.0,mixer);
    require(keys[0].status==3 && !mixer.playing(keys[0].buffer),"a finished playing key stops");
    require(keys[1].status==1,"the next key is cued in the same call");
    track.animate(2.0,mixer);
    require(keys[1].status==1,"repeated time does nothing");
    // 42CCD0: reset inside a clip seeks to (time - key + start).
    track.reset(1.5,mixer);
    require(keys[0].status==1 && keys[1].status==0,"reset classifies current and future keys");
    require(near(mixer.position(keys[0].buffer),0.5),"reset seeks into the clip");
    track.animate(1.6,mixer);
    require(keys[0].status==2,"reset key plays on the next field");
    // PauseAllTracks: status 5; resuming seeks to time-key (without the start offset).
    track.pause_all(mixer);
    require(keys[0].status==5 && !mixer.playing(keys[0].buffer),"pause marks playing keys 5");
    track.animate(1.8,mixer);
    require(keys[0].status==2 && near(mixer.position(keys[0].buffer),0.8,1e-6),"resume seeks to time-key");
    // A key already past its end that is not playing stops the scan (literal 42CAD0).
    track.reset(0.0,mixer);
    track.animate(5.0,mixer);
    require(keys[0].status==1 && keys[1].status==0,"past-end idle key returns before later keys");
    track.stop_all(mixer);
    require(keys[0].status==3 && keys[1].status==3,"StopAllTracks marks every key done");
}

void test_key_editing() {
    audio::Mixer mixer;
    const auto file=constant_clip("edit.wav",0.1f,2.0).string();
    scene::SoundTrack source;source.director="Audio";
    int next=1;
    const auto ids=[&]{return next++;};
    audio::SoundTrack track(source,mixer,ids);
    require(!track.has_animation(),"an empty track has no animation");
    auto& key=track.add_key(1.5,mixer,ids);
    require(&track.add_key(1.505,mixer,ids)==&key,"Add_key reuses a key within 0.01 s");
    require(!track.set_clipname(key,"C:\\missing\\clip.wav",mixer,[](const std::string&){return false;}) && key.clipname.empty(),
            "a missing clip clears the name");
    require(track.set_clipname(key,file,mixer,[](const std::string&){return true;}),"an existing clip opens");
    require(key.start==0.0f && near(key.end,2.0,1e-3) && near(key.duration,2.0,1e-3),"CLIPNAME SET spans the whole file");
    track.set_start(key,0.5f,mixer);
    require(near(key.start,0.5) && near(key.end,2.5,1e-3),"set_timecode_start keeps the duration");
    track.set_end(key,1.0f,mixer);
    require(near(key.duration,0.5),"set_timecode_end recomputes the duration");
    track.set_end(key,0.51f,mixer);
    require(near(key.duration,0.04,1e-6) && near(key.start,0.47,1e-6),"durations below 0.04 s move the start");
    track.set_end(key,0.01f,mixer);
    require(key.start==0.0f && near(key.end,0.04,1e-6),"a negative start clamps to 0");
    auto& volume=track.add_float_key(audio::SoundTrack::Lane::volume,0.0,ids);
    track.set_float_value(audio::SoundTrack::Lane::volume,volume,80);
    require(track.float_keys(audio::SoundTrack::Lane::volume).size()==1,"float key added");
    require(track.delete_key(key.id) && track.keys().empty(),"keys delete by id");
}

void test_input_ducker() {
    audio::InputDucker ducker;
    // "%d:%d:%d:%d*%d": frames = FF + 1800*MM + 108000*HH + 30*SS.
    ducker.play_until("p42-12:00:10:05*20");
    require(ducker.entries().size()==1 && ducker.entries()[0].playlist=="p42","playlist before the first '-'");
    require(ducker.entries()[0].end_frames==5+108000*12+30*10 && ducker.entries()[0].volume==20,"end frames and volume");
    ducker.play_until("p43-12:00:10:05");
    require(ducker.entries().back().volume==20,"four fields default to 20");
    ducker.play_until("bad");
    require(ducker.entries().size()==2,"malformed values are ignored");
    const std::uint32_t now=108000*12;
    require(ducker.cycle(now)==70.0f && ducker.cycle(now)==40.0f && ducker.cycle(now)==20.0f,"slew of 30 per cycle to the minimum");
    require(ducker.cycle(std::nullopt)==50.0f,"no timecode: entries are ignored and the target is 100");
    const std::uint32_t later=108000*12+30*11;
    require(ducker.cycle(later)==80.0f && ducker.entries().empty(),"expired entries are erased");
    require(ducker.cycle(later)==100.0f,"level returns to 100");
    ducker.play_until("a-23:59:59:00*10");
    ducker.cycle(10);
    require(ducker.entries().empty(),"an hour-23 end expires once the clock wraps to hour 0");
    ducker.play_until("b-00:00:01:00*10");
    ducker.cycle(108000*23+5);
    require(ducker.entries().size()==1,"an hour-0 end is still pending at hour 23");
    ducker.cancel_playlist("b");
    require(ducker.entries().empty(),"CancelPlaylist removes the playlist's entries");
    ducker.play_until("c-01:00:00:00*10");ducker.reset();
    require(ducker.entries().empty(),"Reset clears all entries");
}

void test_corpus_sound_tracks() {
    const std::filesystem::path scene_path="G:/VizPeak_Azul_RE/scenes_all/domesticSD/BulletinCrawl/BulletinCrawl.peak";
    if(!std::filesystem::exists(scene_path)) {std::cout<<"corpus not mounted; skipping corpus SOUND parse\n";return;}
    const auto file=peak::load(scene_path);
    const auto s=scene::read(file,peak::parse_tags(file.payload));
    require(s.sound_tracks.size()==1,"BulletinCrawl has one SOUND track");
    const auto& t=s.sound_tracks[0];
    require(t.clips.size()==25,"25 authored clip keys");
    require(t.clips[0].name=="1_Beep" && near(t.clips[0].time,0.0333667,1e-5),"first key time and name");
    require(t.clips[0].clipname=="C:\\Program Files\\vizrt\\viz\\data\\audio\\domesticSD\\crawlAudio\\1_Beep.wav","clip path");
    require(t.clips[0].start==0.0f && near(t.clips[0].end,0.421,1e-5),"clip in/out");
    require(t.director=="Audio","director name from the 1709 sibling after the SOUND block");
}
} // namespace

int main() {
    try {
        test_gain_law();
        test_wav_round_trip_and_resample();
        test_mono_duplication();
        test_six_channel_fold_down();
        test_mixer();
        test_music_stream();
        test_sound_track_state_machine();
        test_key_editing();
        test_input_ducker();
        test_corpus_sound_tracks();
    } catch(const std::exception& e) {
        std::cerr<<"FAIL: "<<e.what()<<'\n';
        return 1;
    }
    std::cout<<"audio tests passed\n";
    return 0;
}

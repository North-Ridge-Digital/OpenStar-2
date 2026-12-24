#include "videlicet/audio.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace videlicet::audio {
namespace {
std::uint32_t u32(const std::vector<std::uint8_t>& b,std::size_t at) {
    return std::uint32_t(b[at])|std::uint32_t(b[at+1])<<8|std::uint32_t(b[at+2])<<16|std::uint32_t(b[at+3])<<24;
}
std::uint16_t u16(const std::vector<std::uint8_t>& b,std::size_t at) {return std::uint16_t(b[at]|b[at+1]<<8);}
std::string lower_extension(const std::filesystem::path& path) {
    auto text=path.extension().string();
    for(auto& c:text) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}
} // namespace

std::optional<Clip> load_clip(const std::filesystem::path& path,std::string* error) {
    const auto fail=[&](std::string message)->std::optional<Clip> {if(error) *error=std::move(message);return std::nullopt;};
    // MP3Buffer::Open 51D960 dispatches on the extension ("mp3", "wav").
    const auto extension=lower_extension(path);
    if(extension==".mp3") return fail("MP3 decoding not reconstructed");
    if(extension!=".wav") return fail("Not known File Type!");
    std::ifstream in(path,std::ios::binary);
    if(!in) return fail("MP3Buffer: Error open file: "+path.string());
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
    if(bytes.size()<12 || std::memcmp(bytes.data(),"RIFF",4)!=0 || std::memcmp(bytes.data()+8,"WAVE",4)!=0)
        return fail("Error Open WAVE File!");
    std::uint16_t format=0,channels=0,bits=0;std::uint32_t rate=0;
    std::size_t data_at=0,data_size=0;
    for(std::size_t at=12;at+8<=bytes.size();) {
        const auto size=u32(bytes,at+4);
        const auto body=at+8;
        if(std::memcmp(bytes.data()+at,"fmt ",4)==0 && body+16<=bytes.size()) {
            format=u16(bytes,body);channels=u16(bytes,body+2);rate=u32(bytes,body+4);bits=u16(bytes,body+14);
        } else if(std::memcmp(bytes.data()+at,"data",4)==0) {
            data_at=body;data_size=std::min<std::size_t>(size,bytes.size()-body);
            break;
        }
        at=body+size+(size&1);
    }
    // "VIZ Only supports uncompressed wav files!" for tags other than 1 and 0xFFFE.
    if(format!=1 && format!=0xFFFE) return fail("VIZ Only supports uncompressed wav files!");
    if(!channels || !rate || !data_at || (bits!=8 && bits!=16 && bits!=24)) return fail("Error Open WAVE File!");
    const std::size_t stride=channels*(bits/8u),frames=data_size/stride;
    Clip clip;clip.rate=rate;clip.left.resize(frames);clip.right.resize(frames);
    const auto sample=[&](std::size_t frame,unsigned lane)->float {
        const auto at=data_at+frame*stride+lane*(bits/8u);
        switch(bits) {
            case 8: return float((double(bytes[at])-128.0)/127.0);   // Demux*8_2_Float
            case 16: return float(double(std::int16_t(u16(bytes,at)))/32767.0);
            default: {                                               // Demux*24_2_Float
                std::int32_t v=std::int32_t(bytes[at])|std::int32_t(bytes[at+1])<<8|std::int32_t(bytes[at+2])<<16;
                if(v&0x800000) v-=0x1000000;
                return float(double(v)/8388607.0);
            }
        }
    };
    for(std::size_t f=0;f<frames;++f) {
        clip.left[f]=sample(f,0);
        clip.right[f]=channels>1?sample(f,1):clip.left[f];
        // 5.1 files (the HD unit's VocalLocal phrases: FL, FR, FC, LFE, SL, SR) carry the voice mostly on the
        // centre lane (10 dB above FL/FR). The Star board mixes six output channels; this stereo preview folds the
        // centre into both sides at -3 dB (ITU-R BS.775 Lo/Ro). Not engine evidence (see docs/NARRATION_EVIDENCE.md).
        if(channels>=6) {
            const float centre=sample(f,2)*0.70710678f;
            clip.left[f]=std::clamp(clip.left[f]+centre,-1.0f,1.0f);
            clip.right[f]=std::clamp(clip.right[f]+centre,-1.0f,1.0f);
        }
    }
    return clip;
}

Clip resample(const Clip& clip,unsigned rate) {
    if(!rate) throw std::invalid_argument("zero resample rate");
    if(clip.rate==rate || clip.left.empty()) {Clip copy=clip;copy.rate=rate==clip.rate?clip.rate:rate;return copy;}
    const double step=double(clip.rate)/double(rate);
    const std::size_t frames=static_cast<std::size_t>(double(clip.left.size())/step);
    Clip result;result.rate=rate;result.left.resize(frames);result.right.resize(frames);
    const auto at=[&](const std::vector<float>& lane,std::size_t i) {return lane[std::min(i,lane.size()-1)];};
    for(std::size_t i=0;i<frames;++i) {
        const double position=double(i)*step;
        const auto base=static_cast<std::size_t>(position);
        const double fraction=position-double(base);
        result.left[i]=float(fraction*(at(clip.left,base+1)-at(clip.left,base))+at(clip.left,base));
        result.right[i]=float(fraction*(at(clip.right,base+1)-at(clip.right,base))+at(clip.right,base));
    }
    return result;
}

void write_wav(const std::filesystem::path& path,const std::vector<float>& interleaved,unsigned rate) {
    std::ofstream out(path,std::ios::binary);
    if(!out) throw std::runtime_error("cannot write "+path.string());
    const auto put32=[&](std::uint32_t v){for(int k=0;k<4;++k) out.put(char(v>>(8*k)));};
    const auto put16=[&](std::uint16_t v){out.put(char(v));out.put(char(v>>8));};
    const auto bytes=static_cast<std::uint32_t>(interleaved.size()*2);
    out.write("RIFF",4);put32(36+bytes);out.write("WAVE",4);
    out.write("fmt ",4);put32(16);put16(1);put16(2);put32(rate);put32(rate*4);put16(4);put16(16);
    out.write("data",4);put32(bytes);
    for(const float v:interleaved) {
        const double scaled=std::clamp(double(v),-1.0,1.0)*32767.0;
        put16(static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(scaled))));
    }
}

float gain_from_level(float level) {
    if(level<1.0f && level>0.0f) return static_cast<float>(std::log10(1.0f-level))*-0.5f;
    return level;
}

// ---- Mixer ------------------------------------------------------------------------------------

// Native HD background WAVs are 100-160 MB. Read only the PCM frames the
// mixer requests, keeping the same FL/FR + centre fold-down as load_clip.
// Other layouts and rates retain the full decode/resample path.
struct Mixer::MusicStream {
    std::ifstream file;
    std::streamoff offset=0;
    std::size_t frames=0,position=0;
    std::vector<std::uint8_t> block;
    bool open(const std::filesystem::path& path) {
        file.open(path,std::ios::binary|std::ios::ate);
        const std::streamoff size=file.tellg();
        if(size<12) return false;
        file.seekg(0);
        std::vector<std::uint8_t> h(24);
        const auto read=[&](int n){return bool(file.read(reinterpret_cast<char*>(h.data()),n));};
        if(!read(12) || std::memcmp(h.data(),"RIFF",4) || std::memcmp(h.data()+8,"WAVE",4)) return false;
        bool native=false;
        for(std::streamoff at=12;at<=size-8;) {
            file.seekg(at);
            if(!read(8)) return false;
            const auto n=u32(h,4);
            at+=8;
            if(n>size-at) return false;
            if(!std::memcmp(h.data(),"fmt ",4)) {
                if(n<16 || !read(16)) return false;
                native=(u16(h,0)==1 || u16(h,0)==0xfffe) && u16(h,2)==6 &&
                       u32(h,4)==output_rate && u16(h,12)==12 && u16(h,14)==16;
            } else if(!std::memcmp(h.data(),"data",4)) {
                if(!native || n<12) return false;
                offset=at;frames=n/12;
                return true;
            }
            at+=std::streamoff(n)+(n&1);
        }
        return false;
    }
    void mix(float* out,std::size_t first,std::size_t count,float gain) {
        if(first!=position) {file.clear();file.seekg(offset+std::streamoff(first)*12);}
        block.resize(count*12);
        file.read(reinterpret_cast<char*>(block.data()),std::streamsize(block.size()));
        const auto got=std::size_t(file.gcount())/12;
        position=first+got;
        for(std::size_t i=0;i<got;++i) {
            const auto lane=[&](unsigned k){return float(double(std::int16_t(u16(block,i*12+2*k)))/32767.0);};
            const float center=lane(2)*0.70710678f;
            for(unsigned c=0;c<2;++c) out[2*i+c]+=std::clamp(lane(c)+center,-1.0f,1.0f)*gain;
        }
    }
};

Mixer::Mixer(Resolver resolve):resolve_(std::move(resolve)) {}
Mixer::Buffer* Mixer::buffer(int track) {
    return track>=0 && std::size_t(track)<buffers_.size()?&buffers_[std::size_t(track)]:nullptr;
}
const Mixer::Buffer* Mixer::buffer(int track) const {
    return track>=0 && std::size_t(track)<buffers_.size()?&buffers_[std::size_t(track)]:nullptr;
}
int Mixer::get_track(int parent) {
    // VIZGetTrack copies only the active/3D flags from the parent; m_fParentGain
    // keeps its default until the parent's next VIZSoundGain.
    Buffer b;
    if(buffer(parent)) b.parent=parent;
    buffers_.push_back(std::move(b));
    return int(buffers_.size()-1);
}
// Scene unload ends the lifetime of this channel and its key buffers.
// Other channels can still own the same decoded music or narration.
void Mixer::release_track(int parent) {
    if(!buffer(parent)) return;
    for(auto& b:buffers_) if(b.parent==parent) b=Buffer{};
    buffers_[parent]=Buffer{};
    std::erase_if(cache_,[](const auto& entry){return entry.second.use_count()==1;});
}
bool Mixer::open(int track,const std::string& name) {
    auto* b=buffer(track);
    if(!b || name.empty()) return false;
    if(b->open && b->file==name) return false;
    b->playing=false;b->open=false;b->clip.reset();b->stream.reset();b->file=name;b->position=0;
    const auto path=resolve_?resolve_(name):std::filesystem::path(name);
    std::error_code ec;
    if(lower_extension(path)==".wav" && std::filesystem::file_size(path,ec)>=8*1024*1024 && !ec) {
        auto stream=std::make_shared<MusicStream>();
        if(stream->open(path)) {b->stream=std::move(stream);b->open=true;return true;}
    }
    auto found=cache_.find(path);
    if(found==cache_.end()) {
        std::string error;
        auto clip=load_clip(path,&error);
        if(!clip) {messages_.push_back("VIZSound "+name+": "+error);return false;}
        if(clip->rate!=output_rate) *clip=resample(*clip,output_rate);
        found=cache_.emplace(path,std::make_shared<const Clip>(std::move(*clip))).first;
    }
    b->clip=found->second;b->open=true;
    return true;
}
std::optional<double> Mixer::play_time(int track) const {
    const auto* b=buffer(track);
    if(b && b->stream) return double(b->stream->frames)/output_rate;
    if(!b || !b->clip) return std::nullopt;
    return b->clip->seconds();
}
void Mixer::set_in_out(int track,double in,double out) {if(auto* b=buffer(track)) {b->in=in;b->out=out;}}
void Mixer::seek(int track,double seconds) {if(auto* b=buffer(track)) b->position=std::max(0.0,seconds);}
void Mixer::play(int track) {if(auto* b=buffer(track)) b->playing=b->open;}
void Mixer::stop(int track) {if(auto* b=buffer(track)) b->playing=false;}
void Mixer::gain(int track,float level) {
    auto* b=buffer(track);
    if(!b) return;
    const float g=gain_from_level(level);
    b->gain=g;
    for(auto& child:buffers_) if(child.parent==track) child.parent_gain=g;
}
void Mixer::pan(int track,float level) {
    auto* b=buffer(track);
    if(!b) return;
    b->pan=level;
    for(auto& child:buffers_) if(child.parent==track) child.pan=level;
}
bool Mixer::playing(int track) const {const auto* b=buffer(track);return b && b->playing;}
double Mixer::position(int track) const {const auto* b=buffer(track);return b?b->position:0.0;}
float Mixer::effective_gain(int track) const {const auto* b=buffer(track);return b?b->gain*b->parent_gain:0.0f;}
void Mixer::mix(float* out,std::size_t frames) {
    for(auto& b:buffers_) {
        if(!b.playing || (!b.clip && !b.stream)) continue;
        const auto length=b.stream?b.stream->frames:b.clip->left.size();
        const double seconds=double(length)/output_rate;
        const float g=b.gain*b.parent_gain;
        // Reading ends at the out point (SetInOutTime) or the end of the file.
        const double limit=b.out>b.in?std::min(b.out,seconds):seconds;
        auto sample=static_cast<std::size_t>(std::llround(b.position*output_rate));
        const auto end=static_cast<std::size_t>(std::llround(limit*output_rate));
        const auto count=sample<end?std::min(frames,end-sample):0;
        if(b.stream && count) b.stream->mix(out,sample,count,g);
        else for(std::size_t f=0;f<count;++f,++sample) {
            out[2*f]+=b.clip->left[sample]*g;
            out[2*f+1]+=b.clip->right[sample]*g;
        }
        b.position+=double(frames)/output_rate;
    }
    if(input_ && !input_->left.empty()) {
        for(std::size_t f=0;f<frames;++f) {
            out[2*f]+=input_->left[input_position_]*input_gain_;
            out[2*f+1]+=input_->right[input_position_]*input_gain_;
            if(++input_position_>=input_->left.size()) input_position_=0;
        }
    }
}

// ---- SoundTrack -------------------------------------------------------------------------------

SoundTrack::SoundTrack(const scene::SoundTrack& source,Mixer& mixer,const std::function<int()>& next_id)
    :channel_(source.channel) {
    // AN_SOUND_CHANNEL's own buffer: VIZGetTrack(ParentIndex) of the stage track.
    parent_=mixer.get_track();
    for(const auto& clip:source.clips) {
        Key key;key.id=next_id();key.time=clip.time;key.name=clip.name;key.clipname=clip.clipname;
        key.start=clip.start;key.end=clip.end;key.duration=clip.end-clip.start;
        keys_.push_back(std::move(key));
    }
    const auto import=[&](const scene::Channel& channel,std::vector<FloatKey>& out) {
        for(const auto& k:channel.keys) out.push_back({next_id(),k.time,k.value.empty()?0.0f:k.value[0],k});
    };
    volume_channel_=source.volume;balance_channel_=source.balance;
    import(source.volume,volume_);import(source.balance,balance_);
    rebuild(Lane::volume);rebuild(Lane::balance);
    animation_end();
}
void SoundTrack::load(Mixer& mixer) {
    for(auto& key:keys_) {
        if(key.buffer<0) key.buffer=mixer.get_track(parent_);
        key.duration=key.end-key.start;
        mixer.open(key.buffer,key.clipname);
        mixer.set_in_out(key.buffer,key.start,key.end);
    }
}
void SoundTrack::rebuild(Lane lane) {
    auto& keys=lane==Lane::volume?volume_:balance_;
    auto& channel=lane==Lane::volume?volume_channel_:balance_channel_;
    auto& track=lane==Lane::volume?volume_track_:balance_track_;
    std::stable_sort(keys.begin(),keys.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    channel.keys.clear();
    for(const auto& k:keys) {auto source=k.source;source.time=float(k.time);source.value={k.value};channel.keys.push_back(source);}
    track.reset();
    if(channel.keys.size()>=2) track.emplace(channel);
}
std::optional<float> SoundTrack::sample(Lane lane,double time) const {
    const auto& track=lane==Lane::volume?volume_track_:balance_track_;
    if(!track) return std::nullopt; // AN_CHANNEL_FLOAT m_bDummyAnimation
    return track->sample(time);
}
void SoundTrack::animate(double time,Mixer& mixer) {
    if(!has_animation_) return;
    // AN_CHANNEL_SOUND::DoAnimateCalculation 42CAD0: at most one key acts per call.
    if(last_update_!=time) {
        last_update_=time;
        for(auto& key:keys_) {
            if(key.status==3 || key.clipname.empty()) continue;
            if(time<key.time) {
                if(key.status==0) {mixer.seek(key.buffer,key.start);key.status=1;}
                break;
            }
            if(key.duration+key.time<=time) {
                if(key.status!=2) break;
                mixer.stop(key.buffer);key.status=3; // execute_per_clip_change(0, ...) is a no-op here.
                continue;
            }
            if(key.status==5) {mixer.seek(key.buffer,time-key.time);key.status=1;}
            if(key.status==0) {mixer.seek(key.buffer,key.start);key.status=1;}
            if(key.status==1) {mixer.play(key.buffer);key.status=2;}
            break;
        }
    }
    if(const auto balance=sample(Lane::balance,time)) mixer.pan(parent_,*balance/100.0f);
    if(const auto volume=sample(Lane::volume,time)) mixer.gain(parent_,*volume/100.0f);
}
void SoundTrack::reset(double time,Mixer& mixer) {
    last_update_=time;
    Key* current=nullptr;Key* after=nullptr;Key* done=nullptr;
    for(auto& key:keys_) {
        if(key.clipname.empty()) continue;
        if(key.status==2) mixer.stop(key.buffer);
        if(key.time<=time) {
            if(time<=key.duration+key.time) {current=&key;key.status=1;}
            else {done=&key;key.status=3;}
        } else {
            if(!after) after=&key;
            key.status=0;
        }
    }
    if(current) {mixer.seek(current->buffer,time-current->time+current->start);current->status=1;}
    else if(after) {mixer.seek(after->buffer,after->start);after->status=1;}
    else if(done) {mixer.stop(done->buffer);done->status=1;}
}
void SoundTrack::stop_all(Mixer& mixer) {
    for(auto& key:keys_) {if(key.buffer>=0) mixer.stop(key.buffer);key.status=3;}
}
void SoundTrack::pause_all(Mixer& mixer) {
    for(auto& key:keys_) if(key.buffer>=0 && key.status==2) {mixer.stop(key.buffer);key.status=5;}
}
std::optional<double> SoundTrack::animation_start() const {
    std::optional<double> start;
    const auto take=[&](double v){if(!start || v<*start) start=v;};
    if(!keys_.empty()) take(std::max(0.0,keys_.front().time));
    if(!volume_channel_.keys.empty()) take(volume_channel_.keys.front().time);
    if(!balance_channel_.keys.empty()) take(balance_channel_.keys.front().time);
    return start;
}
double SoundTrack::animation_end() {
    double end=0;
    if(!keys_.empty()) end=std::max(end,double(keys_.back().duration)+keys_.back().time);
    const auto lane=[&](const scene::Channel& c) {
        if(c.keys.empty()) return;
        double last=c.keys.back().time;
        if(c.swing) last*=2;
        if(c.loop) last*=c.loop_count;
        end=std::max(end,last);
    };
    lane(balance_channel_);lane(volume_channel_);
    has_animation_=end!=0.0;
    return end;
}
SoundTrack::Key& SoundTrack::add_key(double time,Mixer& mixer,const std::function<int()>& next_id) {
    auto at=keys_.begin();
    for(;at!=keys_.end();++at) {
        if(std::fabs(float(at->time)-float(time))<=0.0099999998) return *at;
        if(at->time>time) break;
    }
    Key key;key.id=next_id();key.time=time;key.buffer=mixer.get_track(parent_);
    auto& inserted=*keys_.insert(at,std::move(key));
    animation_end();
    return inserted;
}
bool SoundTrack::delete_key(int id) {
    const auto at=std::find_if(keys_.begin(),keys_.end(),[&](const Key& k){return k.id==id;});
    if(at==keys_.end()) return false;
    keys_.erase(at);animation_end();return true;
}
SoundTrack::Key* SoundTrack::key(int id) {
    for(auto& k:keys_) if(k.id==id) return &k;
    return nullptr;
}
bool SoundTrack::set_clipname(Key& key,const std::string& path,Mixer& mixer,const std::function<bool(const std::string&)>& exists) {
    key.clipname=path;
    if(!exists(path)) {key.clipname.clear();return false;} // "ERROR : CLIP %s Not found"
    set_start(key,0.0f,mixer);
    mixer.open(key.buffer,key.clipname);
    const auto length=mixer.play_time(key.buffer);
    // VIZSoundGetPlayTime answers -1 ms (as -0.001 s) when the clip has no play time.
    set_end(key,length?float(std::trunc(*length*1000.0)/1000.0):-0.001f,mixer);
    animation_end();
    return true;
}
void SoundTrack::set_start(Key& key,float value,Mixer& mixer) {
    key.start=std::max(0.0f,value);
    key.end=key.duration+key.start;
    mixer.set_in_out(key.buffer,key.start,key.end);
    animation_end();
}
void SoundTrack::set_end(Key& key,float value,Mixer& mixer) {
    const float v=std::max(0.0f,value);
    key.duration=v-key.start;key.end=v;
    if(key.duration<0.04f) {
        key.start=v-0.039999999f;
        if(key.start<0.0f) {key.start=0.0f;key.end=0.039999999f;}
        key.duration=key.end-key.start;
    }
    mixer.set_in_out(key.buffer,key.start,key.end);
    animation_end();
}
SoundTrack::FloatKey& SoundTrack::add_float_key(Lane lane,double time,const std::function<int()>& next_id) {
    auto& keys=lane==Lane::volume?volume_:balance_;
    for(auto& k:keys) if(std::fabs(float(k.time)-float(time))<=0.0099999998) return k;
    FloatKey key;key.id=next_id();key.time=time;key.value=0;key.source.value={0};
    keys.push_back(key);
    const int id=key.id;
    rebuild(lane);animation_end();
    return *float_key(lane,id);
}
bool SoundTrack::delete_float_key(Lane lane,int id) {
    auto& keys=lane==Lane::volume?volume_:balance_;
    const auto at=std::find_if(keys.begin(),keys.end(),[&](const FloatKey& k){return k.id==id;});
    if(at==keys.end()) return false;
    keys.erase(at);rebuild(lane);animation_end();return true;
}
SoundTrack::FloatKey* SoundTrack::float_key(Lane lane,int id) {
    auto& keys=lane==Lane::volume?volume_:balance_;
    for(auto& k:keys) if(k.id==id) return &k;
    return nullptr;
}
void SoundTrack::set_float_value(Lane lane,FloatKey& key,float value) {key.value=value;rebuild(lane);}

// ---- I2AudioControl ---------------------------------------------------------------------------

void InputDucker::play_until(std::string_view value) {
    const std::string text(value);
    const auto dash=text.find('-');
    if(dash==std::string::npos || dash+1>=text.size()) return;
    const std::string playlist=text.substr(0,dash);
    int hh=0,mm=0,ss=0,ff=0,volume=0;
    const char* tail=text.c_str()+dash+1;
    if(std::sscanf(tail,"%d:%d:%d:%d*%d",&hh,&mm,&ss,&ff,&volume)==5) {
        entries_.push_back({playlist,ff+1800*mm+108000*hh+30*ss,volume});
        return;
    }
    if(std::sscanf(tail,"%d:%d:%d:%d",&hh,&mm,&ss,&ff)==4)
        entries_.push_back({playlist,ff+1800*mm+108000*hh+30*ss,20});
}
void InputDucker::cancel_playlist(std::string_view playlist) {
    std::erase_if(entries_,[&](const Entry& e){return e.playlist==playlist;});
}
float InputDucker::cycle(std::optional<std::uint32_t> timecode) {
    float target=100.0f;
    if(timecode) {
        const auto now=static_cast<std::int32_t>(*timecode);
        // sub_10001720: an entry expires once its end lies behind now, with a
        // midnight wrap (23h end vs 0h now expires; 0h end vs 23h now does not).
        const auto expired=[&](std::int32_t end) {
            const auto end_hour=end/108000,now_hour=now/108000;
            if(end_hour==23 && now_hour==0) return true;
            if(end_hour==0 && now_hour==23) return false;
            return end<now;
        };
        for(auto it=entries_.begin();it!=entries_.end();) {
            if(expired(it->end_frames)) {it=entries_.erase(it);continue;}
            target=std::min(target,float(it->volume));
            ++it;
        }
    }
    if(level_>target) level_=std::max(target,level_-30.0f);
    else if(level_<target) level_=std::min(target,level_+30.0f);
    return level_;
}

} // namespace videlicet::audio

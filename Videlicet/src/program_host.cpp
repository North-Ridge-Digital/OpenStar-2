// `videlicet program-host`: the Viz engine on a virtual clock, driven over
// stdin/stdout, recording the composited program frame to video and the mixed
// audio to a WAV. Used for deterministic offline playlist renders: an external
// controller (tests/recon/azul_playlist_video.py, a port of the i2
// RenderController) sends the same command stream it would send `videlicet
// serve` and advances virtual time itself, so nothing depends on wall time.
//
// Wire protocol (binary safe, request -> one response):
//   "S <n>\n" + n bytes   command bytes (NUL-separated), queued on connection 1
//   "A <us>\n"            advance virtual time by <us> microseconds (runs fields)
//   "R <0|1>\n"           stop / start recording (video frames + audio)
//   "Q\n"                 finish outputs and exit
// Response: "OK <virtual_us> <replies_len> <datagrams_len>\n" + replies + datagrams
// (each NUL terminated exactly as the server would send them).
#include "videlicet/cmr_licence.hpp"
#include "videlicet/audio.hpp"
#include "videlicet/viz_config.hpp"
#include "videlicet/viz_engine.hpp"

#include <algorithm>
#include <cmath>
#include "videlicet/viz_protocol.hpp"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace videlicet::viz {
namespace {
bool read_exact(void* out,std::size_t count) {
    auto* bytes=static_cast<char*>(out);
    while(count) {
        const auto got=std::fread(bytes,1,count,stdin);
        if(!got) return false;
        bytes+=got;count-=got;
    }
    return true;
}
bool read_line(std::string& line) {
    line.clear();
    for(int c=std::fgetc(stdin);c!=EOF;c=std::fgetc(stdin)) {
        if(c=='\n') return true;
        line.push_back(char(c));
    }
    return !line.empty();
}
struct Host {
    EngineOptions options;
    std::string ffmpeg="ffmpeg";
    std::string video_path,audio_path;
    unsigned crf=16;
    std::int64_t base_epoch_ms=0;
    double virtual_us=0,next_field_us=0;
    double period_us=1001.0/60000.0*1e6;  // one engine field: 1 / Engine::field_rate() once the engine exists
    std::uint64_t fields_per_frame=2;     // engine fields per 29.97 Hz video frame
    std::uint64_t field_index=0;
    bool recording=false;
    std::uint64_t record_field=0;
    std::vector<float> audio;
    FILE* encoder=nullptr;
    std::uint64_t frames_written=0;
    std::unique_ptr<Engine> engine;
    std::string replies,datagrams;

    std::chrono::system_clock::time_point wall(double us) const {
        return std::chrono::system_clock::time_point(std::chrono::milliseconds(base_epoch_ms+std::int64_t(us/1000.0)));
    }
    void open_encoder() {
        if(encoder || video_path.empty()) return;
        const auto& v=*options.video;
        // cmd /c strips the outer quote pair when the line starts with a quote, so wrap it all.
        const std::string command="\"\""+ffmpeg+"\" -y -loglevel error -f rawvideo -pix_fmt rgba -s "+std::to_string(v.width)+"x"+
            std::to_string(v.height)+" -r 30000/1001 -i - -c:v libx264 -crf "+std::to_string(crf)+
            " -preset medium -pix_fmt yuv420p -movflags +faststart \""+video_path+"\"\"";
        encoder=_popen(command.c_str(),"wb");
        if(!encoder) throw std::runtime_error("cannot start ffmpeg: "+command);
    }
    void close_encoder() {
        if(encoder) {_pclose(encoder);encoder=nullptr;}
    }
    bool loading=false;
    void collect() {
        for(auto& reply:engine->take_replies()) replies+=reply.payload;
        for(auto& datagram:engine->take_datagrams()) {
            if(datagram.payload.rfind("BACKGROUND BEGIN ",0)==0) loading=true;
            if(datagram.payload.rfind("BACKGROUND END ",0)==0) loading=false;
            datagrams+=datagram.payload;
        }
        for(const auto& line:engine->take_log()) std::cerr<<"[engine] "<<line<<"\n";
    }
    void run_field() {
        const auto accurate=static_cast<std::uint64_t>(base_epoch_ms+std::int64_t(next_field_us/1000.0));
        engine->field(wall_timecode(wall(next_field_us),false),accurate);
        collect();
        // The engine's background loader decodes assets on a real worker thread, but this clock is
        // virtual and runs much faster than real time. Wait for the loader deterministically: once a
        // load has begun, complete it now and deliver its END feedback on a following field.
        while(loading) {
            engine->complete_background_loads();
            collect();
            if(!loading) break;
            const auto accurate2=static_cast<std::uint64_t>(base_epoch_ms+std::int64_t(next_field_us/1000.0));
            engine->field(wall_timecode(wall(next_field_us),false),accurate2);
            collect();
        }
        if(recording) {
            if(((field_index-record_field)%fields_per_frame)==0 && encoder) {
                const auto image=engine->snapshot(options.video->width,options.video->height);
                if(image.rgba.size()!=std::size_t(options.video->width)*options.video->height*4)
                    throw std::runtime_error("unexpected snapshot size");
                std::fwrite(image.rgba.data(),1,image.rgba.size(),encoder);
                ++frames_written;
            }
        }
        ++field_index;
    }
    void advance(double us) {
        const double target=virtual_us+us;
        while(next_field_us<=target) {
            virtual_us=next_field_us;
            run_field();
            next_field_us+=period_us;
        }
        virtual_us=target;
    }
    void respond() {
        std::printf("OK %lld %zu %zu\n",static_cast<long long>(virtual_us),replies.size(),datagrams.size());
        std::fwrite(replies.data(),1,replies.size(),stdout);
        std::fwrite(datagrams.data(),1,datagrams.size(),stdout);
        std::fflush(stdout);
        replies.clear();datagrams.clear();
    }
};
} // namespace

int program_host(int argc,char** argv) {
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
    Host host;
    if(argc<3) throw std::invalid_argument("program-host <pool> --video <w> <h> <aspect> <key> [options]");
    host.options.pool=argv[2];
    unsigned samples=8;
    cmr::licence::Options licences;
    host.base_epoch_ms=1483375860000ll; // 2017-01-02 17:51:00 UTC = 10:51 MST at Pecos, NM (the saved data snapshot).
    for(int i=3;i<argc;++i) {
        const std::string_view arg=argv[i];
        const auto value=[&](int at)->std::string {
            if(at>=argc) throw std::invalid_argument("missing option value");
            return argv[at];
        };
        if(arg=="--video") {
            const auto width=unsigned(std::stoul(value(i+1))),height=unsigned(std::stoul(value(i+2)));
            const auto aspect=std::stod(value(i+3));const auto key=unsigned(std::stoul(value(i+4)));i+=4;
            std::optional<bool> preshaped;
            const auto cfg=runtime::viz_cfg_value(host.options.pool.parent_path(),"preshaped_key");
            if(cfg && (*cfg=="0" || *cfg=="1")) preshaped=*cfg=="1";
            host.options.video=render::VideoConfiguration{width,height,aspect,false,0,key,preshaped};
        }
        else if(arg=="--samples") samples=unsigned(std::stoul(value(++i)));
        else if(arg=="--datapool-config") host.options.datapool_config_directory=value(++i);
        else if(arg=="--maps") host.options.map_directories.emplace_back(value(++i));
        else if(arg=="--viz-licences") licences.licences=value(++i);
        else if(arg=="--vizkey") licences.vizkey=value(++i);
        else if(arg=="--path-alias") {
            const auto text=value(++i);const auto eq=text.find('=');
            if(eq==std::string::npos || eq==0) throw std::invalid_argument("--path-alias needs FROM=TO");
            host.options.path_aliases.emplace_back(text.substr(0,eq),std::filesystem::path(text.substr(eq+1)));
        }
        else if(arg=="--base-epoch-ms") host.base_epoch_ms=std::stoll(value(++i));
        else if(arg=="--out-video") host.video_path=value(++i);
        else if(arg=="--out-audio") host.audio_path=value(++i);
        else if(arg=="--ffmpeg") host.ffmpeg=value(++i);
        else if(arg=="--crf") host.crf=unsigned(std::stoul(value(++i)));
        else throw std::invalid_argument("unknown program-host option: "+std::string(arg));
    }
    if(!licences.licences.empty()) cmr::licence::configure(licences);
    if(!host.options.video) throw std::invalid_argument("program-host requires --video");
    host.options.video->samples=samples;
    Host* self=&host;
    host.options.wall_clock=[self]{return self->wall(self->virtual_us);};
    host.options.audio_sink=[self](const float* block,std::size_t frames) {
        if(self->recording) self->audio.insert(self->audio.end(),block,block+frames*2);
    };
    host.engine=std::make_unique<Engine>(host.options);
    // The unit's step rate (docs/ENGINE_FIELD_RATE.md): 29.97 on the IntelliStar units, so every field is a video frame.
    host.period_us=1e6/host.engine->field_rate();
    host.fields_per_frame=std::max<std::uint64_t>(1,static_cast<std::uint64_t>(std::lround(host.engine->field_rate()*1001.0/30000.0)));
    Framer framer;
    std::string line;
    while(read_line(line)) {
        if(line.rfind("S ",0)==0) {
            const auto count=std::stoul(line.substr(2));
            std::string bytes(count,'\0');
            if(count && !read_exact(bytes.data(),count)) break;
            for(auto& command:framer.feed(bytes)) host.engine->queue(1,std::move(command));
            host.respond();
        }
        else if(line.rfind("A ",0)==0) {host.advance(std::stod(line.substr(2)));host.respond();}
        else if(line.rfind("R ",0)==0) {
            const bool on=line.substr(2)=="1";
            if(on && !host.recording) {
                host.open_encoder();
                host.audio.clear();
                host.recording=true;host.record_field=host.field_index;
            } else if(!on) host.recording=false;
            host.respond();
        }
        else if(line.rfind("P ",0)==0) {
            const auto image=host.engine->snapshot(host.options.video->width,host.options.video->height);
            render::save_png(line.substr(2),image);
            host.respond();
        }
        else if(line=="Q") break;
        else {std::cerr<<"program-host: bad request "<<line<<"\n";break;}
    }
    host.recording=false;
    host.close_encoder();
    if(!host.audio_path.empty() && !host.audio.empty()) audio::write_wav(host.audio_path,host.audio,audio::output_rate);
    std::cerr<<"program-host: frames="<<host.frames_written<<" audio_frames="<<host.audio.size()/2<<" fields="<<host.field_index<<"\n";
    std::printf("OK %lld 0 0\n",static_cast<long long>(host.virtual_us));
    std::fflush(stdout);
    return 0;
}
} // namespace videlicet::viz

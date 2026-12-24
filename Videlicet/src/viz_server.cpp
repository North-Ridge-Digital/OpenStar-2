#include "videlicet/viz_engine.hpp"
#include "videlicet/viz_protocol.hpp"
#include "videlicet/tsii_output.hpp"
#include "async_stderr.hpp"
#include "viz_window.hpp"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <timeapi.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>
#include <iostream>
#include <map>
#include <sstream>
#include <string_view>
#include <thread>

namespace videlicet::viz {

std::uint32_t wall_timecode(std::chrono::system_clock::time_point now,bool local) {
    const auto seconds=std::chrono::time_point_cast<std::chrono::seconds>(now);
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-seconds).count();
    const std::time_t t=std::chrono::system_clock::to_time_t(seconds);
    std::tm parts{};
    if(local) localtime_s(&parts,&t);else gmtime_s(&parts,&t);
    const auto frames=static_cast<std::uint32_t>(static_cast<double>(ms)*29.97/1000.0+0.5);
    return static_cast<std::uint32_t>(((parts.tm_hour*60+parts.tm_min)*60+parts.tm_sec)*30)+frames;
}

std::uint32_t vitc_timecode(std::chrono::system_clock::time_point now,bool local) {
    const auto seconds=std::chrono::time_point_cast<std::chrono::seconds>(now);
    const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-seconds).count();
    const std::time_t t=std::chrono::system_clock::to_time_t(seconds);
    std::tm parts{};
    if(local) localtime_s(&parts,&t);else gmtime_s(&parts,&t);
    return vitc_retrace_counter(vitc_from_time_of_day(parts.tm_hour,parts.tm_min,parts.tm_sec,static_cast<int>(ms)));
}

namespace {
struct Connection {SOCKET socket=INVALID_SOCKET;Framer framer;std::uint32_t address=0;};
constexpr std::size_t max_connections=30; // TcpQueue open_connection[30].

bool send_all(SOCKET socket,const std::string& payload) {
    std::size_t sent=0;
    while(sent<payload.size()) {
        const int n=send(socket,payload.data()+sent,static_cast<int>(payload.size()-sent),0);
        if(n==SOCKET_ERROR) {
            if(WSAGetLastError()==WSAEWOULDBLOCK) {std::this_thread::sleep_for(std::chrono::milliseconds(1));continue;}
            return false;
        }
        sent+=static_cast<std::size_t>(n);
    }
    return true;
}
// Kernel+user CPU time of this thread. Unlike wall time it does not include
// waiting for a busy machine or GPU, so it is comparable across noisy runs.
double thread_cpu_ms() {
    FILETIME created,exited,kernel,user;
    if(!GetThreadTimes(GetCurrentThread(),&created,&exited,&kernel,&user)) return 0;
    const auto value=[](const FILETIME& f) {return double((std::uint64_t(f.dwHighDateTime)<<32)|f.dwLowDateTime)/1e4;};
    return value(kernel)+value(user);
}
} // namespace

namespace {
std::atomic<bool> stop_requested{false};
}
void request_server_stop() {stop_requested=true;}
namespace {
BOOL WINAPI console_ctrl_handler(DWORD event) {  // CVizApp::_consoleCtrlHandler 006E50B0 (__stdcall)
    switch(event) {
    case CTRL_C_EVENT: case CTRL_BREAK_EVENT: case CTRL_CLOSE_EVENT:
        if(MessageBoxA(nullptr,"Do you want to quit viz|engine?\nNote: all unsaved data will be lost!","viz|engine",0x51124u)==IDYES) request_server_stop();
        return TRUE;
    case CTRL_LOGOFF_EVENT: case CTRL_SHUTDOWN_EVENT:
        request_server_stop();
        return TRUE;
    default:
        return FALSE;
    }
}
}
void install_console_ctrl_handler() {SetConsoleCtrlHandler(console_ctrl_handler,TRUE);}

int run_server(EngineOptions engine_options,ServerOptions options) {
    WSADATA wsa{};
    if(WSAStartup(MAKEWORD(2,2),&wsa)!=0) throw std::runtime_error("WSAStartup failed");
    struct Cleanup {~Cleanup(){WSACleanup();}} cleanup;
    // The field clock waits in select(); at the default ~15.6 ms system timer
    // granularity a wait can overshoot a whole 16.7 ms field.
    timeBeginPeriod(1);
    struct TimerPeriod {~TimerPeriod(){timeEndPeriod(1);}} timer_period;

    SOCKET listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    if(listener==INVALID_SOCKET) throw std::runtime_error("socket open failed");
    const BOOL yes=TRUE;
    setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&yes),sizeof yes);
    setsockopt(listener,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<const char*>(&yes),sizeof yes);
    sockaddr_in address{};address.sin_family=AF_INET;address.sin_addr.s_addr=htonl(options.bind_localhost?INADDR_LOOPBACK:INADDR_ANY);address.sin_port=htons(options.port);
    if(bind(listener,reinterpret_cast<sockaddr*>(&address),sizeof address)==SOCKET_ERROR) throw std::runtime_error("cannot bind socket");
    if(listen(listener,10)==SOCKET_ERROR) throw std::runtime_error("cannot listen to socket");
    u_long nonblocking=1;ioctlsocket(listener,FIONBIO,&nonblocking);
    SOCKET udp=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(options.feedback_port!=0) {
        sockaddr_in local{};local.sin_family=AF_INET;local.sin_addr.s_addr=htonl(options.bind_localhost?INADDR_LOOPBACK:INADDR_ANY);
        local.sin_port=htons(options.feedback_port);
        // ReOpenPort prints "CommandFeedBack :: ReOpenPort %d" only when the socket opened; serve keeps sending from an
        // ephemeral port instead of disabling feedback, so a second engine on one PC still answers.
        if(bind(udp,reinterpret_cast<sockaddr*>(&local),sizeof local)==SOCKET_ERROR)
            std::cerr<<"feedback port "<<options.feedback_port<<" in use, sending from an ephemeral port\n";
    }
    std::cerr<<"waiting for connect requests on port "<<options.port<<"\n";

#ifdef VIDELICET_HAVE_TSII
    std::unique_ptr<TsiiOutput> tsii;
    if(options.tsii) tsii=std::make_unique<TsiiOutput>();
    if(tsii) {
        auto previous=std::move(engine_options.audio_sink);
        TsiiOutput* output=tsii.get();
        engine_options.audio_sink=[output,previous=std::move(previous)](const float* samples,std::size_t frames) {
            output->queue_audio(samples,frames);
            if(previous) previous(samples,frames);
        };
    }
#else
    if(options.tsii) throw std::runtime_error("this build has no TSii output (libtsii not found at configure time)");
#endif
    // Offline replay only. Exercise the TSii readback path without opening shared memory.
    std::vector<std::uint8_t> probe;
    if(!options.tsii && !options.window_monitor && engine_options.video && std::getenv("VIDELICET_SLOT_PROFILE"))
        probe.resize(std::size_t(options.window_width)*options.window_height*4);
    Engine engine(std::move(engine_options));
#ifdef VIDELICET_HAVE_TSII
    std::uint64_t tsii_fields=0;
    // Optional PC playout policy. Keep feeding VITC, commands and audio on
    // every slot. When a draw runs long, reuse only the previous RGBA pixels
    // to recover queue headroom. Never retain a pointer into a published slot.
    std::vector<std::uint8_t> last_picture;
    if(tsii && std::getenv("VIDELICET_TSII_PACING"))
        last_picture.resize(std::size_t(tsii->width())*tsii->height()*4);
    std::string last_layers;
    double debt_ms=0;
    unsigned consecutive_holds=0,held=0;
    const bool azul_loop=std::getenv("VIDELICET_AZUL_LOOP")!=nullptr;
    bool have_azul_picture=false;
    unsigned seam_fields=0, sidebar_fields=0;
    std::string radar_instance,back_instance;
    std::vector<std::uint8_t> sidebar_picture;

    double tsii_wait_ms=0,tsii_field_ms=0,tsii_render_ms=0,tsii_output_ms=0;
    std::uint64_t tsii_prof_frames=0;
    std::vector<double> tsii_render_samples;
    const bool tsii_timing=options.tsii && std::getenv("VIDELICET_TSII_PROFILE")!=nullptr;
#else
    if(options.tsii) throw std::runtime_error("this build has no TSii output (libtsii not found at configure time)");
#endif
    // Live output: diagnostics must never cost a field (see AsyncStderr).
    std::unique_ptr<AsyncStderr> async_stderr;
    if(options.window_monitor && !std::getenv("VIDELICET_SYNC_STDERR")) async_stderr=std::make_unique<AsyncStderr>();
    std::unique_ptr<LiveWindow> window;
    if(options.window_monitor) window=std::make_unique<LiveWindow>(*options.window_monitor,options.window_width,options.window_height);
    std::uint64_t window_fields=0,render_count=0,dropped_fields=0,late_renders=0,skipped_since_render=0;
    bool gdi_fallback=false;
    double last_render_ms=0;
    double render_ms=0;
    // Scheduling policy for skipping a render. `every` (default): render whenever
    // the loop is on schedule (at least half a field remains) and skip only while
    // catching up after an overrun, as an engine that renders every field does.
    // `predict` (VIDELICET_WINDOW_POLICY=predict): also skip a field whose render,
    // estimated from the previous one, might not fit before the next field; on the
    // LOT8 playlist that skipped 2-3 times as many fields as the clock lost
    // (docs/LIVE_PLAYBACK_PROFILE.md).
    const char* policy_setting=std::getenv("VIDELICET_WINDOW_POLICY");
    const bool render_every_field=!(policy_setting && std::string_view(policy_setting)=="predict");
    // One engine field per output step: 1 / VID_refresh_rate of the unit's VIZ.cfg (docs/ENGINE_FIELD_RATE.md; 29.97 on the units).
    const double field_seconds=1.0/engine.field_rate();
    const double field_ms=1000.0*field_seconds;
    const bool trace_renders=std::getenv("VIDELICET_WINDOW_TRACE")!=nullptr; // one line per presented frame
    // VIDELICET_WINDOW_PROFILE: one `[prof]` line per field (docs/LIVE_PLAYBACK_PROFILE.md).
    const bool profile=window && std::getenv("VIDELICET_WINDOW_PROFILE");
    const auto profile_start=std::chrono::steady_clock::now();
    std::uint64_t overrun_renders=0,overrun_fields=0; // renders longer than a field, and the field boundaries they spanned
    std::vector<double> window_renders; // render times since the last report
    double render_cpu_ms=0;std::uint64_t render_cpu_samples=0; // thread CPU time spent rendering since the last report
    std::vector<double> field_times;    // engine.field() times since the last report
    // Field slots on the wall clock since the first field. A field that overran
    // (a scene load) swallows the slots it spanned without counting as a field,
    // so `fields` alone understates what a viewer loses: no_new_frame is
    // slots - rendered.
    std::optional<std::chrono::steady_clock::time_point> first_field_time;
    const auto report=[&] {
        std::ostringstream line; // one write, so a killed process cannot truncate it
        line<<"[videlicet] program output: fields="<<window_fields<<" rendered="<<render_count<<" dropped="<<dropped_fields;
        if(first_field_time) {
            const auto slots=static_cast<long long>(std::chrono::duration<double>(std::chrono::steady_clock::now()-*first_field_time).count()/field_seconds)+1;
            line<<" slots="<<slots<<" no_new_frame="<<slots-static_cast<long long>(render_count);
        }
        line
            <<" overrun="<<overrun_renders<<"/"<<overrun_fields<<" late(forced)="<<late_renders<<" avg_render="<<render_ms<<"ms";
        if(!window_renders.empty()) {
            std::sort(window_renders.begin(),window_renders.end());
            line<<" p50="<<window_renders[window_renders.size()/2]<<"ms p95="<<window_renders[window_renders.size()*95/100]<<"ms";
            window_renders.clear();
        }
        if(render_cpu_samples) {
            line<<" cpu/render="<<render_cpu_ms/double(render_cpu_samples)<<"ms";
            render_cpu_ms=0;render_cpu_samples=0;
        }
        if(!field_times.empty()) {
            std::sort(field_times.begin(),field_times.end());
            line<<" field_p50="<<field_times[field_times.size()/2]<<"ms field_p95="<<field_times[field_times.size()*95/100]<<"ms";
            field_times.clear();
        }
        line<<"\n";
        std::cerr<<line.str()<<std::flush;
    };
    std::map<std::uint64_t,Connection> connections;
    std::uint64_t next_id=1;
    const auto period=std::chrono::duration<double>(field_seconds);
    auto next_field=std::chrono::steady_clock::now();
    std::map<std::pair<std::string,std::uint16_t>,sockaddr_in> resolved;

    const auto resolve=[&](const std::string& host,std::uint16_t port)->const sockaddr_in* {
        const auto key=std::make_pair(host,port);
        if(auto found=resolved.find(key);found!=resolved.end()) return &found->second;
        addrinfo hints{};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_DGRAM;
        addrinfo* result=nullptr;
        if(getaddrinfo(host.c_str(),nullptr,&hints,&result)!=0 || !result) return nullptr;
        sockaddr_in target=*reinterpret_cast<sockaddr_in*>(result->ai_addr);
        freeaddrinfo(result);
        target.sin_port=htons(port);
        return &(resolved[key]=target);
    };

    while(!engine.exit_requested() && !stop_requested) {
        // Accept and read until the next field boundary.
        const auto now=std::chrono::steady_clock::now();
        auto wait=std::max(std::chrono::steady_clock::duration::zero(),
                           std::chrono::duration_cast<std::chrono::steady_clock::duration>(next_field-now));
#ifdef VIDELICET_HAVE_TSII
        // On the TSii the field clock is Blender::getFrame (WaitForNextField), and it comes first: viz.exe's socket thread queues
        // commands at any time and Check_Command takes them after the wait, so a command that arrived while the field was
        // awaited is this field's. Reading the sockets before the wait put it a field late: STAGE START answered, the
        // controller's GET_TIMELINE sent at once answered one field of director time where stock answers 0.000000
        // (integration runs vf1-viz / stockref-viz).
        std::uint32_t tsii_counter=0;
        auto tsii_t0=std::chrono::steady_clock::now();
        if(tsii) {tsii_counter=tsii->wait_for_next_field();wait=std::chrono::steady_clock::duration::zero();}
#endif
        fd_set read_set;FD_ZERO(&read_set);FD_SET(listener,&read_set);
        for(auto& [id,connection]:connections) FD_SET(connection.socket,&read_set);
        timeval timeout{};
        const auto micros=std::chrono::duration_cast<std::chrono::microseconds>(wait).count();
        timeout.tv_sec=static_cast<long>(micros/1000000);timeout.tv_usec=static_cast<long>(micros%1000000);
        if(select(0,&read_set,nullptr,nullptr,&timeout)>0) {
            if(FD_ISSET(listener,&read_set)) {
                sockaddr_in peer{};int length=sizeof peer;
                const SOCKET accepted=accept(listener,reinterpret_cast<sockaddr*>(&peer),&length);
                if(accepted!=INVALID_SOCKET) {
                    if(connections.size()>=max_connections) {
                        std::cerr<<"connection refused - too many open connections\n";closesocket(accepted);
                    } else {
                        setsockopt(accepted,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<const char*>(&yes),sizeof yes);
                        connections[next_id++]=Connection{accepted,{},peer.sin_addr.s_addr};
                    }
                }
            }
            std::vector<std::uint64_t> closed;
            for(auto& [id,connection]:connections) {
                if(!FD_ISSET(connection.socket,&read_set)) continue;
                char buffer[0x2000];
                const int n=recv(connection.socket,buffer,sizeof buffer-1,0);
                if(n<=0) {
                    // TcpQueue: an unterminated tail is still queued when the peer closes.
                    if(!connection.framer.pending().empty()) engine.queue(id,connection.framer.pending(),connection.address);
                    closed.push_back(id);continue;
                }
                for(auto& command:connection.framer.feed(std::string_view(buffer,static_cast<std::size_t>(n)))) {
                    if(options.verbose) std::cerr<<"< "<<command<<"\n";
                    engine.queue(id,std::move(command),connection.address);
                }
            }
            for(const auto id:closed) {closesocket(connections[id].socket);connections.erase(id);}
        }
#ifdef VIDELICET_HAVE_TSII
        if(tsii) {
            // The render cycle of viz.exe on the TSii: WaitForNextField (getFrame + VITC) -> Check_Command and the field ->
            // RENDER_EDITOR::do_redraw -> OutputFieldFromFramebuffer (readback into the slot, putFrame).
            const auto counter=tsii_counter;
            const auto wall=std::chrono::system_clock::now();
            const auto accurate=static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(wall.time_since_epoch()).count());
            const auto tsii_t1=std::chrono::steady_clock::now();
            engine.field(counter,accurate);
            for(auto& reply:engine.take_replies()) {
                if(options.verbose) std::cerr<<"> "<<reply.payload.substr(0,reply.payload.size()-1)<<"\n";
                if(auto found=connections.find(reply.connection);found!=connections.end())
                    if(!send_all(found->second.socket,reply.payload)) std::cerr<<"unable to send answer\n";
            }
            for(auto& datagram:engine.take_datagrams())
                if(const auto* target=resolve(datagram.host,datagram.port))
                    sendto(udp,datagram.payload.data(),static_cast<int>(datagram.payload.size()),0,
                           reinterpret_cast<const sockaddr*>(target),sizeof *target);
            const auto tsii_t2=std::chrono::steady_clock::now();
            if(last_picture.empty()) {
                engine.read_program_slot(tsii->width(),tsii->height(),tsii->video());
            } else {
                // The HD mixer consumes 30000/1001 slots/s. Leave room for
                // socket work and short scheduling delays. Ignore getFrame
                // wait time, which means the pipeline already has enough data.
                constexpr double budget_ms=30.0;
                const auto layers=engine.on_air_summary();
                const double commands_ms=std::chrono::duration<double,std::milli>(tsii_t2-tsii_t1).count();
                auto* slot=tsii->video();
                // The two animated suns can exhaust the HD mixer queue. Reuse
                // alternate pictures on that board, still ticking and mixing every slot.
                const bool almanac=azul_loop && layers.find("Sun-MoonAlmanac")!=std::string::npos;
                if(!seam_fields && layers==last_layers && consecutive_holds<2 &&
                   ((almanac && !consecutive_holds) || debt_ms+commands_ms>=budget_ms/2)) {
                    std::memcpy(slot,last_picture.data(),last_picture.size());
                    ++held;
                    ++consecutive_holds;
                } else {
                    engine.read_program_slot(tsii->width(),tsii->height(),slot);
                    // The looped Azul presentation is full-screen. During the
                    // authored exit its main panel can key through to bars
                    // before the next backdrop starts. Bridge at most fifteen
                    // slots, continuing to render and mix on every seam field.
                    const bool azul=azul_loop && layers.find("5:i2_Back")!=std::string::npos &&
                                    layers.find("8:i2_SideBar_radar")!=std::string::npos;
                    bool empty_panel=false;
                    if(azul || (have_azul_picture && layers.find("5:")==std::string::npos)) {
                        unsigned clear=0;
                        for(unsigned y=1;y<=4;++y) for(unsigned x=3;x<=7;++x) {
                            const auto pixel=std::size_t(tsii->height()*y/5)*tsii->width()+tsii->width()*x/8;
                            clear+=slot[pixel*4+3]<32;
                        }
                        empty_panel=clear>=18;
                    }
                    if(have_azul_picture && (empty_panel || !azul) && seam_fields<15) {
                        if(!seam_fields) std::cerr<<"[videlicet] bridging Azul backdrop transition\n";
                        ++seam_fields;
                        ++held;
                        std::memcpy(slot,last_picture.data(),last_picture.size());
                    } else {
                        seam_fields=0;
                        // A new Azul presentation replaces the sidebar and radar even
                        // when the main window alone should change. Composite only
                        // the old frame furniture over the new intro, then dissolve
                        // to its refreshed values. Slot rows run top to bottom.
                        if(azul && !empty_panel) {
                            const auto pos=layers.find("8:i2_SideBar_radar");
                            const auto id=layers.substr(pos,layers.find('+',pos)-pos);
                            const auto back=layers.find("5:i2_Back");
                            const auto backdrop=layers.substr(back,layers.find('+',back)-back);
                            // Back can switch several slots before the new radar.
                            // Capture once, before either replacement starts.
                            if(have_azul_picture && !sidebar_fields &&
                               (id!=radar_instance || backdrop!=back_instance)) {
                                sidebar_picture=last_picture;
                                sidebar_fields=60;
                            }
                            radar_instance=id;
                            back_instance=backdrop;
                            const unsigned w=tsii->width(),h=tsii->height();
                            if(sidebar_fields) {
                                const unsigned weight=std::min(8u,sidebar_fields--);
                                for(unsigned y=0;y<h;++y) {
                                    const unsigned line=y*360/h;
                                    auto composite=[&](unsigned left,unsigned right) {
                                        const auto off=(std::size_t(y)*w+w*left/640)*4;
                                        const auto count=(w*right/640-w*left/640)*4;
                                        if(weight==8) std::memcpy(slot+off,sidebar_picture.data()+off,count);
                                        else for(unsigned j=0;j<count;++j)
                                            slot[off+j]=(sidebar_picture[off+j]*weight+slot[off+j]*(8-weight)+4)/8;
                                    };
                                    composite(0,line<240 ? 133 : std::min(173u,141u+line-240));
                                    if(line>=276 && line<335) composite(543,613);
                                }
                            }
                        } else if(!azul && layers.find("5:i2_Back")==std::string::npos) {
                            sidebar_fields=0;
                            radar_instance.clear();
                        }
                        have_azul_picture=azul && !empty_panel;
                        std::memcpy(last_picture.data(),slot,last_picture.size());
                    }
                    last_layers=layers;
                    consecutive_holds=0;
                }
                const auto work=std::chrono::steady_clock::now()-tsii_t1;
                debt_ms=std::clamp(debt_ms+std::chrono::duration<double,std::milli>(work).count()-budget_ms,
                                   0.0,2*budget_ms);
            }
            const auto tsii_t3=std::chrono::steady_clock::now();
            tsii->output_field(engine.input_level());
            const auto tsii_t4=std::chrono::steady_clock::now();
            if(tsii_timing) {
                const auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
                const double render_sample=ms(tsii_t2,tsii_t3);
                tsii_render_samples.push_back(render_sample);
                tsii_wait_ms+=ms(tsii_t0,tsii_t1);tsii_field_ms+=ms(tsii_t1,tsii_t2);
                tsii_render_ms+=render_sample;tsii_output_ms+=ms(tsii_t3,tsii_t4);
                if(++tsii_prof_frames%300==0) {
                    const double n=double(tsii_prof_frames);
                    char text[256];
                    std::snprintf(text,sizeof text,
                        "[videlicet] tsii profile: %llu frames, avg total=%.3fms wait=%.3f field=%.3f render=%.3f output=%.3fms\n",
                        static_cast<unsigned long long>(tsii_prof_frames),
                        (tsii_wait_ms+tsii_field_ms+tsii_render_ms+tsii_output_ms)/n,
                        tsii_wait_ms/n,tsii_field_ms/n,tsii_render_ms/n,tsii_output_ms/n);
                    std::cerr<<text;
                }
            }
            for(auto& line:engine.take_log()) std::cerr<<"[videlicet] "<<line<<"\n";
            if(++tsii_fields%300==0) {
                if(!last_picture.empty()) {
                    std::cerr<<"[videlicet] tsii pacing: held "<<held<<" of 300 pictures\n";
                    held=0;
                }
                const auto v=tsii->vitc();
                char text[96];std::snprintf(text,sizeof text,"[videlicet] tsii: %llu frames, VITC %02d:%02d:%02d;%02d\n",
                                            static_cast<unsigned long long>(tsii_fields),v.hour,v.minute,v.second,v.frame);
                std::cerr<<text;
            }
            continue;
        }
#endif
        if(std::chrono::steady_clock::now()<next_field) continue;
        next_field+=std::chrono::duration_cast<std::chrono::steady_clock::duration>(period);
        // A slow field (e.g. a scene load) delays the next one; no burst catch-up.
        if(std::chrono::steady_clock::now()-next_field>std::chrono::milliseconds(100)) next_field=std::chrono::steady_clock::now();
        const double late_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-(next_field-std::chrono::duration_cast<std::chrono::steady_clock::duration>(period))).count();
        const auto wall=std::chrono::system_clock::now();
        const auto accurate=static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(wall.time_since_epoch()).count());
        const auto field_start=std::chrono::steady_clock::now();
        if(!first_field_time) first_field_time=field_start;
        engine.field(options.drop_frame_vitc?vitc_timecode(wall,options.local_timecode):wall_timecode(wall,options.local_timecode),accurate);
        if(window) {
            field_times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-field_start).count());
            if(trace_renders && field_times.back()>2.0) std::cerr<<"[field] field="<<window_fields<<" ms="<<field_times.back()<<"\n";
        }
        for(auto& reply:engine.take_replies()) {
            if(options.verbose) std::cerr<<"> "<<reply.payload.substr(0,reply.payload.size()-1)<<"\n";
            if(auto found=connections.find(reply.connection);found!=connections.end())
                if(!send_all(found->second.socket,reply.payload)) std::cerr<<"unable to send answer\n";
        }
        for(auto& datagram:engine.take_datagrams())
            if(const auto* target=resolve(datagram.host,datagram.port))
                sendto(udp,datagram.payload.data(),static_cast<int>(datagram.payload.size()),0,
                       reinterpret_cast<const sockaddr*>(target),sizeof *target);
        for(auto& line:engine.take_log()) std::cerr<<"[videlicet] "<<line<<"\n";
        if(!probe.empty()) {
            const auto start=std::chrono::steady_clock::now();
            engine.read_program_slot(options.window_width,options.window_height,probe.data());
            const auto end=std::chrono::steady_clock::now();
            unsigned transparent=0;
            for(std::size_t i=3;i<probe.size();i+=4*127) transparent+=probe[i]==0;
            const auto ms=[](auto d){return std::chrono::duration<double,std::milli>(d).count();};
            std::cerr<<"[slot] t="<<ms(field_start-profile_start)<<" field="<<ms(start-field_start)
                     <<" read="<<ms(end-start)<<" transparent="<<transparent<<" scenes="<<engine.on_air_summary()<<"\n";
        }
        if(window) {
            if(!window->pump()) {std::cerr<<"program output window closed; rendering stopped\n";report();window.reset();continue;}
            // Render only when the estimated render time fits before the next
            // field boundary, so rendering never delays the field clock.
            const auto remaining=std::chrono::duration<double,std::milli>(next_field-std::chrono::steady_clock::now()).count();
            // Estimate from the last render; skipped fields add no samples, so
            // probe again after a few, so a one-off slow frame (a scene load's
            // first frame) cannot suppress output for long.
            const bool fits=render_every_field?(!render_count || remaining>0.5*field_ms):(!render_count || last_render_ms<remaining);
            const bool forced=!fits && skipped_since_render>=4;
            if(fits || forced) {
                const auto start=std::chrono::steady_clock::now();
                const auto cpu_start=thread_cpu_ms();
                if(!gdi_fallback && !engine.present(window->handle(),options.window_width,options.window_height)) {
                    gdi_fallback=true;
                    std::cerr<<"[videlicet] program output: window refused the render context; using CPU readback + GDI\n";
                }
                if(gdi_fallback) window->present(engine.snapshot(options.window_width,options.window_height));
                const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
                render_cpu_ms+=thread_cpu_ms()-cpu_start;++render_cpu_samples;
                if(ms>field_ms) {++overrun_renders;overrun_fields+=static_cast<std::uint64_t>(ms/field_ms);}
                if(trace_renders) std::cerr<<"[render] field="<<window_fields<<" ms="<<ms<<'\n';
                render_ms=render_count?render_ms*0.9+ms*0.1:ms;
                last_render_ms=ms;
                window_renders.push_back(ms);
                ++render_count;skipped_since_render=0;
                if(forced) ++late_renders;
                for(auto& line:engine.take_log()) std::cerr<<"[videlicet] "<<line<<"\n";
            } else {
                ++dropped_fields;++skipped_since_render;
                if(std::getenv("TMP_SKIP_LOG")) std::cerr<<"[skip] remaining="<<remaining<<" last="<<last_render_ms<<"\n";
            }
            if(profile) {
                const bool did_render=fits||forced;
                const auto& phases=engine.last_frame_profile();
                char text[640];
                int n=std::snprintf(text,sizeof text,"[prof] f=%llu t=%.3f late=%.3f eng=%.4f r=%.4f",
                    static_cast<unsigned long long>(window_fields),
                    std::chrono::duration<double,std::milli>(field_start-profile_start).count(),late_ms,field_times.back(),
                    did_render?last_render_ms:-1.0);
                if(did_render) n+=std::snprintf(text+n,sizeof text-static_cast<std::size_t>(n)," sys=%.4f temo=%.4f rnd=%.4f pres=%.4f",
                    phases.system_ms,phases.temo_ms,phases.render_ms,phases.present_ms);
                n+=std::snprintf(text+n,sizeof text-static_cast<std::size_t>(n)," scenes=%s\n",engine.on_air_summary().c_str());
                std::cerr.write(text,std::min<int>(n,sizeof text-1));
            }
            if(++window_fields%150==0) report();
        }
    }
#ifdef VIDELICET_HAVE_TSII
    if(tsii_timing && tsii_prof_frames) {
        const double n=double(tsii_prof_frames);
        char text[256];
        std::snprintf(text,sizeof text,
            "[videlicet] tsii profile: %llu frames, avg total=%.3fms wait=%.3f field=%.3f render=%.3f output=%.3fms\n",
            static_cast<unsigned long long>(tsii_prof_frames),
            (tsii_wait_ms+tsii_field_ms+tsii_render_ms+tsii_output_ms)/n,
            tsii_wait_ms/n,tsii_field_ms/n,tsii_render_ms/n,tsii_output_ms/n);
        std::cerr<<text;
        if(!tsii_render_samples.empty()) {
            std::vector<double> sorted=tsii_render_samples;
            std::sort(sorted.begin(),sorted.end());
            std::size_t over=0;
            for(const double value:sorted) if(value>1000.0/30.0) ++over;
            std::snprintf(text,sizeof text,
                "[videlicet] tsii render quantiles: p50=%.3f p95=%.3f p99=%.3f max=%.3f ms, over 33.37ms=%llu of %llu\n",
                sorted[sorted.size()/2],sorted[sorted.size()*95/100],sorted[sorted.size()*99/100],
                sorted.back(),static_cast<unsigned long long>(over),static_cast<unsigned long long>(sorted.size()));
            std::cerr<<text;
        }
    }
#endif
    if(window) report();
    for(auto& [id,connection]:connections) closesocket(connection.socket);
    closesocket(udp);closesocket(listener);
    return 0;
}

} // namespace videlicet::viz

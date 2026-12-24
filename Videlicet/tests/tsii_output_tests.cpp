// TsiiOutput against an emulated I2jPipeline (docs/TSII_OUTPUT.md): the pipeline role of the TwcVizGst shared memory is
// played in-process with libtsii-jr's own TwcShm code, over privately named objects (set_tsii_object_suffix), so no real
// pipeline on this machine is touched.
#include <winsock2.h>
#include <ws2tcpip.h>

#include "videlicet/tsii_output.hpp"
#include "videlicet/render.hpp"
#include "videlicet/scene_edit.hpp"
#include "videlicet/scene_save.hpp"
#include "videlicet/viz_engine.hpp"

#include "twcshm/twcvizgst.h"
#include "twcshm/twcvitc.h"

#include <GL/gl.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace videlicet;

namespace {
void require(bool ok,const std::string& what) {if(!ok) throw std::runtime_error(what);}

constexpr int W=64,H=36,VidOffset=512,AudSamplesMax=1602,AudChans=6;
constexpr int VidBytes=W*H*4,AudOffset=VidOffset+VidBytes,FrameSize=AudOffset+AudSamplesMax*4*AudChans;
constexpr long long OneFrameNs=33366666;

struct Received {TwcVizGstFrameHeader header;std::vector<std::uint8_t> video,audio;};

// The pipeline side: TwcVizGstClient_PipelineInit, one output-timeline step (timestamp[0]) per consumed frame, as the
// pipeline's output clock; freed slots get their audio scribbled so a producer that leaves audio alone is caught.
struct EmulatedPipeline {
    _TwcVizGstClient client{};
    std::atomic<bool> stop{false};
    std::vector<Received> frames;
    std::thread thread;
    unsigned sn=0;
    int pace_ms=0;  // the output clock's frame time (0: as fast as the renderer delivers)
    void publish() {
        auto* shm=client.shm;
        TwcShmMutex_Lock(&client.shmMutex,-1);
        shm->timestamp[0].pts+=OneFrameNs;
        sn=(sn+1)%TWC_VITC_FRAMES_PER_DAY_DF;
        shm->timestamp[0].vitcSn=int(sn);
        shm->timestamp[0].vitc=int(serialTcToVitc(sn,1));
        TwcShmMutex_Unlock(&client.shmMutex);
    }
    void start(unsigned first_sn) {
        require(TwcVizGstClient_PipelineInit(&client,10,FrameSize,W,H,VidOffset,AudOffset,AudChans)==0,"pipeline init");
        sn=first_sn;
        client.shm->timestamp[0].pts=1000*OneFrameNs;
        client.shm->timestamp[0].vitcSn=int(sn);client.shm->timestamp[0].vitc=int(serialTcToVitc(sn,1));
        thread=std::thread([this] {
            Sleep(50);publish();  // the first output frame after the renderer attached (BlenderImpl::getFrame waits for it)
            while(!stop) {
                TwcShmMutex_Lock(&client.shmMutex,-1);
                unsigned char* slot=TwcShmQueue_Get(&client.frameQCcb);
                TwcShmMutex_Unlock(&client.shmMutex);
                if(!slot) {Sleep(1);continue;}
                Received r;
                std::memcpy(&r.header,slot,sizeof r.header);
                r.video.assign(slot+VidOffset,slot+VidOffset+VidBytes);
                r.audio.assign(slot+AudOffset,slot+AudOffset+std::size_t(r.header.audSamples)*4*AudChans);
                frames.push_back(std::move(r));
                std::memset(slot+AudOffset,0xAA,std::size_t(AudSamplesMax)*4*AudChans);
                TwcShmMutex_Lock(&client.shmMutex,-1);
                TwcShmQueue_Free(&client.frameQCcb);
                TwcShmMutex_Unlock(&client.shmMutex);
                if(pace_ms) Sleep(DWORD(pace_ms));
                publish();
            }
        });
    }
    ~EmulatedPipeline() {stop=true;if(thread.joinable()) thread.join();}
};

void test_read_gl_order() {
    // glReadPixels order: the top half of the picture (GL y >= H/2) is the second half of the rows, as VideoOutStar reads
    // it into the slot; read() gives the same frame top-down.
    render::ProgramOutput output(W,H,1);
    output.clear({0,0,0,0},0);
    glEnable(GL_SCISSOR_TEST);glScissor(0,H/2,W,H-H/2);
    glClearColor(0,1,0,0.5f);glClear(GL_COLOR_BUFFER_BIT);
    std::vector<std::uint8_t> gl(VidBytes);
    output.read_gl_order(gl.data());
    const auto green_at=[&](const std::uint8_t* rows,int row) {const auto* p=rows+std::size_t(row)*W*4;return p[0]==0 && p[1]==255 && p[2]==0;};
    require(green_at(gl.data(),H-1) && !green_at(gl.data(),0),"read_gl_order: rows bottom-up");
    require(gl[std::size_t(H-1)*W*4+3]>=127 && gl[std::size_t(H-1)*W*4+3]<=128,"read_gl_order: alpha (key) kept");
    const auto image=output.read(true);
    require(green_at(image.rgba.data(),0) && !green_at(image.rgba.data(),H-1),"read: rows top-down");
    // The slot as stock leaves it (integration runs vf1-viz / stockref-viz): top-down, alpha kept
    std::vector<std::uint8_t> slot(VidBytes);
    output.read_slot_order(slot.data());
    require(green_at(slot.data(),0) && !green_at(slot.data(),H-1),"read_slot_order: rows top-down");
    require(slot[3]>=127 && slot[3]<=128,"read_slot_order: alpha (key) kept");
}

void test_producer() {
    viz::set_tsii_object_suffix("-videlicet-test-"+std::to_string(GetCurrentProcessId()));
    EmulatedPipeline pipeline;
    // the output timeline starts at 00:00:59;20, so the renderer crosses the dropped minute 00:00:59;29 -> 00:01:00;02
    pipeline.start(vitcToSerialTc((59u<<8)|20u,1));
    viz::TsiiOutput output;
    require(output.width()==W && output.height()==H,"frame size from BoardInfo (the pipeline's vidWidth / vidHeight)");
    std::vector<std::uint32_t> counters;std::vector<viz::TsiiOutput::Vitc> vitcs;
    for(int field=0;field<24;++field) {
        counters.push_back(output.wait_for_next_field());
        vitcs.push_back(output.vitc());
        auto* video=output.video();
        require(video!=nullptr,"slot video between getFrame and putFrame");
        for(int row=0;row<H;++row) std::memset(video+std::size_t(row)*W*4,(field*7+row)&0xff,std::size_t(W)*4);
        if(field==5) {
            // Lane 0/1 big-endian int32 L/R, other lanes zero.
            std::vector<float> stereo(1602*2);
            for(std::size_t i=0;i<1602;++i) {stereo[i*2]=0.5f;stereo[i*2+1]=-0.25f;}
            output.queue_audio(stereo.data(),1602);
            output.output_field(0.0f); // I2AudioControl level 0 = gfx only
        } else if(field==6) output.output_field(20.0f); // level 20 -> 204
        else output.output_field();
    }
    for(int wait=0;wait<200 && pipeline.frames.size()<24;++wait) Sleep(10);
    pipeline.stop=true;pipeline.thread.join();
    require(pipeline.frames.size()==24,"24 frames reached the pipeline: "+std::to_string(pipeline.frames.size()));
    bool crossed=false;
    const unsigned cadence[5]={1602,1601,1602,1602,1601};
    for(std::size_t i=0;i<24;++i) {
        const auto& v=vitcs[i];
        require(counters[i]==std::uint32_t(v.frame+30*(v.second+60*(v.minute+60*v.hour))),"counter = 725B10's naive count of the slot VITC");
        const auto& r=pipeline.frames[i];
        require(r.header.timeStamp.vitc==int((unsigned(v.hour)<<24)|(unsigned(v.minute)<<16)|(unsigned(v.second)<<8)|unsigned(v.frame)),
                "slot VITC is the one the renderer counted");
        require(r.header.audFmt==TwcVizGstAudFmt_66,"6-channel pipeline: audio format 66");
        require(unsigned(r.header.audSamples)==cadence[i%5],"1602/1601 cadence");
        const unsigned expected_level=i==5?255:i==6?204:0;
        for(int c=0;c<8;++c) require(r.header.audLevel[c]==(c<6?expected_level:0),
            "channel levels (1 - I2AudioControl level/100) * 255");
        if(i==5) {
            require(r.audio.size()==std::size_t(r.header.audSamples)*24,"queued audio record size");
            const auto be32=[&](std::size_t at) {
                return int(std::int32_t((std::uint32_t(r.audio[at])<<24)|(std::uint32_t(r.audio[at+1])<<16)|
                    (std::uint32_t(r.audio[at+2])<<8)|std::uint32_t(r.audio[at+3])));
            };
            for(std::size_t sample=0;sample<std::size_t(r.header.audSamples);++sample) {
                const auto at=sample*24;
                require(std::abs(be32(at)-int(0.5f*2147483647.0f))<=1,"audio lane 0 L big-endian");
                require(std::abs(be32(at+4)-int(-0.25f*2147483647.0f))<=1,"audio lane 1 R big-endian");
                for(unsigned lane=2;lane<6;++lane) require(be32(at+lane*4)==0,"audio lane reserved zero");
            }
        } else for(const auto b:r.audio) require(b==0,"silent audio without queued mix");
        for(int row=0;row<H;++row) require(r.video[std::size_t(row)*W*4]==std::uint8_t((int(i)*7+row)&0xff),"video rows as written");
        if(i>0) {
            const auto step=counters[i]-counters[i-1];
            require(step==1 || step==3,"counter steps 1, or 3 across a dropped minute");
            if(step==3) {
                crossed=true;
                require(vitcs[i-1].minute==0 && vitcs[i-1].second==59 && vitcs[i-1].frame==29 && vitcs[i].minute==1 && vitcs[i].frame==2,
                        "the 3-step is 00:00:59;29 -> 00:01:00;02");
            }
        }
    }
    require(crossed,"the run crossed the dropped minute");
    require(pipeline.client.shm->totVizFrames==24,"totVizFrames counts putFrame");
}

// serve --tsii end to end: a command that arrives while the server waits for the next field (Blender::getFrame) is that field's,
// as viz.exe's socket thread queues it for Check_Command. Stock (integration run stockref-viz): STAGE START, then GET_TIMELINE sent as
// soon as the answer came, answers 0.000000.
void test_command_in_awaited_field() {
    namespace fs=std::filesystem;
    const auto root=fs::path(VIDELICET_TEST_WORK)/("tsii_serve-"+std::to_string(GetCurrentProcessId()));
    fs::remove_all(root);
    fs::create_directories(root/"data"/"scene");
    fs::create_directories(root/"cfg");
    {
        auto ed=scene_edit::SceneEditor::new_scene(scene_edit::SceneConfig{},"Move");
        for(const char* line:{"SCENE*Move*TREE ADD","SCENE*Move*TREE*1 ADD RIGHT","SCENE*Move*TREE*1/1*ANIMATION CREATE",
                              "SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 0","SCENE*Move*TREE*1/1*ANIMATION*TRANSFORMATION*POSITION*POSITION ADD 20"})
            ed.execute(line);
        scene_save::save_scene_file(root/"data"/"scene"/"Move.peak",ed.document(),scene_edit::scene_file_header(1,0));
    }
    viz::set_tsii_object_suffix("-videlicet-serve-"+std::to_string(GetCurrentProcessId()));
    EmulatedPipeline pipeline;
    pipeline.pace_ms=30;
    pipeline.start(vitcToSerialTc((10u<<8)|0u,1));
    viz::EngineOptions o;
    o.pool=root/"data";o.config_directory=root/"cfg";o.field_rate=30000.0/1001.0;
    o.retrace_from_timecode=true;
    viz::ServerOptions so;
    so.port=6189;so.bind_localhost=true;so.feedback_port=0;so.tsii=true;
    int server_result=-1;
    std::thread server([&] {try {server_result=viz::run_server(o,so);} catch(const std::exception& e) {std::cerr<<"server: "<<e.what()<<"\n";}});
    WSADATA wsa;WSAStartup(MAKEWORD(2,2),&wsa);
    SOCKET s=INVALID_SOCKET;
    for(int attempt=0;attempt<200 && s==INVALID_SOCKET;++attempt) {
        s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(6189);inet_pton(AF_INET,"127.0.0.1",&a.sin_addr);
        if(connect(s,reinterpret_cast<sockaddr*>(&a),sizeof a)!=0) {closesocket(s);s=INVALID_SOCKET;Sleep(25);}
    }
    require(s!=INVALID_SOCKET,"connect to serve --tsii");
    const auto ask=[&](const std::string& command) {
        const std::string text=command+std::string(1,'\0');
        send(s,text.data(),int(text.size()),0);
        std::string reply;char c;
        while(recv(s,&c,1,0)==1 && c!='\0') reply+=c;
        return reply;
    };
    std::string results;
    require(ask("1 MAIN SWITCH_EXTERNAL")=="1 ","control mode");
    require(ask("2 SCENE*Move LOAD")=="2 1","LOAD");
    (void)ask("3 RENDERER SET_OBJECT SCENE*Move");
    (void)ask("4 SCENE*Move*STAGE START");
    const auto first=ask("5 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE");
    Sleep(200);
    const auto later=ask("7 SCENE*Move*STAGE*DIRECTOR*Default GET_TIMELINE");
    send(s,"6 MAIN EXIT",12,0);
    closesocket(s);
    server.join();
    WSACleanup();
    pipeline.stop=true;pipeline.thread.join();
    fs::remove_all(root);
    require(later!="7 0.000000","the director runs: "+later);
    // Start_animation 0043A490 keeps the retrace counter even (old_retrace_counter - 1 when odd; not with a Quadro FX4000 SDI), and on the TSii the counter is the
    // naive VITC frame count: a GET_TIMELINE in the field after START answers 0 or one frame, by the parity of the VITC at START. One frame is 1/29.97 s
    // at the configured rate (stock: every GET_TIMELINE a whole 1/29.97 s frame); stockref-viz's 0.000000 is the even case.
    require(first=="5 0.000000" || first=="5 0.033367","GET_TIMELINE right after STAGE START: 0 or one frame: "+first);
}

// Azul theme through the RenderController playlist path against a real-time
// emulated I2jPipeline: the 1920x1080/8x program frame must stay within the
// 29.97 Hz field budget, and accepted frames must carry graphics in every
// interval (a slow render is dropped by TwcGfxSrc and replaced by transparent
// blank frames).
constexpr int AzulW=1920,AzulH=1080,AzulAudSamplesMax=1602,AzulAudChans=6;
constexpr long long AzulOneFrameNs=33366666;
int azulVitcSnDiff(int l,int r) {int d=l-r; if(d>1294704)return d-2589408; if(d<-1294704)return d+2589408; return d;}
struct AzulPipeline {
    static constexpr int VidBytes=AzulW*AzulH*4;
    static constexpr int AudOffset=VidOffset+VidBytes;
    static constexpr int FrameSize=AudOffset+AzulAudSamplesMax*4*AzulAudChans;
    _TwcVizGstClient client{};
    std::atomic<bool> stop{false};
    std::thread thread;
    unsigned sn=0;
    std::atomic<unsigned long long> real{0},blank{0},dropped{0},graphics{0};
    static bool has_graphics(const unsigned char* slot) {
        const auto* pixels=slot+VidOffset;
        for(unsigned i=0;i<2048;++i) {
            const std::size_t pixel=std::size_t(i)*(std::size_t(AzulW)*AzulH)/2048;
            const auto* p=pixels+pixel*4;
            if(p[0]||p[1]||p[2]||p[3]) return true;
        }
        return false;
    }
    void start(unsigned first_sn) {
        require(TwcVizGstClient_PipelineInit(&client,10,FrameSize,AzulW,AzulH,VidOffset,AudOffset,AzulAudChans)==0,"azul pipeline init");
        sn=first_sn;
        client.shm->timestamp[0].pts=1000*AzulOneFrameNs;
        client.shm->timestamp[0].vitcSn=int(sn);client.shm->timestamp[0].vitc=int(serialTcToVitc(sn,1));
        thread=std::thread([this] {
            Sleep(50);
            auto step_system=[this] {
                TwcShmMutex_Lock(&client.shmMutex,-1);
                auto* shm=client.shm;
                shm->timestamp[0].pts+=AzulOneFrameNs;
                sn=(sn+1)%TWC_VITC_FRAMES_PER_DAY_DF;
                shm->timestamp[0].vitcSn=int(sn);shm->timestamp[0].vitc=int(serialTcToVitc(sn,1));
                TwcShmMutex_Unlock(&client.shmMutex);
            };
            step_system();
            auto next=std::chrono::steady_clock::now();
            unsigned long long last_emitted=0;
            while(!stop.load()) {
                next+=std::chrono::microseconds(33367);
                std::this_thread::sleep_until(next);
                step_system();
                bool accepted=false;
                for(;;) {
                    TwcShmMutex_Lock(&client.shmMutex,-1);
                    unsigned char* slot=TwcShmQueue_Get(&client.frameQCcb);
                    TwcShmMutex_Unlock(&client.shmMutex);
                    if(!slot) break;
                    const auto* hdr=reinterpret_cast<const TwcVizGstFrameHeader*>(slot);
                    if(hdr->timeStamp.pts>=last_emitted) {
                        accepted=true;last_emitted=hdr->timeStamp.pts;++real;
                        if(has_graphics(slot)) ++graphics;
                    } else ++dropped;
                    TwcShmMutex_Lock(&client.shmMutex,-1);
                    TwcShmQueue_Free(&client.frameQCcb);
                    TwcShmMutex_Unlock(&client.shmMutex);
                }
                if(!accepted) {
                    TwcShmMutex_Lock(&client.shmMutex,-1);
                    auto* shm=client.shm;
                    if(azulVitcSnDiff(shm->timestamp[1].vitcSn,shm->timestamp[0].vitcSn)<0) {
                        int vitcSn=shm->timestamp[1].vitcSn+1;
                        if(vitcSn>=TWC_VITC_FRAMES_PER_DAY_DF) vitcSn-=TWC_VITC_FRAMES_PER_DAY_DF;
                        shm->timestamp[1].vitcSn=vitcSn;shm->timestamp[1].vitc=int(serialTcToVitc(vitcSn,1));
                        shm->timestamp[1].pts+=AzulOneFrameNs;
                    }
                    if(shm->timestamp[1].pts>last_emitted) last_emitted=shm->timestamp[1].pts;
                    ++blank;
                    TwcShmMutex_Unlock(&client.shmMutex);
                }
            }
        });
    }
    ~AzulPipeline(){stop=true;if(thread.joinable())thread.join();}
};

void test_azul_playlist_through_rendercontroller_path() {
    namespace fs=std::filesystem;
    const auto cfg=fs::path("I:/Program Files (x86)/vizrt/viz");
    const auto pool=cfg/"data";
    const std::string main_scenes[]={"NowWeatherAnimation","RegionalDoppler","RadSat","36hrAnimatedForecast3","7DayForecastHigh"};
    if(!fs::exists(pool/"scene"/"domestic"/"Azul"/"Back"/"Back.peak") ||
       !fs::exists(pool/"scene"/"domestic"/"Azul"/"Main"/"NowWeatherAnimation.peak")) {
        std::cout<<"Azul playlist test skipped: i2xD pool not mounted\n";
        return;
    }
    viz::set_tsii_object_suffix("-videlicet-azul-test-"+std::to_string(GetCurrentProcessId()));
    AzulPipeline pipeline;
    pipeline.start(vitcToSerialTc((10u<<8)|0u,1));
    viz::EngineOptions engine;
    engine.pool=pool;engine.config_directory=cfg;engine.field_rate=30000.0/1001.0;engine.retrace_from_timecode=true;
    render::VideoConfiguration video;video.width=AzulW;video.height=AzulH;video.aspect=double(AzulW)/AzulH;
    video.default_key_mode=0;video.preshaped_key=true;video.samples=8;
    engine.video=video;
    viz::ServerOptions server_options;
    server_options.port=6198;server_options.bind_localhost=true;server_options.feedback_port=0;server_options.tsii=true;
    int server_result=-1;
    std::thread server([&] {try {server_result=viz::run_server(engine,server_options);} catch(const std::exception& e) {std::cerr<<"azul server: "<<e.what()<<"\n";}});
    struct ServerJoin {
        std::thread& thread;
        ~ServerJoin() {viz::request_server_stop();if(thread.joinable()) thread.join();}
    } server_join{server};
    WSADATA wsa;WSAStartup(MAKEWORD(2,2),&wsa);
    SOCKET sock=INVALID_SOCKET;
    for(int attempt=0;attempt<600 && sock==INVALID_SOCKET;++attempt) {
        sock=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(6198);inet_pton(AF_INET,"127.0.0.1",&address.sin_addr);
        if(connect(sock,reinterpret_cast<sockaddr*>(&address),sizeof address)!=0) {closesocket(sock);sock=INVALID_SOCKET;Sleep(25);}
    }
    require(sock!=INVALID_SOCKET,"connect to serve --tsii on the Azul playlist");
    unsigned command_id=0;
    const auto ask=[&](const std::string& command) {
        const std::string text=std::to_string(++command_id)+" "+command+std::string(1,'\0');
        send(sock,text.data(),int(text.size()),0);
        std::string reply;char ch;
        while(recv(sock,&ch,1,0)==1 && ch!='\0') reply+=ch;
        return reply;
    };
    require(ask("MAIN SWITCH_EXTERNAL")=="1 ","azul control mode");
    (void)ask("MAIN CLEANUP");(void)ask("MAIN ON_AIR ON");
    const std::string base="SCENE*domestic/Azul/";
    const std::string back=base+"Back/Back",sidebar_top=base+"SideBar_top/SideBar_top_rotate",
        sidebar_radar=base+"SideBar_radar/SideBar_radar",null_product=base+"AdCrawl/NullProduct";
    std::vector<std::string> main_locations;
    for(const auto& name:main_scenes) main_locations.push_back(base+"Main/"+name);
    const std::vector<std::string> all_locations={back,sidebar_top,sidebar_radar,null_product,
        main_locations[0],main_locations[1],main_locations[2],main_locations[3],main_locations[4]};
    for(const auto& location:all_locations) (void)ask("BACKGROUND LOAD "+location);
    for(int poll=0;poll<1200;++poll) {
        const auto answer=ask("BACKGROUND IS_LOADING");
        if(answer.size()>=2 && answer.substr(answer.size()-2)=="NO") break;
        Sleep(50);
    }
    const auto play=[&](const std::string& layer,const std::string& location) {
        (void)ask(location+"*STAGE SHOW 0.0");
        (void)ask("REND*"+layer+" SET_OBJECT_ONCE "+location);
        (void)ask(location+"*STAGE START");
    };
    // Window ids map to render layers 5..9 (VizWindow.GetVizLayer: window+1).
    play("5",back);
    play("6",main_locations[0]);
    play("7",sidebar_top);
    play("8",sidebar_radar);
    play("9",null_product);
    // Let the first scene compiles/loads finish before timing the intervals;
    // the regression is sustained slow rendering, not a cold start hitch.
    for(int wait=0;wait<300 && pipeline.graphics.load()==0;++wait) Sleep(50);
    require(pipeline.graphics.load()>0,"Azul playlist never produced a graphics frame");
    Sleep(100);
    unsigned long long minimum_graphics=0,maximum_blank=0;
    for(int interval=0;interval<5;++interval) {
        const auto before=pipeline.graphics.load();
        const auto real_before=pipeline.real.load();
        const auto blank_before=pipeline.blank.load();
        if(interval>0) {
            const auto& next=main_locations[interval];
            (void)ask(next+"*STAGE SHOW 0.0");
            (void)ask("REND*6 SET_OBJECT_ONCE "+next);
            (void)ask(next+"*STAGE START");
        }
        Sleep(700);
        const auto graphics=pipeline.graphics.load()-before;
        const auto real=pipeline.real.load()-real_before;
        const auto blank=pipeline.blank.load()-blank_before;
        std::cout<<"Azul interval "<<interval<<": graphics="<<graphics<<" real="<<real<<" blank="<<blank<<"\n";
        require(graphics>=4,"Azul graphics missing in playlist interval "+std::to_string(interval)+": "+std::to_string(graphics)+" of "+std::to_string(real));
        minimum_graphics=minimum_graphics?std::min(minimum_graphics,graphics):graphics;
        maximum_blank=std::max(maximum_blank,blank);
    }
    std::cout<<"Azul playlist through RC path: min graphics/0.7s="<<minimum_graphics<<" max blank/0.7s="<<maximum_blank<<"\n";
    closesocket(sock);
    viz::request_server_stop();
    server.join();
    WSACleanup();
    require(server_result==0,"azul serve returned "+std::to_string(server_result));
}
}

int main(int argc,char** argv) {
    try {
        // libtsii-jr's Blender starts once per process: the serve checks run in a process of their own (ctest tsii_serve_unit).
        if(argc>1 && std::string(argv[1])=="serve") test_command_in_awaited_field();
        else if(argc>1 && std::string(argv[1])=="azul") test_azul_playlist_through_rendercontroller_path();
        else {
            test_read_gl_order();
            test_producer();
        }
    } catch(const std::exception& error) {
        std::cerr<<"tsii output test failed: "<<error.what()<<'\n';
        return 1;
    }
    std::cout<<"tsii output tests passed\n";
    return 0;
}

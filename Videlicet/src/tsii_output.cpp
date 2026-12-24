#include "videlicet/tsii_output.hpp"

// The reconstructed libtsii public headers (G:\OS2\libtsii\include), linked statically with the -jr backend.
#include "board.h"
#include "blender.h"
#include "exception.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace videlicet::viz {

struct TsiiOutput::Impl {
    tsii::Board* board=nullptr;
    tsii::Blender* blender=nullptr;
    tsii::BoardInfo* info=nullptr;
    int width=1920,height=1080;  // VideoOutStar constructor 00725280 defaults
    unsigned char hour=0,minute=0,second=0,frame=0;
    bool in_field=false;
    std::vector<float> audio_pending; // interleaved L/R, queued by the field mixer
    std::size_t audio_read=0;
};

TsiiOutput::TsiiOutput():impl_(std::make_unique<Impl>()) {
    std::cerr<<"trying to communicate with tsii board....\n";
    try {
        impl_->board=tsii::Board::open(tsii::Control);
        std::cerr<<"tsii::Board::open(tsii::Control) - OK\n";
        if(!impl_->board) throw std::runtime_error("tsii::Board::open failed");
        impl_->blender=tsii::Board::getBlender(tsii::Control);
        impl_->info=tsii::Board::getBoardInfo();
        if(!impl_->blender) throw std::runtime_error("tsii::Board::getBlender failed");
        impl_->blender->start();
        std::cerr<<"Board->getBlender(tsii::Control) - OK\n";
        if(impl_->info) {
            impl_->info->getFrameDimensions(impl_->width,impl_->height);
            std::cerr<<"BoardInfo Width "<<impl_->width<<" Height "<<impl_->height<<"  HD "<<int(impl_->info->isHD())<<"\n";
        }
    } catch(tsii::Exception* error) {  // libtsii-jr throws tsii::Exception* (new)
        const std::string text=error->what();delete error;
        throw std::runtime_error("tsii: "+text);
    }
}
TsiiOutput::~TsiiOutput()=default;
unsigned TsiiOutput::width() const {return static_cast<unsigned>(impl_->width);}
unsigned TsiiOutput::height() const {return static_cast<unsigned>(impl_->height);}

std::uint32_t TsiiOutput::wait_for_next_field() {
    try {
        impl_->blender->getFrame();
        impl_->blender->getVITC(impl_->hour,impl_->minute,impl_->second,impl_->frame);
    } catch(tsii::Exception* error) {
        const std::string text=error->what();delete error;
        throw std::runtime_error("tsii: "+text);
    }
    impl_->in_field=true;
    // iFrameRate = 30 (constructor 00725280); naive about drop frame (docs/ENGINE_FIELD_RATE.md)
    return static_cast<std::uint32_t>(impl_->frame+30*(impl_->second+60*(impl_->minute+60*impl_->hour)));
}

std::uint8_t* TsiiOutput::video() {return impl_->in_field?impl_->blender->videoPtr():nullptr;}

TsiiOutput::Vitc TsiiOutput::vitc() const {return {impl_->hour,impl_->minute,impl_->second,impl_->frame};}

void TsiiOutput::queue_audio(const float* stereo,std::size_t frames) {
    if(!stereo || !frames) return;
    if(impl_->audio_read && impl_->audio_read>=impl_->audio_pending.size()) {
        impl_->audio_pending.clear();
        impl_->audio_read=0;
    }
    impl_->audio_pending.insert(impl_->audio_pending.end(),stereo,stereo+frames*2);
}

void TsiiOutput::output_field() {output_field(100.0f);}

void TsiiOutput::output_field(float input_level) {
    if(!impl_->in_field) return;
    try {
        // OutputFieldFromFramebufferPlain writes the slot's 6-channel 48 kHz
        // big-endian int32 records (24 B per sample; audChans 6, audFmt 66).
        // TwcVizGstAudFmt_66/TwcGfxDemux bswaps each lane; lanes 0/1 carry
        // stereo L/R, the other lanes and audit levels stay zero.
        const auto audio_bytes=impl_->blender->audioPtrSize();
        auto* audio=impl_->blender->audioPtr();
        std::memset(audio,0,audio_bytes);
        if(!impl_->audio_pending.empty()) {
            const std::size_t capacity=audio_bytes/24;
            const std::size_t available=(impl_->audio_pending.size()-impl_->audio_read)/2;
            const std::size_t frames=std::min(capacity,available);
            const auto clamp_sample=[](float value) {
                if(!std::isfinite(value)) return std::int32_t(0);
                value=std::clamp(value,-1.0f,1.0f);
                return static_cast<std::int32_t>(value*2147483647.0f);
            };
            const auto put_be=[](unsigned char* destination,std::int32_t value) {
                const auto word=static_cast<std::uint32_t>(value);
                destination[0]=static_cast<unsigned char>(word>>24);
                destination[1]=static_cast<unsigned char>(word>>16);
                destination[2]=static_cast<unsigned char>(word>>8);
                destination[3]=static_cast<unsigned char>(word);
            };
            for(std::size_t i=0;i<frames;++i) {
                const auto at=impl_->audio_read+i*2;
                auto* record=audio+i*24;
                put_be(record,clamp_sample(impl_->audio_pending[at]));
                put_be(record+4,clamp_sample(impl_->audio_pending[at+1]));
            }
            impl_->audio_read+=frames*2;
            if(impl_->audio_read>=impl_->audio_pending.size()) {
                impl_->audio_pending.clear();
                impl_->audio_read=0;
            } else if(impl_->audio_read>=4096) {
                impl_->audio_pending.erase(impl_->audio_pending.begin(),impl_->audio_pending.begin()+impl_->audio_read);
                impl_->audio_read=0;
            }
        }
        const float normalized=std::isfinite(input_level)?std::clamp(input_level/100.0f,0.0f,1.0f):1.0f;
        const unsigned char level=static_cast<unsigned char>(static_cast<int>(std::lround((1.0f-normalized)*255.0f)));
        impl_->blender->setAudioChannelVolume(level,level,level,level,level,level);
        impl_->blender->setSizerParams(0,0,static_cast<unsigned>(impl_->width),static_cast<unsigned>(impl_->height));
        impl_->blender->putFrame();
    } catch(tsii::Exception* error) {
        const std::string text=error->what();delete error;
        throw std::runtime_error("tsii: "+text);
    }
    impl_->in_field=false;
}

} // namespace videlicet::viz

// libtsii-jr's TwcShm C library, redirected by third_party/libtsii_compat/twcshm_session_fallback.h.
#include <windows.h>
namespace {
std::string object_suffix;
// The name a TwcShm object or pipe gets: unchanged unless a test set a suffix.
std::string private_name(const char* name) {
    std::string text=name?name:"";
    if(object_suffix.empty() || !name) return text;
    for(const char* stem:{"Global\\TwcShm","Local\\TwcShm","\\\\.\\pipe\\TwcLibTsii"})
        if(text.rfind(stem,0)==0) return text+object_suffix;
    return text;
}
}
void videlicet::viz::set_tsii_object_suffix(const std::string& suffix) {object_suffix=suffix;}
extern "C" HANDLE videlicet_twcshm_create_mutex(LPSECURITY_ATTRIBUTES security,BOOL owner,LPCSTR name) {
    return name?CreateMutexA(security,owner,private_name(name).c_str()):CreateMutexA(security,owner,nullptr);
}
extern "C" HANDLE videlicet_twcshm_create_event(LPSECURITY_ATTRIBUTES security,BOOL manual,BOOL initial,LPCSTR name) {
    return name?CreateEventA(security,manual,initial,private_name(name).c_str()):CreateEventA(security,manual,initial,nullptr);
}
extern "C" HANDLE videlicet_twcshm_create_named_pipe(LPCSTR name,DWORD open_mode,DWORD pipe_mode,DWORD instances,DWORD out_size,
                                                     DWORD in_size,DWORD timeout,LPSECURITY_ATTRIBUTES security) {
    return CreateNamedPipeA(private_name(name).c_str(),open_mode,pipe_mode,instances,out_size,in_size,timeout,security);
}
extern "C" HANDLE videlicet_twcshm_create_file(LPCSTR name,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES security,DWORD disposition,
                                               DWORD flags,HANDLE template_file) {
    return CreateFileA(private_name(name).c_str(),access,share,security,disposition,flags,template_file);
}
extern "C" HANDLE videlicet_twcshm_create_mapping(HANDLE file,LPSECURITY_ATTRIBUTES security,DWORD protect,DWORD size_high,
                                                  DWORD size_low,LPCSTR raw_name) {
    constexpr const char global_prefix[]="Global\\";
    const std::string named=private_name(raw_name);
    const char* name=raw_name?named.c_str():nullptr;
    if(!name || std::strncmp(name,global_prefix,sizeof global_prefix-1)!=0)
        return CreateFileMappingA(file,security,protect,size_high,size_low,name);
    const std::string local=std::string("Local\\")+(name+sizeof global_prefix-1);
    const DWORD access=FILE_MAP_ALL_ACCESS;
    if(HANDLE existing=OpenFileMappingA(access,FALSE,name)) return existing;
    if(HANDLE existing=OpenFileMappingA(access,FALSE,local.c_str())) {
        std::cerr<<"tsii: using the session-local section "<<local<<"\n";
        return existing;
    }
    if(HANDLE created=CreateFileMappingA(file,security,protect,size_high,size_low,name)) return created;
    if(GetLastError()!=ERROR_ACCESS_DENIED) return nullptr;
    std::cerr<<"tsii: no SeCreateGlobalPrivilege; creating the session-local section "<<local<<"\n";
    return CreateFileMappingA(file,security,protect,size_high,size_low,local.c_str());
}
extern "C" int videlicet_twcshm_message_box(HWND,LPCSTR text,LPCSTR caption,UINT) {
    std::cerr<<"tsii: "<<(caption?caption:"")<<": "<<(text?text:"")<<"\n";
    return IDOK;
}

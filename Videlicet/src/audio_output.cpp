#include "videlicet/audio_output.hpp"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace videlicet::audio {

struct WaveOut::Impl {
    HWAVEOUT device=nullptr;
    struct Slot {WAVEHDR header{};std::vector<std::int16_t> samples;bool used=false;};
    std::vector<Slot> slots;
    std::size_t dropped=0;
};

WaveOut::WaveOut(unsigned rate,std::size_t queue_depth):impl_(std::make_unique<Impl>()) {
    WAVEFORMATEX format{};
    format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=2;format.nSamplesPerSec=rate;
    format.wBitsPerSample=16;format.nBlockAlign=4;format.nAvgBytesPerSec=rate*4;
    if(waveOutOpen(&impl_->device,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR)
        throw std::runtime_error("waveOutOpen failed");
    impl_->slots.resize(std::max<std::size_t>(queue_depth,2));
}
WaveOut::~WaveOut() {
    if(!impl_->device) return;
    waveOutReset(impl_->device);
    for(auto& slot:impl_->slots)
        if(slot.used) waveOutUnprepareHeader(impl_->device,&slot.header,sizeof slot.header);
    waveOutClose(impl_->device);
}
bool WaveOut::submit(const float* interleaved,std::size_t frames) {
    for(auto& slot:impl_->slots) {
        if(slot.used) {
            if(!(slot.header.dwFlags&WHDR_DONE)) continue;
            waveOutUnprepareHeader(impl_->device,&slot.header,sizeof slot.header);
            slot.used=false;
        }
        slot.samples.resize(frames*2);
        for(std::size_t i=0;i<frames*2;++i)
            slot.samples[i]=static_cast<std::int16_t>(std::lround(std::clamp(double(interleaved[i]),-1.0,1.0)*32767.0));
        slot.header=WAVEHDR{};
        slot.header.lpData=reinterpret_cast<LPSTR>(slot.samples.data());
        slot.header.dwBufferLength=static_cast<DWORD>(slot.samples.size()*sizeof(std::int16_t));
        waveOutPrepareHeader(impl_->device,&slot.header,sizeof slot.header);
        waveOutWrite(impl_->device,&slot.header,sizeof slot.header);
        slot.used=true;
        return true;
    }
    ++impl_->dropped;
    return false;
}
std::size_t WaveOut::dropped() const {return impl_->dropped;}

} // namespace videlicet::audio

#pragma once
// The TSii output of the IntelliStar (VideoOutStar, viz.exe 00725280..00725DF0): the program frames go to I2jPipeline
// through libtsii's Blender, as on the i2xD / i2Jr, where libtsii-jr plays the board over the TwcVizGst shared memory.
// Videlicet links the reconstructed libtsii-jr backend (G:\OS2\libtsii) and drives it the way VideoOutStar does
// (docs/TSII_OUTPUT.md).
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace videlicet::viz {

class TsiiOutput {
public:
    // VideoOutStar::IsStarInstalled 00725340 + Initialize 00725520: tsii::Board::open(Control), getBlender(Control),
    // getBoardInfo, Blender::start, then the frame size from BoardInfo::getFrameDimensions. Blocks until the pipeline
    // has published its shared memory (TwcVizGstClient_InitFrameIo waits for ready[0]), as viz.exe does.
    TsiiOutput();
    ~TsiiOutput();
    TsiiOutput(const TsiiOutput&)=delete;
    TsiiOutput& operator=(const TsiiOutput&)=delete;
    unsigned width() const;
    unsigned height() const;
    // VideoOutStar::WaitForNextField 00725B10: Blender::getFrame (paces the renderer 0..30 frames ahead of the
    // pipeline's output), Blender::getVITC of the slot, and the retrace counter f + 30*(s + 60*(m + 60*h)).
    std::uint32_t wait_for_next_field();
    // The slot's video (width*height*4 bytes, filled bottom-up RGBA by the caller) between wait_for_next_field and
    // output_field.
    std::uint8_t* video();
    // The rest of VideoOutStar::OutputFieldFromFramebufferPlain 00725930 around the readback: channel levels
    // (1 - volume) * 255 = 0, setSizerParams(0, 0, width, height), Blender::putFrame. Mixed stereo program audio
    // queued with queue_audio() is written as 6-channel big-endian int32 records (L/R in lanes 0/1); without it
    // the slot audio is silent.
    void queue_audio(const float* stereo,std::size_t frames);
    void output_field();
    // input_level is Engine::input_level(): the ducker/I2AudioControl level 0..100
    // (100 = ducked/idle -> audLevel 0; 0 = full gfx -> audLevel 255).
    void output_field(float input_level);
    // The slot's VITC fields of the current field (hour, minute, second, frame).
    struct Vitc {int hour=0,minute=0,second=0,frame=0;};
    Vitc vitc() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Tests only: a suffix appended to every TwcShm object and pipe name (empty: the names libtsii-jr uses), so a test's
// emulated pipeline and producer never meet a real pipeline on this machine. Set before the first TsiiOutput.
void set_tsii_object_suffix(const std::string& suffix);

} // namespace videlicet::viz

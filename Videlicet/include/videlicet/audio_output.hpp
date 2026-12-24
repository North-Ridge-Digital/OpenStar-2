#pragma once
#include <cstddef>
#include <memory>

namespace videlicet::audio {

// Live 48 kHz stereo output through the default Windows waveOut device.
// The original drives the Star/Matrox board's embedded audio instead; this
// is the host-sound stand-in for `videlicet serve --audio`.
class WaveOut {
public:
    explicit WaveOut(unsigned rate=48000,std::size_t queue_depth=16);
    ~WaveOut();
    WaveOut(const WaveOut&)=delete;
    WaveOut& operator=(const WaveOut&)=delete;
    // Interleaved stereo floats; converted to 16-bit. Returns false when the
    // device queue is full (the block is dropped and counted).
    bool submit(const float* interleaved,std::size_t frames);
    std::size_t dropped() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace videlicet::audio

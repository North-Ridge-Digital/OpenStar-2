#pragma once
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

// CVPhotoshopFileReader of viz.exe (constructor 005D2500, ReadHeader 004F1100, ReadAll 004F1420, UnpackBits 004F0510, CVBinaryReader 0053EE50..0053F200):
// the layers of a Photoshop file and its combined image, as Imagepool::command 005D2580 IMPORT of a ".psd" name uses them.
namespace videlicet::runtime::psd {

// CVException: the reader's error texts ("invalid signature -- not a valid photoshop file", "Error in image data section.", "ferror")
struct Error : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// LayerRecord: the rectangle, the channel count, the bytes per pixel (a layer: its channel count; the combined image: the file's channel count, at most 4, at most 2
// for colour mode 1), the name and the pixels. The rows are stored bottom first (the reader fills them from the last row up), the channels interleaved.
struct Layer {
    int top = 0, left = 0, bottom = 0, right = 0;
    int channels = 0, bytes_per_pixel = 0;
    std::string name;
    std::vector<std::uint8_t> pixels;  // empty when the size is 0 (operator new of 0 bytes is not made)
    int width() const {return right - left;}
    int height() const {return bottom - top;}
};

// ReadAll: the layer records (a layer without a name is "Background" when it is the first, else "layer<n>"), the pixels of channels -1 (into the last byte of a
// pixel), 0, 1 and 2 of every layer (other channels, e.g. the user mask -2, are skipped), then the combined image (name empty), last. Throws Error as the original
// throws CVException.
std::vector<Layer> read_all(std::span<const std::uint8_t> file);

// UnpackBits 004F0510: PackBits of a row (a header byte above 0x7F other than 0x80 repeats the next byte 1 - (signed)header times, 0x80 is skipped, else
// header + 1 literal bytes follow; reading stops at the end of the input).
std::vector<std::uint8_t> unpack_bits(std::span<const std::uint8_t> compressed);

}  // namespace videlicet::runtime::psd

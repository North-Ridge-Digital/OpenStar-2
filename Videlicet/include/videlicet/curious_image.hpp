#pragma once
// Curious image files (.cti): a 64 byte CuriousFileHeader, the attribution strings and an embedded TIFF (viz.exe isCuriousImage 004E1830,
// import_curious_picture 004E1A30, import_curious_data_from_memory 004E1930).
#include "videlicet/picture_load_policy.hpp"
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>

namespace videlicet::runtime::curious {
struct Error : std::runtime_error {using std::runtime_error::runtime_error;};
// CuriousFileHeader::reset 004E10F0 copies curiousFileHeaderMagic (00878930) into m_chMagic[16]
inline constexpr char magic[]="curiousImageFile";
inline constexpr std::size_t header_size=64;
// isCuriousImage 004E1830's name test: the text from the last '.' is ".cti" or ".CTI"
bool curious_name(const std::string& name);
// isCuriousImageFromMemory 004E1300: the first 16 bytes are the magic and m_iHeaderSize (offset 20) + m_ImageFileSize (offset 24), 32 bit, is the file size.
// isCuriousImage reads the header only from a file of at least 64 bytes
bool curious_header(std::span<const std::uint8_t> bytes);
// convertToUtf8 005B72B0: a byte 0xC0..0xDF and the next byte become one byte ((next & 0x3F) + ((lead & 0x3F) << 6), cut to 8 bits); a lead byte at the end is
// dropped; the result ends at its first 0 byte (it is a C string)
std::string convert_to_utf8(std::span<const std::uint8_t> bytes);
struct File {
    std::span<const std::uint8_t> image;  // m_ImageFileSize bytes at m_iHeaderSize
    PictureAttribution attribution;
};
// The image span and the attributions (import_curious_data_from_memory 004E1930): m_iAttributionMain (offset 28); from offset 64 the main name, then
// m_iAttributionListSize (offset 32) entries, each a 32 bit length and that many bytes. A zero length is no string; an entry whose first byte is 0 is not added
// (PICTURE::AddAttributionMember 005B96B0). Throws Error for an image or a string outside the file and for a string longer than 255 bytes (the original copies
// 255 bytes into a 256 byte static buffer and converts the whole length from it: INFERRED undefined, not reconstructed)
File read(std::span<const std::uint8_t> bytes);
}

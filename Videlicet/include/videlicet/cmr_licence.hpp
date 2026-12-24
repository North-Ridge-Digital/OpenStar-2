#pragma once
// Licensed Curious MultiRes Image (.cmr) files, as CMRDLLWrapper.dll reads them (docs/CMR_FORMAT.md, "Licensed files").
// The owner's licence is read from an explicit directory (user decision 2026-12-18); nothing here ships a licence, key or signature.
//  - CMRCypher (vtable 100E25B8; ctor 1009F010, decrypt 1009EF50, encrypt 1009EFB0): a Twofish keystream over the counter block
//    {c, c+13, c+29, c+37}; each ciphertext byte is added to the counter c, which also steps once per block.
//  - Twofish (vtable 100E26A4; key setup 1009ECC0 / 1009EA90, encrypt 1009DB60): the DLL's own build of Gladman's Twofish, whose
//    MDS/byte arrangement differs from the published cipher; the 256-bit key is CuriousMD5(key + "Curious Maps") ||
//    CuriousMD5("Curious Software" + key), MD5 (1009AE40 / 1009B4E0 / 1009B580) started from {8479271C, A98BC1EA, 12457812, 31415926}.
//  - The header's 64-byte field at 0x8C (header version >= 3, sub_10002530) is CMRCypher-encrypted with a key string stored in
//    CMRDLLWrapper.dll; it names the licence feature (e.g. a Curious data product). The tile index is CMRCypher-encrypted with that
//    feature name and closes with a checksum (sub_10001220); the tiles themselves are plain.
//  - The licence feature is looked up in the FlexLM-style licence files (sub_100A1130): FEATURE "<name>" CURIOUS <version> "<expiry>"
//    START="<date>" HOSTID="VIZKEY=<id>" VENDOR_STRING="..." [NOTICE="..."] "<signature>". Checked: name, host id, start and expiry
//    dates, and the signature (CuriousMD5 of the record re-formatted with the DLL's format strings, Feature::signed_text).
#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace videlicet::cmr::licence {

std::array<std::uint8_t,16> curious_md5(std::string_view data);

class Twofish {
public:
    explicit Twofish(const std::array<std::uint8_t,32>& key);
    void encrypt(const std::uint32_t in[4],std::uint32_t out[4]) const;
private:
    std::uint32_t key_[40]{};
    std::uint32_t table_[4][256]{};
};

class Cypher {
public:
    explicit Cypher(std::string_view key);
    std::uint8_t decrypt(std::uint8_t cipher);  // 1009EF50: plain = cipher ^ keystream, counter += cipher
    std::uint8_t encrypt(std::uint8_t plain);   // 1009EFB0: cipher = plain ^ keystream, counter += cipher
private:
    std::uint8_t next();
    Twofish twofish_;
    std::array<std::uint8_t,16> stream_{};
    int position_=16;
    std::uint32_t counter_=0;
};

struct Feature {
    std::string name,version,expiry,start,hostid,vizkey,vendor,notice,signature;
    bool has_notice=false;
    std::filesystem::path file;
    bool permanent() const;
    std::string signed_text() const;
    bool signature_valid() const;
};
// Every FEATURE record of the *.lic files in a directory.
std::vector<Feature> read_features(const std::filesystem::path& directory);

struct Options {
    std::filesystem::path licences;             // the Viz Licenses directory (VIZCURIOUSMAPS.lic and the per-unit files)
    std::optional<std::string> vizkey;          // the VIZKEY to act as; default: the one host id of the permanent features
    std::filesystem::path cmr_dll;              // CMRDLLWrapper.dll holding the header key; default: <licences>/../CMRDLLWrapper.dll
};
struct Context {
    std::vector<Feature> features;
    std::string vizkey;
    std::string header_key;
};
// Reads the licences and the header key; throws with the reason when they cannot be used.
Context load(const Options& options);
// Process-wide configuration used by cmr::File for licensed files (no implicit default: unconfigured = licensed files refused).
void configure(const Options& options);
const Context* configured();

// The feature named by a licensed header (bytes 0x00..0xCB).
std::string header_feature(const std::array<std::uint8_t,0xCC>& header,const std::string& header_key);
// sub_100A1130's checks reconstructed here: a feature of that name for the VIZKEY, started and not expired on `today` (YYYYMMDD).
const Feature* find_licence(const Context& context,const std::string& feature,int today);
int today();

}  // namespace videlicet::cmr::licence

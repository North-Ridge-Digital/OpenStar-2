#include "videlicet/peak.hpp"
#include "videlicet/peak_writer.hpp"

#include <cstdint>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <zlib.h>

namespace {

using Bytes = std::vector<std::uint8_t>;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void expect_rejection(const std::function<void()>& action, const char* message) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error(message);
}

void le16(Bytes& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> 8));
}

void le32(Bytes& out, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8) {
        out.push_back(static_cast<std::uint8_t>(value >> shift));
    }
}

void be32(Bytes& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        out.push_back(static_cast<std::uint8_t>(value >> shift));
    }
}

Bytes header() {
    Bytes out;
    le16(out, 7);
    le16(out, 1998);
    const std::string kind = "Peak_Scene";
    out.insert(out.end(), kind.begin(), kind.end());
    out.resize(22);
    out.push_back('0');
    out.resize(28);
    le32(out, 102400);
    le32(out, 0x00120101);
    return out;
}

void add_chunk(Bytes& file, const Bytes& data, bool raw) {
    Bytes encoded;
    if (raw) {
        encoded = data;
    } else {
        encoded.resize(compressBound(data.size()));
        uLongf size = encoded.size();
        require(compress(encoded.data(), &size, data.data(), data.size()) == Z_OK,
                "test compression failed");
        encoded.resize(size);
    }
    le32(file, static_cast<std::uint32_t>(encoded.size()));
    be32(file, raw ? 0xffffffffU : static_cast<std::uint32_t>(encoded.size()));
    file.insert(file.end(), encoded.begin(), encoded.end());
}

void test_container() {
    videlicet::peak::Header h{7,"Peak_Scene","2.8",102400,0x601};
    for(unsigned compression:{0u,1u,6u,9u}) for(std::size_t count:{0u,17u,102399u,102400u,102401u,204800u}) {
        h.flags=1|(compression<<8);Bytes payload(count,0xfe);
        const auto encoded=videlicet::peak::encode_file(h,payload);
        const auto decoded=videlicet::peak::load(encoded);
        require(decoded.payload==payload && decoded.header.flags==h.flags,"encoded PEAK block roundtrip failed");
        if(compression) require(decoded.chunks.size()==count/102400+1,"exact full-block close chunk missing");
        else require(encoded.size()==36+count,"uncompressed PEAK incorrectly framed chunks");
    }
    h.flags=0x601;Bytes noise(102400);std::uint32_t random=12345;
    for(auto& b:noise) {random^=random<<13;random^=random>>17;random^=random<<5;b=std::uint8_t(random);}
    const auto noisy=videlicet::peak::load(videlicet::peak::encode_file(h,noise));
    require(noisy.chunks.front().raw && noisy.payload==noise,"incompressible PEAK block not stored raw");
    auto bytes = header();
    add_chunk(bytes, {'a', 'b'}, false);
    add_chunk(bytes, {'c', 'd'}, true);
    const auto file = videlicet::peak::load(bytes);
    require(file.header.type_id == 7 && file.header.kind == "Peak_Scene",
            "header fields differ");
    require(file.header.version == "0" && file.header.block_size == 102400,
            "header version or block size differs");
    require(file.chunks.size() == 2 && !file.chunks[0].raw && file.chunks[1].raw,
            "chunk modes differ");
    require(file.payload == Bytes({'a', 'b', 'c', 'd'}), "decoded payload differs");

    auto broken = bytes;
    broken[2] = 0;
    expect_rejection([&] { (void)videlicet::peak::load(broken); },
                     "bad magic was accepted");
    broken = bytes;
    broken[43] ^= 1;
    expect_rejection([&] { (void)videlicet::peak::load(broken); },
                     "chunk length mismatch was accepted");
    broken = bytes;
    broken.pop_back();
    expect_rejection([&] { (void)videlicet::peak::load(broken); },
                     "truncated chunk was accepted");
    broken = header();
    expect_rejection([&] { (void)videlicet::peak::load(broken); },
                     "empty chunk list was accepted");
}

void test_tags() {
    const Bytes payload = {
        0xfe, 0x03, 0x00, 0x11,
        0xfe, 0x02, 0x20, 0x03, 0, 0, 0, 'a', 0xfe, 0xfe, 'b',
        0xfe, 0x02, 0x24, 1,
        0xfe, 0xfc, 0xff,
    };
    const auto tree = videlicet::peak::parse_tags(payload);
    require(tree.nodes.size() == 4, "tag node count differs");
    require(tree.nodes[0].children == std::vector<std::size_t>{1}, "root children differ");
    require(tree.nodes[1].raw == Bytes{0x11}, "compound raw payload differs");
    require(tree.nodes[1].children == (std::vector<std::size_t>{2, 3}),
            "leaf order differs");
    require(tree.nodes[2].raw == Bytes({'a', 0xfe, 'b'}), "escaped string differs");
    require(tree.nodes[3].raw == Bytes{1}, "fixed leaf differs");
    require(tree.recovered_ancestor_closes == 0, "unexpected close recovery");

    const auto duplicate = videlicet::peak::parse_tags(Bytes{
        0xfe, 0x03, 0x00, 0xfe, 0x03, 0x03,
        0xfe, 0xfc, 0xfc, 0xfe, 0xfc, 0xfc, 0xfe, 0xfc, 0xff,
    });
    require(duplicate.recovered_duplicate_closes == 1,
            "duplicate close was not recorded");

    const auto orphan = videlicet::peak::parse_tags(Bytes{
        0xfe, 0x03, 0x00, 0xfe, 0x03, 0x02,
        0xfe, 0xfc, 0xfc, 0xfe, 0xfc, 0xfd, 0xfe, 0xfc, 0xff,
    });
    require(orphan.recovered_orphan_child_closes == 1,
            "orphan child close was not recorded");

    // Embedded group-geometry tree (HD Azul NowMetroMap/ForecastMetroMap): a 03 03
    // children list is open around a 06 00 record whose 03 02 list ends with an
    // orphan 03 03 close. The orphan rule must win over ancestor recovery, which
    // would otherwise drop the open 03 02 and 06 00 and leave the 06 00 close
    // (F9 FF) unmatched.
    const auto embedded = videlicet::peak::parse_tags(Bytes{
        0xfe, 0x03, 0x00, 0xfe, 0x03, 0x03, 0xfe, 0x06, 0x00, 0xfe, 0x03, 0x02,
        0xfe, 0xfc, 0xfc, 0xfe, 0xfc, 0xfd, 0xfe, 0xf9, 0xff,
        0xfe, 0xfc, 0xfc, 0xfe, 0xfc, 0xff,
    });
    require(embedded.recovered_orphan_child_closes == 1 &&
            embedded.recovered_ancestor_closes == 0,
            "orphan 03 03 close inside an embedded 03 02 list was not preferred over ancestor recovery");
    require(embedded.nodes.size() == 5 && embedded.nodes[3].group == 0x06 &&
            embedded.nodes[3].parent == 2 && embedded.nodes[4].group == 0x03 &&
            embedded.nodes[4].subtype == 0x02 && embedded.nodes[4].parent == 3,
            "embedded 06 00 record lost its 03 02 child list");

    const auto ancestor = videlicet::peak::parse_tags(Bytes{
        0xfe, 0x03, 0x00, 0xfe, 0x03, 0x02, 0xfe, 0x03, 0x03,
        0xfe, 0xfc, 0xfd, 0xfe, 0xfc, 0xff,
    });
    require(ancestor.recovered_ancestor_closes == 1,
            "ancestor close recovery was not recorded");

    const auto string_close = videlicet::peak::parse_tags(Bytes{
        0xfe, 0x03, 0x00,
        0xfe, 0x0a, 0x05, 3, 0, 0, 0, 'a', 'b', 'c', 0xfe, 0xf5, 0xfa,
        0xfe, 0xfc, 0xff,
    });
    require(string_close.nodes.size() == 3 &&
            string_close.nodes[2].raw == Bytes({'a', 'b', 'c'}),
            "explicit leaf close was not consumed");

    // Long raw runs (a font's 7 MB payload is mostly one) are copied in bulk: runs of
    // every length around tag boundaries, with escaped 0xfe bytes at the run edges,
    // keep exactly their bytes and the nodes that follow them.
    for (const std::size_t run : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{255}, std::size_t{65537}}) {
        Bytes payload = {0xfe, 0x03, 0x00};
        Bytes expected;
        const auto add_run = [&](std::uint8_t base) {
            for (std::size_t i = 0; i < run; ++i) {
                const auto byte = static_cast<std::uint8_t>(base + i * 7);
                if (byte == 0xfe) {payload.push_back(0xfe);payload.push_back(0xfe);}
                else payload.push_back(byte);
                expected.push_back(byte);
            }
        };
        payload.push_back(0xfe);payload.push_back(0xfe);expected.push_back(0xfe); // escaped byte first
        add_run(3);
        payload.insert(payload.end(), {0xfe, 0x02, 0x24, 9}); // a fixed leaf: flushes the run into the compound
        payload.push_back(0xfe);payload.push_back(0xfe); // escaped byte after the leaf (tail_expected starts with it)
        Bytes tail_expected = Bytes{0xfe};
        for (std::size_t i = 0; i < run; ++i) {
            const auto byte = static_cast<std::uint8_t>(i % 251); // never 0xfe
            payload.push_back(byte);tail_expected.push_back(byte);
        }
        payload.insert(payload.end(), {0xfe, 0xfc, 0xff});
        const auto tree = videlicet::peak::parse_tags(payload);
        require(tree.nodes.size() == 3, "bulk run changed the node count");
        const auto all = [&] {Bytes all = expected; all.insert(all.end(), tail_expected.begin(), tail_expected.end()); return all;}();
        if (tree.nodes[1].raw != all) std::cerr << "run " << run << ": got " << tree.nodes[1].raw.size() << " bytes, expected " << all.size() << '\n';
        require(tree.nodes[1].raw == all, "bulk run changed a compound's raw bytes");
        require(tree.nodes[2].raw == Bytes{9} && tree.nodes[2].parent == 1, "bulk run lost the leaf after it");
    }

    expect_rejection([&] { (void)videlicet::peak::parse_tags(Bytes{0xfe}); },
                     "truncated tag was accepted");
    expect_rejection([&] {
        (void)videlicet::peak::parse_tags(Bytes{0xfe, 0x03, 0x00});
    }, "unclosed node was accepted");
    expect_rejection([&] {
        (void)videlicet::peak::parse_tags(Bytes{0xfe, 0xff, 0xff});
    }, "unmatched close was accepted");
}

}  // namespace

int main() {
    try {
        test_container();
        test_tags();
        std::cout << "PEAK foundation tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

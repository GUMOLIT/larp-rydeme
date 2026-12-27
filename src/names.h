// The game's hashes of names.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace names {

constexpr char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
constexpr char upper(char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; }

constexpr uint32_t joaat(const char* text) {
    uint32_t h = 0;
    for (; *text; text++) h += static_cast<unsigned char>(lower(*text)), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
inline uint32_t joaat(const std::string& text) { return joaat(text.c_str()); }

// A bone's tag: the ELF hash of its name, folded.
constexpr int boneTag(const char* name) {
    uint32_t h = 0;
    for (; *name; name++) {
        h = (h << 4) + static_cast<unsigned char>(upper(*name));
        if (const uint32_t top = h & 0xF0000000u) h ^= top >> 24, h &= ~top;
    }
    return static_cast<int>(h % 0xFE8F + 0x170);
}

// The key of a model or a texture: the first half of MurmurHash3 x64-128 of its lower-case name.
inline uint64_t name64(const std::string& text) {
    constexpr uint64_t c1 = 0x87c37b91114253d5ull, c2 = 0x4cf5ad432745937full;
    const auto turn = [](uint64_t v, int by) { return v << by | v >> (64 - by); };
    const auto finish = [](uint64_t v) {
        v ^= v >> 33, v *= 0xff51afd7ed558ccdull, v ^= v >> 33, v *= 0xc4ceb9fe1a85ec53ull;
        return v ^ v >> 33;
    };
    std::string name = text;
    for (char& c : name) c = lower(c);
    uint64_t h1 = 0, h2 = 0;
    const size_t whole = name.size() / 16 * 16;
    for (size_t at = 0; at < whole; at += 16) {
        uint64_t k1, k2;
        std::memcpy(&k1, name.data() + at, 8), std::memcpy(&k2, name.data() + at + 8, 8);
        h1 ^= turn(k1 * c1, 31) * c2, h1 = (turn(h1, 27) + h2) * 5 + 0x52dce729;
        h2 ^= turn(k2 * c2, 33) * c1, h2 = (turn(h2, 31) + h1) * 5 + 0x38495ab5;
    }
    unsigned char rest[16] = {};
    std::memcpy(rest, name.data() + whole, name.size() - whole);
    uint64_t k1, k2;
    std::memcpy(&k1, rest, 8), std::memcpy(&k2, rest + 8, 8);
    h2 ^= turn(k2 * c2, 33) * c1, h1 ^= turn(k1 * c1, 31) * c2;
    h1 ^= name.size(), h2 ^= name.size();
    h1 += h2, h2 += h1;
    h1 = finish(h1), h2 = finish(h2);
    return h1 + h2;
}

}  // namespace names

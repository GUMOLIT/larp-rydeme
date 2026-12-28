// Objects of the game's own scripts, found by their type. The layout is the one ViceHook's flow.cpp measured for this
// build, see LICENSES/vicehook.txt.
#pragma once
#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <vector>

#include "image.h"

namespace script {

inline bool read(uint64_t at, void* out, size_t size) {
    SIZE_T done = 0;
    return at > 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at), out, size, &done) && done == size;
}

template <typename T = uint64_t>
T value(uint64_t at) {
    T v{};
    return read(at, &v, sizeof(v)) ? v : T{};
}

// The thread the plugin's script runs in, as the game's own block of thread data has it. 0 when there is none.
inline uint64_t thread() {
    size_t size = 0;
    const uint64_t image = reinterpret_cast<uint64_t>(image::base(&size)), blocks = __readgsqword(0x58);
    static int slot = -1;
    const auto at = [&](int i) {
        const uint64_t block = value(blocks + 8ull * i), found = block ? value(block + 0x1478) : 0, kind = found ? value(found) : 0;
        return kind >= image && kind < image + size ? found : 0;
    };
    if (slot >= 0) {
        if (const uint64_t found = at(slot)) return found;
    }
    for (int i = 0; i < 128; i++) {
        if (const uint64_t found = at(i)) return slot = i, found;
    }
    return 0;
}

// What the header of an object of this type holds. 0 while the running script doesn't use the program.
inline uint64_t type(uint32_t program, uint32_t index) {
    const uint64_t root = value(thread() + 0x20), imports = value(root + 0x148);
    const uint32_t count = std::min(value<uint32_t>(root + 0x144), 512u);
    for (uint32_t i = 0; imports && i < count; i++) {
        if (value<uint32_t>(imports + 24ull * i + 8) != program) continue;
        const uint64_t types = value(value(imports + 24ull * i) + 0x30);
        return types ? types + 0x88ull * index : 0;
    }
    return 0;
}

inline constexpr uint64_t kHeader = 0x00FFFFFFFFFFFFFF;

inline bool isA(uint64_t object, uint64_t type) { return type && (value(object) & kHeader) == type; }

// The first object that ACCEPT(object, type) takes, from the two places the scripts keep their objects in.
template <typename Accept>
uint64_t findAny(Accept accept) {
    constexpr uintptr_t kSpaces[] = {0xabce1e8, 0xabce178};
    static std::vector<uint64_t> words;
    const void* walked = nullptr;
    for (const uintptr_t space : kSpaces) {
        MEMORY_BASIC_INFORMATION part;
        const uint64_t inside = value(reinterpret_cast<uint64_t>(image::base()) + space);
        if (!inside || !VirtualQuery(reinterpret_cast<void*>(inside), &part, sizeof(part)) || part.AllocationBase == walked) continue;
        const void* whole = walked = part.AllocationBase;
        for (auto* p = static_cast<const uint8_t*>(whole); VirtualQuery(p, &part, sizeof(part)) && part.AllocationBase == whole; p += part.RegionSize) {
            if (part.State != MEM_COMMIT || part.Protect != PAGE_READWRITE || part.RegionSize > 256u << 20) continue;
            words.resize(part.RegionSize / 8);
            if (!read(reinterpret_cast<uint64_t>(p), words.data(), words.size() * 8)) continue;
            for (size_t i = 0; i < words.size(); i++) {
                const uint64_t object = reinterpret_cast<uint64_t>(p) + 8 * i;
                if (accept(object, words[i] & kHeader)) return object;
            }
        }
    }
    return 0;
}

template <typename Accept>
uint64_t find(uint64_t type, Accept accept) {
    return type ? findAny([&](uint64_t object, uint64_t itsType) { return itsType == type && accept(object); }) : 0;
}

// Stands in for an object of which a script function reads one field only.
class StandIn {
public:
    StandIn(uint32_t field, uint64_t value) { cells_[1 + field / 8] = value; }
    uint64_t at() const { return reinterpret_cast<uint64_t>(cells_); }

private:
    uint64_t cells_[32] = {};
};

}  // namespace script

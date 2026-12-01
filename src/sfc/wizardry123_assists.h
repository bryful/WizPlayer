#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wizardry123 {
inline constexpr std::size_t tavernAlignment=0x1205;
inline constexpr std::size_t battleMpCost=0xba11;
inline constexpr std::size_t campMpCost=0x256fd;
inline constexpr std::size_t calfoMpCost=0x1c311;

inline bool mixedPartyMatches(const uint8_t* rom,std::size_t size) {
    constexpr uint8_t alignment[]{0x64,0x01,0xb9,0x0a,0x00,0x29,0x03,0xc9,0x01,0xf0,0x24,
                                  0x85,0x01,0x22,0x0f,0x9a,0x81};
    constexpr uint8_t allowed[]{0xc2,0x20,0x68,0xe2,0x20,0xa9,0x01,0x4c,0x83,0x87};
    constexpr std::size_t allowedOffset=tavernAlignment+2+0x2d;
    return size>=allowedOffset+sizeof(allowed) &&
        std::memcmp(rom+tavernAlignment,alignment,sizeof(alignment))==0 &&
        std::memcmp(rom+allowedOffset,allowed,sizeof(allowed))==0;
}

inline bool mpCostMatches(const uint8_t* rom,std::size_t size) {
    constexpr uint8_t subtractMp[]{0xb9,0x27,0x00,0x38,0xe9,0x10,0x99,0x27,0x00};
    constexpr uint8_t subtractCalfo[]{0xb5,0x2f,0x89,0xf0,0xf0,0xbe,0x38,0xe9,0x10,0x95,0x2f};
    return size>=campMpCost+4 &&
        std::memcmp(rom+battleMpCost-5,subtractMp,sizeof(subtractMp))==0 &&
        std::memcmp(rom+campMpCost-5,subtractMp,sizeof(subtractMp))==0 &&
        std::memcmp(rom+calfoMpCost-8,subtractCalfo,sizeof(subtractCalfo))==0;
}

inline void setMixedParty(uint8_t* rom,bool enabled) {
    // Keep all of the original checks before the alignment check, including duplicate members.
    rom[tavernAlignment]=enabled?0x80:0x64;
    rom[tavernAlignment+1]=enabled?0x2d:0x01;
}

inline void setNoMpCost(uint8_t* rom,bool enabled) {
    // Leave spell availability and the maximum in the low nibble to the original game.
    rom[battleMpCost]=enabled?0:0x10;
    rom[campMpCost]=enabled?0:0x10;
    rom[calfoMpCost]=enabled?0:0x10;
}
}

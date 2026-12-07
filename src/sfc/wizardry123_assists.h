#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace wizardry123 {
inline constexpr std::size_t tavernAlignment=0x1205;
inline constexpr std::size_t battleMpCost=0xba11;
inline constexpr std::size_t campMpCost=0x256fd;
inline constexpr std::size_t calfoMpCost=0x1c311;
inline constexpr std::size_t creationBonusStore=0x1e68b;
inline constexpr unsigned creationBonusPc=0x03e68b;
inline constexpr unsigned allEffects=7;

constexpr unsigned loromPc(unsigned offset) {
    return ((offset & ~0x7fffu)<<1)|0x8000|(offset & 0x7fff);
}

inline bool effectsMatch(const uint8_t* rom,std::size_t size) {
    constexpr unsigned lightReads[]{0x81c0,0x8786,0x885d,0x9c9b,0xe40c,0x14ce0};
    constexpr unsigned lightLongReads[]{0x9c57,0xe3c0,0xe61c};
    constexpr unsigned protectionReads[]{0xae62,0x21e0b,0x2372c,0x23b4f};
    constexpr uint8_t lightLoad[]{0xad,0x1f,0x1b};
    constexpr uint8_t lightLongLoad[]{0xaf,0x1f,0x1b,0x00,0x89,0x01};
    constexpr uint8_t protection[]{0xad,0x1f,0x1b,0x29,0x04};
    constexpr uint8_t identify[]{0xad,0x1f,0x1b,0x89,0x02,0xf0,0x02,0xa2,0x00};
    constexpr uint8_t status[]{0x2c,0x1f,0x1b,0xf0,0x35};
    if(size<0x23b4f+sizeof(protection))return false;
    for(auto offset:lightReads)
        if(std::memcmp(rom+offset,lightLoad,sizeof(lightLoad))!=0 ||
            (rom[offset+3]!=0x29 && rom[offset+3]!=0x89) || rom[offset+4]!=1)return false;
    for(auto offset:lightLongReads)
        if(std::memcmp(rom+offset,lightLongLoad,sizeof(lightLongLoad))!=0)return false;
    for(auto offset:protectionReads)
        if(std::memcmp(rom+offset,protection,sizeof(protection))!=0)return false;
    return std::memcmp(rom+0xa06d,identify,sizeof(identify))==0 &&
        std::memcmp(rom+0x22fec,status,sizeof(status))==0;
}

inline bool creationBonusMatches(const uint8_t* rom,std::size_t size) {
    constexpr uint8_t store[]{0x22,0x22,0x8b,0x84,0x8d,0x1c,0x10,0x28,0x60};
    constexpr uint8_t firstScenario[]{0xaf,0x3b,0x1b,0x00,0xc9,0x01,0xf0,0x3c};
    constexpr uint8_t cappedRoll[]{0xa3,0x02,0xc9,0x3c,0x90,0xca,0xa9,0x3c,0x83,0x02};
    constexpr uint8_t extraRolls[]{0xa2,0x02,0x00,0x22,0x23,0x80,0x89,0xc9,0x0d,
                                   0xb0,0x07,0xa9,0x0a,0x18,0x63,0x02,0x83,0x02};
    return size>=0x20b78+sizeof(extraRolls) &&
        std::memcmp(rom+creationBonusStore-4,store,sizeof(store))==0 &&
        std::memcmp(rom+0x20b34,firstScenario,sizeof(firstScenario))==0 &&
        std::memcmp(rom+0x20b6c,cappedRoll,sizeof(cappedRoll))==0 &&
        std::memcmp(rom+0x20b78,extraRolls,sizeof(extraRolls))==0;
}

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

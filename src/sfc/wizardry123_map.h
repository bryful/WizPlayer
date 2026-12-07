#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace wizardry123 {
// Internal scenario order is I, III, II.
inline constexpr std::array<unsigned,3> floorCount{10,6,6};
inline constexpr unsigned exploredBase=0x108b;
inline constexpr unsigned mapBank=0x38000, mapTable=0x3f1d8, mapBytes=3*400;
inline constexpr unsigned mapXAddress=0x1b17, mapYAddress=0x1b18;
inline constexpr unsigned mapFloorAddress=0x1b19, mapFacingAddress=0x1b1a;
inline constexpr unsigned fieldWaitResume=0x018106;

inline unsigned mapPointer(const char* rom,unsigned offset) {
    const auto* bytes=reinterpret_cast<const uint8_t*>(rom+offset);
    return bytes[0]|(bytes[1]<<8);
}

inline unsigned mapOffset(const char* rom,unsigned scenario,unsigned floor) {
    const unsigned table=mapPointer(rom,mapTable+scenario*2);
    return mapBank+mapPointer(rom,mapBank+(table&0x7fff)+(floor-1)*2)-0x8000;
}

inline bool mapMatches(const std::vector<char>& rom) {
    constexpr uint8_t reload[]{0x08,0xc2,0x10,0xe2,0x20,0xad,0xe0,0x0f,0x8d,0x17,0x1b};
    constexpr uint8_t fieldWait[]{0x22,0x90,0x80,0x80,0x80,0xa4};
    constexpr uint8_t exploration[]{0xad,0x19,0x1b,0x3a,0xeb,0xa9,0x64};
    constexpr uint8_t loadMaps[]{0xbf,0xd8,0xf1,0x87,0x48,0xad,0x19,0x1b};
    if(rom.size()<mapBank+0x8000 ||
       std::memcmp(rom.data()+0x9004,reload,sizeof(reload))!=0 ||
       std::memcmp(rom.data()+0x8102,fieldWait,sizeof(fieldWait))!=0 ||
       std::memcmp(rom.data()+0x85a6,exploration,sizeof(exploration))!=0 ||
       std::memcmp(rom.data()+0x3f21d,loadMaps,sizeof(loadMaps))!=0)return false;
    for(unsigned scenario=0;scenario<floorCount.size();++scenario) {
        const unsigned table=mapPointer(rom.data(),mapTable+scenario*2);
        if(table<0x8000||table+floorCount[scenario]*2>0x10000)return false;
        for(unsigned floor=1;floor<=floorCount[scenario];++floor) {
            const auto offset=mapOffset(rom.data(),scenario,floor);
            if(offset<mapBank||offset+mapBytes>mapBank+0x8000)return false;
        }
    }
    return true;
}

inline bool mapInBattle(const uint8_t* ram) {
    return (ram[0x10]&0x20) || ram[0xc36] || ram[0xc37] || ram[0xc38] || ram[0xc39];
}
}

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace wizardry123 {
inline constexpr std::size_t party=0x1b21;
inline constexpr std::size_t partyCount=0x1b27;
inline constexpr std::size_t itemFlags=0x43;
inline constexpr std::size_t itemIds=0x4b;
inline constexpr std::size_t itemCount=0x53;
inline constexpr unsigned itemLimit=8;
inline constexpr unsigned unidentified=0x20,cursed=0x40,equipped=0x80;

inline bool inventoryProfileMatches(const uint8_t* rom,std::size_t size) {
    constexpr uint8_t itemLookup[]{0x08,0xc2,0x30,0xda,0x48,0x22,0x21,0x9f,0x80,
                                  0x68,0x29,0xff,0x00,0x0a,0x18,0x7f,0x37,0xcd,0x85};
    constexpr uint8_t recalculate[]{0x08,0x8b,0xe2,0x20,0xa5,0xae,0x22,0xd8,0x9c,0x80,
                                    0xe2,0x20,0x64,0x0d,0x64,0x0f,0xa9,0x0a,0x85,0x0e};
    constexpr uint8_t inputWait[]{0xe6,0x54,0x80,0xfc};
    return size>=0x30000 && std::memcmp(rom+0x1d34,itemLookup,sizeof(itemLookup))==0 &&
        std::memcmp(rom+0x2544d,recalculate,sizeof(recalculate))==0 &&
        std::memcmp(rom+0xbe,inputWait,sizeof(inputWait))==0;
}

inline std::size_t itemBankPointer(const std::vector<char>& rom,std::size_t offset) {
    if(offset+2>rom.size())return 0;
    const auto address=static_cast<uint8_t>(rom[offset])|(static_cast<unsigned>(static_cast<uint8_t>(rom[offset+1]))<<8);
    return address>=0x8000?0x28000+(address&0x7fff):0;
}

inline const uint8_t* itemDefinition(const std::vector<char>& rom,unsigned scenario,unsigned id) {
    const auto table=itemBankPointer(rom,0x2cd37+(scenario-1)*2);
    if(!table)return nullptr;
    const auto first=itemBankPointer(rom,table);
    if(first<=table||table+id*2+2>first)return nullptr;
    const auto offset=itemBankPointer(rom,table+id*2);
    if(offset<first||offset+0x1b>0x30000||offset+0x1b>rom.size())return nullptr;
    return reinterpret_cast<const uint8_t*>(rom.data()+offset);
}

inline const uint8_t* itemName(const std::vector<char>& rom,unsigned scenario,unsigned id,bool unknown,bool japanese) {
    const auto table=itemBankPointer(rom,0x29237+(scenario-1)*2);
    if(!table)return nullptr;
    const auto offset=itemBankPointer(rom,table+id*4+(unknown?2:0));
    if(!offset||offset+42>0x30000||offset+42>rom.size())return nullptr;
    return reinterpret_cast<const uint8_t*>(rom.data()+offset+(japanese?21:0));
}
}

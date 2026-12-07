#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

enum class SfcGame { Unknown, Wizardry123, DragonQuest3, DragonQuest5 };

struct SfcGameProfile {
    SfcGame game = SfcGame::Unknown;
    std::size_t copierHeader = 0;
};

inline SfcGameProfile identifySfcGame(const std::vector<char>& rom) {
    for (const std::size_t prefix : {0u, 512u}) {
        for (const auto game : {SfcGame::Wizardry123, SfcGame::DragonQuest3, SfcGame::DragonQuest5}) {
            const bool hiRom = game == SfcGame::DragonQuest3;
            const std::size_t offset = prefix + (hiRom ? 0xffc0 : 0x7fc0);
            if (rom.size() < offset + 64) continue;
            const char* header = rom.data() + offset;
            const unsigned reset = static_cast<unsigned char>(header[60]) |
                (static_cast<unsigned char>(header[61]) << 8);
            const std::string_view title = game == SfcGame::Wizardry123 ? "WIZARDRY 1 2 3       " :
                hiRom ? "DRAGONQUEST3         " : "DRAGONQUEST5         ";
            if (std::string_view(header,21) == title &&
                (static_cast<unsigned char>(header[21]) & 0xef) == (hiRom ? 0x21 : 0x20) &&
                reset >= 0x8000 && reset != 0xffff)
                return {game,prefix};
        }
    }
    return {};
}

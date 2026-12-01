#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

enum class SfcGame { Unknown, Wizardry123, DragonQuest3 };

struct SfcGameProfile {
    SfcGame game = SfcGame::Unknown;
    std::size_t copierHeader = 0;
};

inline SfcGameProfile identifySfcGame(const std::vector<char>& rom) {
    for (const std::size_t prefix : {0u, 512u}) {
        for (const auto game : {SfcGame::Wizardry123, SfcGame::DragonQuest3}) {
            const bool wizardry = game == SfcGame::Wizardry123;
            const std::size_t offset = prefix + (wizardry ? 0x7fc0 : 0xffc0);
            if (rom.size() < offset + 64) continue;
            const char* header = rom.data() + offset;
            const unsigned reset = static_cast<unsigned char>(header[60]) |
                (static_cast<unsigned char>(header[61]) << 8);
            const std::string_view title = wizardry ? "WIZARDRY 1 2 3       " : "DRAGONQUEST3         ";
            if (std::string_view(header,21) == title &&
                (static_cast<unsigned char>(header[21]) & 0xef) == (wizardry ? 0x20 : 0x21) &&
                reset >= 0x8000 && reset != 0xffff)
                return {game,prefix};
        }
    }
    return {};
}

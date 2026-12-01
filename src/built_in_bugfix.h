#pragma once

#include "built_in_ips_data.h"
#include "game_support.h"
#include "ips_patch.h"
#include "nes/wizardry.h"
#include "sfc/game_profile.h"

inline std::size_t wizardry123AgilityPatchOffset(const std::vector<char>& rom) {
    const auto profile=identifySfcGame(rom);
    if(profile.game!=SfcGame::Wizardry123 || rom[profile.copierHeader+0x7fdb]!=0)return 0;
    const std::size_t offset=profile.copierHeader+0xb83a;
    constexpr std::string_view original{"\x18\x63\x01\xc9\x01\xb0\x04\xa9\x01\x80\x06\xc9\x0b\x90\x02\xa9\x0a\x9d\x13\x0d",20};
    if(rom.size()<offset-3+original.size() ||
        std::string_view(rom.data()+offset-3,original.size())!=original)return 0;
    return offset;
}

inline std::string_view builtInBugFix(const std::vector<char>& rom) {
    if(rom.size()>=16&&std::memcmp(rom.data(),"NES\x1a",4)==0) {
        // FC版のIPSは16バイトヘッダーの直後にPRGが始まるROM用。
        if(!(rom[6]&4)&&WizardryFeatures(rom).scenario==1)return builtInIps::fcWizardry1;
        return {};
    }
    const auto title=identifyGameHeader(rom).id;
    if(title!=identifyGameLayout(rom).id)return {};
    switch(title) {
        case GameId::Gaiden1: return builtInIps::gaiden1;
        case GameId::Gaiden2: return builtInIps::gaiden2;
        case GameId::Gaiden3: return builtInIps::gaiden3;
        case GameId::Wizardry1: return builtInIps::gbcWizardry1;
        case GameId::Wizardry2: return builtInIps::gbcWizardry2;
        case GameId::Wizardry3: return builtInIps::gbcWizardry3;
        default: return {};
    }
}

inline bool hasBuiltInBugFix(const std::vector<char>& rom) {
    return wizardry123AgilityPatchOffset(rom) || !builtInBugFix(rom).empty();
}

inline void applyBuiltInBugFix(std::vector<char>& rom) {
    if (const auto offset=wizardry123AgilityPatchOffset(rom)) {
        // Clamp zero and negative agility to 1 and values above 10 to 10.
        constexpr std::string_view replacement{"\xf0\x0a\x30\x08\xc9\x0b\x90\x06\xa9\x0a\x80\x02\xa9\x01",14};
        std::copy(replacement.begin(),replacement.end(),rom.begin()+offset);
        return;
    }
    const auto patch=builtInBugFix(rom);
    if(patch.empty())throw std::runtime_error("対応する内蔵パッチがありません");
    applyIpsPatch(rom,patch);
}

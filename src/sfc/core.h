#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "../turbo_directions.h"
#if defined(__ANDROID__) || defined(_WIN32) || defined(WIZPLAYER_ANDROID_MAP_CHECK)
#include "wizardry_map.h"
#include "../wizardry_inventory.h"
#include "../nes/core_bridge.h"
#endif

class SfcCore {
    std::vector<char> rom;
    unsigned buttons = 0;
    unsigned sampleRate = 32000;
    unsigned audioPhase = 0;
    int64_t framePeriod = 16639267;
    unsigned pixelFormat = 0;
#if defined(__ANDROID__) || defined(_WIN32) || defined(WIZPLAYER_ANDROID_TURBO_CHECK)
    unsigned speedHalf = 2;
    unsigned frameRemainder = 0;
    unsigned heldButtons = 0;
    std::array<unsigned,12> inputPulseFrames{};
    TurboDirections directions;
    bool continuousDirections = false;
    bool scrollingDirections = false;
    bool renderVideo = true;
    bool wizardryAudioProfile = false;
    bool wizardryVRepeatProfile = false;
    void applySpeed();
    void clearInputPulses();
#endif
    bool load();
    static SfcCore* active;
    static bool environment(unsigned command, void* data);
    static void video(const void* data, unsigned width, unsigned height, size_t pitch);
    static size_t audio(const int16_t* data, size_t frames);
    static void sample(int16_t left, int16_t right);
    static int16_t input(unsigned port, unsigned device, unsigned index, unsigned id);
#if defined(__ANDROID__) || defined(_WIN32) || defined(WIZPLAYER_ANDROID_MAP_CHECK)
    static constexpr std::array<int,12> mapFloors{1,1,2,3,4,5,6,7,8,8,8,8};
    std::array<SfcDungeonFloor,mapFloors.size()> mapPages;
    int mapPage=0,mapX=0,mapY=0;
    bool mapOpen=false;
    bool itemProfile=false;
    enum class RewardProfile : unsigned { None, WizardryV, DragonQuestV, DragonQuestIII, Wizardry123 };
    RewardProfile rewardProfile=RewardProfile::None;
    unsigned experienceFactor=1,goldFactor=1;
    unsigned effects=0;
    unsigned dqOptions=0;
    bool dqOptionProfile=false;
    bool assistProfile=false;
    bool wizardry123LogoProfile=false;
    bool wizardry123BonusProfile=false;
    bool wizardry123EffectsProfile=false;
    bool wizardry123MapProfile=false;
    bool wizardry123MixedPartyProfile=false;
    bool wizardry123MpProfile=false;
    bool wizardry123CharacterProfile=false;
    bool wizardry123InventoryProfile=false;
    bool dq3PersonalityProfile=false;
    bool dq3IntroProfile=false;
    bool dq3SkipIntro=false;
    bool maxBonus=false,mixedParty=false,skipLogo=false,noMpCost=false;
    bool wizardry123MapReady()const;
    bool moveWizardry123(bool checkOnly);
    WiizItemTransfer editInventory(unsigned from,unsigned item,unsigned to,WiizItemAction action);
    WiizItemTransfer editWizardry123Inventory(unsigned from,unsigned item,unsigned to,WiizItemAction action);
    std::vector<WizardryPartyMember> wizardry123Items()const;
    bool canEditWizardry123Items()const;
    const uint8_t* characterRecord(unsigned slot)const;
    const uint8_t* wizardry123Record(unsigned slot)const;
    uint8_t* wizardry123SavedCharacter(unsigned slot)const;
    void writeWizardry123Record(unsigned slot,std::array<uint8_t,128>& record);
    bool updateCharacterRecord(unsigned slot,std::array<uint8_t,128>& record);
    bool setIdentityField(unsigned slot,unsigned value,unsigned shift,unsigned mask,unsigned limit);
#endif
public:
    static constexpr int width = 256;
    static constexpr int height = 224;
    SfcCore(std::vector<char> data, const std::vector<char>* ram,bool skipBootLogo=false);
    ~SfcCore();
    SfcCore(const SfcCore&) = delete;
    void step(unsigned input);
    void reset();
#if defined(__ANDROID__) || defined(_WIN32) || defined(WIZPLAYER_ANDROID_TURBO_CHECK)
    bool setSpeed(unsigned halfSpeed);
    unsigned speed() const { return speedHalf; }
#endif
    int64_t period() const { return framePeriod; }
    std::vector<char> battery() const;
    std::vector<char> state() const;
    bool loadState(const std::vector<char>& state);
#if defined(__ANDROID__) || defined(_WIN32) || defined(WIZPLAYER_ANDROID_MAP_CHECK)
    bool openMap();
    bool rewardsSupported()const{return rewardProfile!=RewardProfile::None;}
    bool setRewards(unsigned experience,unsigned gold);
    bool assistsSupported()const{return assistProfile;}
    bool maxBonusSupported()const{return assistProfile||wizardry123BonusProfile;}
    unsigned effectsSupported()const;
    bool mixedPartySupported()const{return assistProfile||wizardry123MixedPartyProfile;}
    bool mpCostSupported()const{return assistProfile||wizardry123MpProfile;}
    bool noMpCostEnabled()const{return noMpCost;}
    bool setMaxBonus(bool enabled);
    bool setMixedParty(bool enabled);
    bool setSkipLogo(bool enabled);
    bool skipLogoSupported()const{return assistProfile||wizardry123LogoProfile;}
    bool dq3PersonalitySupported()const{return dq3PersonalityProfile;}
    bool dq3IntroSupported()const{return dq3IntroProfile;}
    bool dq3IntroSkipEnabled()const{return dq3SkipIntro;}
    bool setDq3IntroSkip(bool enabled);
    int dq3Personality()const;
    bool setDq3Personality(int personality);
    bool setNoMpCost(bool enabled);
    bool setEffects(unsigned mask);
    unsigned gameOptionsSupported()const{return dqOptionProfile?31:0;}
    bool setGameOptions(unsigned flags);
    void closeMap(){mapOpen=false;}
    bool mapIsOpen()const{return mapOpen;}
    int selectedFloor()const{return mapOpen?(wizardry123MapProfile?mapPage+1:mapFloors[mapPage]):0;}
    int selectedRegion()const{
        if(!mapOpen||wizardry123MapProfile)return 0;
        if(mapPage<2)return mapPage+1;
        return mapPage>=8?mapPage-7:0;
    }
    bool mapKey(unsigned bits);
    bool moveMap();
    // 移動を保存前に確認する。試走した場合も呼び出し前の状態へ戻す。
    bool mapMoveCanStart();
    std::vector<uint32_t> mapFrame()const;
    bool characterEditorSupported()const{return itemProfile||wizardry123CharacterProfile;}
    bool canEditCharacters()const;
    std::array<std::string,20> characterNames()const;
    int alignment(unsigned slot)const;
    int characterTrait(unsigned slot,bool race)const;
    bool setAlignment(unsigned slot,unsigned value);
    bool setCharacterTrait(unsigned slot,bool race,unsigned value);
    bool learnSpells(unsigned slot);
    std::vector<WizardryPartyMember> items()const;
    WiizItemTransfer transferItem(unsigned from,unsigned item,unsigned to);
    WiizItemTransfer editItem(unsigned member,unsigned item,WiizItemAction action);
#endif
    std::vector<uint32_t> pixels = std::vector<uint32_t>(width * height,0xff000000u);
    std::vector<int16_t> pcm;
};

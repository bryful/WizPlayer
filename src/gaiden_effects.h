#pragma once
#include "game_support.h"

class GaidenEffects {
public:
    enum : unsigned { Light = 1, Protection = 2, Identify = 4 };

private:
    unsigned char* rom_ = nullptr;
    unsigned supported_ = 0;
    unsigned enabled_ = 0;
    gambatte::GB* core_ = nullptr;

    struct Profile {
        GameId id;
        unsigned protectionAddress, identifyAddress;
        unsigned protectionSpell, identifySpell, identifyCounter;
        std::array<unsigned, 3> protectionReads;
        std::array<unsigned, 11> identifyReads;
    };
    static constexpr Profile profiles[] = {
        {GameId::Gaiden2,0xcd33,0xc3f0,0xfbab,0xfb36,0xcd34,
            {0x19dc,0x818a,0x14641},
            {0x110ad,0x11105,0x11126,0x11144,0x1151f,0x116a8,0x117b6,0x1237d,0x12550,0x12573,0x163c0}},
        {GameId::Gaiden3,0xc9b9,0xc169,0x1a929,0x1a8b4,0xc9ba,
            {0x170d,0x81d4,0x146d4},
            {0x112f0,0x11348,0x11369,0x11387,0x11778,0x11907,0x11a3b,0x12757,0x1292a,0x1294d,0x16c02}}
    };
    const Profile* profile_ = nullptr;

    // Physical ROM offsets, including the bank for switchable code.
    static constexpr unsigned visibilityCheck = 0x0a02;
    static constexpr unsigned drawingCheck = 0xc77d;
    static constexpr unsigned protectionRoutine = 0x3f00;
    static constexpr unsigned protectionReads[] = {0x01aad,0x08178,0x14641};
    static constexpr unsigned identifyReads[] = {
        0x1107c,0x110d5,0x110f6,0x11115,0x114f1,0x1167c,
        0x1178a,0x1235f,0x12532,0x12555,0x161f9
    };
    // Return max(original protection, 2) in A. Preserve flags and BC so
    // callers behave as if they had read the original protection byte.
    static constexpr unsigned char protectionCode[] = {
        0xc5,0xf5,0xfa,0x5a,0xc9,0xfe,0x02,0x30,0x02,0x3e,0x02,0x47,0xf1,0x78,0xc1,0xc9
    };
    static constexpr unsigned char readProtection[] = {0xfa,0x5a,0xc9};
    static constexpr unsigned char callProtection[] = {0xcd,protectionRoutine&0xff,protectionRoutine>>8};
    static constexpr unsigned char readIdentify[] = {0xfa,0x4e,0xcb};
    static constexpr unsigned char forceIdentify[] = {0x3e,0x01,0x00};

    template<size_t N>
    static bool contains(const std::array<unsigned, N>& offsets, unsigned offset) {
        return std::find(offsets.begin(), offsets.end(), offset) != offsets.end();
    }
    static unsigned filterLoad(void* context, unsigned offset, unsigned address, unsigned value) {
        const auto& self = *static_cast<GaidenEffects*>(context);
        const auto& profile = *self.profile_;
        if ((self.enabled_ & Protection) && address == profile.protectionAddress &&
                contains(profile.protectionReads, offset)) return std::max(2u, value);
        if ((self.enabled_ & Identify) && address == profile.identifyAddress &&
                contains(profile.identifyReads, offset)) return 1;
        return value;
    }

    template<size_t N>
    bool matches(unsigned offset, const unsigned char (&bytes)[N]) const {
        return std::equal(std::begin(bytes), std::end(bytes), rom_ + offset);
    }
    template<size_t N>
    void write(unsigned offset, const unsigned char (&bytes)[N]) {
        std::copy(std::begin(bytes), std::end(bytes), rom_ + offset);
    }

    void attachProfile(gambatte::GB& core, const Profile& profile, size_t romSize) {
        if (romSize < 0x1c000) return;
        auto lo = [](unsigned address){return static_cast<unsigned char>(address);};
        auto hi = [](unsigned address){return static_cast<unsigned char>(address >> 8);};
        const unsigned protectionCounter = profile.protectionAddress - 2;
        const unsigned char protectionSpell[] = {
            0x3e,0x02,0xea,lo(profile.protectionAddress),hi(profile.protectionAddress),
            0x11,0xe2,0x04,0x21,lo(protectionCounter),hi(protectionCounter),0x73,0x23,0x72
        };
        const unsigned char identifySpell[] = {
            0x11,0xd0,0x07,0x21,lo(profile.identifyCounter),hi(profile.identifyCounter),0x73,0x23,0x72
        };
        auto readsMatch = [&](const auto& offsets, unsigned address){
            const unsigned char load[] = {0xfa,lo(address),hi(address)};
            return std::all_of(offsets.begin(), offsets.end(), [&](unsigned offset){return matches(offset, load);});
        };
        if (matches(profile.protectionSpell, protectionSpell) &&
                readsMatch(profile.protectionReads, profile.protectionAddress)) supported_ |= Protection;
        if (matches(profile.identifySpell, identifySpell) &&
                readsMatch(profile.identifyReads, profile.identifyAddress)) supported_ |= Identify;
        if (supported_) {
            profile_ = &profile;
            core_ = &core;
        }
    }

public:
    void attach(gambatte::GB& core, GameId id, size_t romSize) {
        if (core.isCgb() || romSize < 0x10000) return;
        rom_ = static_cast<unsigned char*>(core.rombank0_ptr());
        if (!rom_) return;
        if (id != GameId::Gaiden1) {
            for (const auto& profile : profiles)
                if (profile.id == id) attachProfile(core, profile, romSize);
            return;
        }
        constexpr unsigned char visibility[] = {0x21,0x56,0xc9,0xaf,0xb6,0x23,0xb6,0x20,0x0a};
        constexpr unsigned char drawing[] = {0xaf,0x21,0x56,0xc9,0xb6,0x23,0xb6,0xf5,0xc4,0xc1,0x49,0xf1,0xc4,0x93,0x4a};
        if (matches(visibilityCheck - 4, visibility) && matches(drawingCheck - 4, drawing))
            supported_ |= Light;

        if (romSize < 0x18000 || !(supported_ & Light)) return;
        constexpr unsigned char protectSpell[] = {0x3e,0x02,0xea,0x5a,0xc9,0x11,0xe2,0x04,0x21,0x58,0xc9};
        constexpr unsigned char identifySpell[] = {0x11,0xd0,0x07,0x21,0x5b,0xc9,0x73,0x23,0x72};
        const auto* padding = rom_ + protectionRoutine;
        if (matches(0xf624, protectSpell)
                && std::all_of(padding, padding + sizeof(protectionCode), [](unsigned char byte){return byte == 0xff;})
                && std::all_of(std::begin(protectionReads), std::end(protectionReads),
                              [this](unsigned offset){return matches(offset, readProtection);})) {
            supported_ |= Protection;
            // A frame or saved state can stop inside this routine. Keep it
            // available until the core is detached, even when toggled off.
            write(protectionRoutine, protectionCode);
        }
        if (matches(0xf5ac, identifySpell)
                && std::all_of(std::begin(identifyReads), std::end(identifyReads),
                              [this](unsigned offset){return matches(offset, readIdentify);}))
            supported_ |= Identify;
    }
    unsigned supported() const { return supported_; }
    unsigned enabled() const { return enabled_; }
    bool set(unsigned mask) {
        if (!supported_ || (mask & ~supported_)) return false;
        if (profile_) {
            enabled_ = mask;
            core_->setWramLoadFilter(mask ? filterLoad : nullptr, mask ? this : nullptr);
            return true;
        }
        const unsigned changed = mask ^ enabled_;
        if (changed & Light) {
            // INC A forces both light checks to see a nonzero value.
            rom_[visibilityCheck] = rom_[drawingCheck] = mask & Light ? 0x3c : 0xb6;
        }
        if (changed & Protection) {
            for (auto offset : protectionReads)
                write(offset, mask & Protection ? callProtection : readProtection);
        }
        if (changed & Identify) {
            // Keep the game's own identification flag and discovery rolls.
            for (auto offset : identifyReads)
                write(offset, mask & Identify ? forceIdentify : readIdentify);
        }
        enabled_ = mask;
        return true;
    }
    void detach() {
        if (enabled_) set(0);
        if (!profile_ && (supported_ & Protection)) std::fill_n(rom_ + protectionRoutine, sizeof(protectionCode), 0xff);
        supported_ = 0;
        rom_ = nullptr;
        core_ = nullptr;
        profile_ = nullptr;
    }
};

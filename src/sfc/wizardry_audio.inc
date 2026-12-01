static bool wizardryAudioProfile;
static bool wizardryAudioTransfer;
static int wizardryAudioSpeedup;

extern "C" void wizardrySetAudioTiming(bool supported, int speedup)
{
    wizardryAudioProfile = supported;
    wizardryAudioTransfer = false;
    wizardryAudioSpeedup = speedup;
    S9xAPUTimingSetSpeedup(speedup);
}

static bool wizardryAudioUpload(unsigned pc)
{
    return (pc >= 0x8097 && pc < 0x815f && pc != 0x814f) ||
           (pc >= 0x816a && pc < 0x8200);
}

static inline void wizardryAudioTimingHook()
{
    if (!wizardryAudioProfile || !wizardryAudioSpeedup || Registers.PB != 0x0a)
        return;
    const unsigned pc = Registers.PCw;
    // The two SPC uploads expect the original CPU-to-SPC clock ratio.
    // Keep it through their shared handshake and any intervening interrupts.
    if (!wizardryAudioTransfer)
    {
        if (!wizardryAudioUpload(pc))
        {
            // A state may resume in the shared port wait. Check its JSR caller.
            const unsigned stack = Registers.S.W;
            if (pc < 0x8201 || pc > 0x8209 || stack >= 0x1ffe)
                return;
            const unsigned caller = Memory.RAM[stack + 1] | (Memory.RAM[stack + 2] << 8);
            if (!wizardryAudioUpload(caller))
                return;
        }
        S9xAPUExecute();
        S9xAPUTimingSetSpeedup(0);
        wizardryAudioTransfer = true;
    }
    else if (pc == 0x814f || pc == 0x815f || pc == 0x8200)
    {
        S9xAPUExecute();
        S9xAPUTimingSetSpeedup(wizardryAudioSpeedup);
        wizardryAudioTransfer = false;
    }
}

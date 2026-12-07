#include "wizardry123_map.h"

static bool wizardryVExtraFrame;

extern "C" void wizardryVSetRepeatFrame(bool extraFrame)
{
    wizardryVExtraFrame=extraFrame;
}

static inline void wizardryVRepeatHook()
{
    // After the initial press, advance the four direction timers once per
    // host update. The NMI still reads the joypad on every emulated frame.
    if(wizardryVExtraFrame && (Registers.PBPC&0x7fffff)==0x0081ca &&
       Registers.X.W<4 && Registers.D.W==0 && Memory.RAM[0x10+Registers.X.W]<0x80)
        S9xSetPCBase((Registers.PBPC&0xff0000)|0x81df);
}

static unsigned wizardry123MoveStatus;
static uint8 wizardry123MoveX,wizardry123MoveY,wizardry123MoveFloor;
static unsigned wizardry123MoveStack;

extern "C" void wizardry123RequestMove(unsigned x,unsigned y,unsigned floor)
{
    wizardry123MoveX=x;
    wizardry123MoveY=y;
    wizardry123MoveFloor=floor;
    wizardry123MoveStatus=1;
}

extern "C" unsigned wizardry123MoveResult() {return wizardry123MoveStatus;}
extern "C" void wizardry123CancelMove() {wizardry123MoveStatus=0;}

static inline void wizardry123MovementHook()
{
    if ((Registers.PBPC&0x7fffff)!=wizardry123::fieldWaitResume)return;
    if(wizardry123MoveStatus==2 && Registers.S.W==wizardry123MoveStack) {
        wizardry123MoveStatus=3;
        return;
    }
    auto* ram=Memory.RAM;
    const unsigned stack=Registers.S.W;
    if(wizardry123MoveStatus!=1 || stack<0x1e03 || stack>=0x1f00 || Registers.D.W ||
       Registers.DB!=Registers.PB || CheckEmulation() || !CheckMemory() ||
       wizardry123::mapInBattle(ram) || !(ram[0x57]&0x10) || !ram[wizardry123::mapFloorAddress])return;
    ram[0xfe0]=wizardry123MoveX;
    ram[0xfe1]=wizardry123MoveY;
    ram[0xfe2]=wizardry123MoveFloor;
    wizardry123MoveStack=stack;
    wizardry123MoveStatus=2;
    // 原作のマロールと同じ移動・描画ルーチンを探索ループから呼ぶ。
    ram[Registers.S.W--]=Registers.PB;
    constexpr unsigned returnAddress=wizardry123::fieldWaitResume-1;
    ram[Registers.S.W--]=static_cast<uint8>(returnAddress>>8);
    ram[Registers.S.W--]=static_cast<uint8>(returnAddress);
    S9xSetPCBase(0x819004);
}

// 原作の探索・キャンプの入力待ちを判定する。
static bool wiizvMovePending = false;
static unsigned wiizvMoveStatus = 0;
static uint8 wiizvMoveX, wiizvMoveY, wiizvMoveFloor;

static bool wiizvInputWait(unsigned stack)
{
    return Registers.PB == 0 &&
        ((Registers.PCw >= 0x8215 && Registers.PCw <= 0x8218 && Registers.S.W == stack) ||
         (Registers.PCw == 0x8150 && Registers.S.W + 4u == stack));
}

static bool wiizvCampWait(unsigned stack)
{
    const auto* ram=Memory.RAM;
    return ram[0xb7]>=1 && ram[0xb7]<=8 && stack>=0x1f80 && stack<=0x1fd8 &&
        ram[0x1fdd]==0x43 && ram[0x1fde]==0xa8 && ram[0x1fdf]==4;
}

extern "C" WIIZV_EXPORT bool wiizv_can_leave_camp()
{
    const unsigned stack=Memory.RAM[0x1a] | (Memory.RAM[0x1b]<<8);
    return Memory.RAM[0xdb]>=1 && Memory.RAM[0xdb]<=6 && wiizvInputWait(stack) && wiizvCampWait(stack);
}

static bool wiizvEventWait(unsigned waitStack)
{
    if (Memory.RAM[0x1fde] != 0xc1 || Memory.RAM[0x1fdf] != 0x80)
        return false;
    // 探索のマスイベントから呼ばれた選択肢、または直接のメッセージ待ち。
    return (waitStack == 0x1fd1 && Memory.RAM[0x1fd6] == 0x86 &&
        Memory.RAM[0x1fd7] == 0x9d && Memory.RAM[0x1fd8] == 0 &&
        Memory.RAM[0x1fd9] == 0x47 && Memory.RAM[0x1fda] == 0x9d && Memory.RAM[0x1fdd] == 5) ||
        (waitStack == 0x1fd6 && Memory.RAM[0x1fdd] == 5);
}

extern "C" WIIZV_EXPORT bool wiizv_can_move()
{
    if (Registers.PB != 0 || Memory.RAM[0xdb] == 0 || Memory.RAM[0xdb] > 6 ||
        Memory.RAM[0xb7] < 1 || Memory.RAM[0xb7] > 8)
        return false;
    const unsigned waitStack = Memory.RAM[0x1a] | (Memory.RAM[0x1b] << 8);
    const bool exploring = waitStack == 0x1fd8 && Memory.RAM[0x1fdd] == 0x12 &&
        Memory.RAM[0x1fde] == 0x81 && Memory.RAM[0x1fdf] == 5;
    return wiizvInputWait(waitStack) && (exploring || wiizvEventWait(waitStack));
}

extern "C" WIIZV_EXPORT bool wiizv_request_move(int x, int y, unsigned floor)
{
    if (!wiizv_can_move() || x < -128 || x > 127 || y < -128 || y > 127 || floor < 1 || floor > 8)
        return false;
    wiizvMoveX = static_cast<uint8>(x);
    wiizvMoveY = static_cast<uint8>(y);
    wiizvMoveFloor = static_cast<uint8>(floor);
    wiizvMovePending = true;
    wiizvMoveStatus = 1;
    return true;
}

extern "C" WIIZV_EXPORT void wiizv_cancel_move()
{
    wiizvMovePending = false;
    wiizvMoveStatus = 0;
}

extern "C" WIIZV_EXPORT unsigned wiizv_move_status() { return wiizvMoveStatus; }

static inline void wiizvMovementHook()
{
    if(wizardry123MoveStatus)wizardry123MovementHook();
    if (wiizvMoveStatus == 3 && Registers.PB == 5 && Registers.PCw == 0x809f)
        wiizvMoveStatus = 2;
    if (!wiizvMovePending) return;
    const unsigned waitStack = Memory.RAM[0x1a] | (Memory.RAM[0x1b] << 8);
    const bool eventReturn = Registers.PB == 0 && Registers.PCw == 0x81f5 &&
        Registers.S.W == waitStack + 4 && wiizvEventWait(waitStack) &&
        Registers.DB == 0 && Registers.D.W == 0 && CheckMemory() && !CheckIndex();
    if (wiizvMovePending && ((Registers.PB == 5 && Registers.PCw == 0x8113) || eventReturn))
    {
        wiizvMovePending = false;
        wiizvMoveStatus = 3;
        Memory.RAM[0xf0] = wiizvMoveX;
        Memory.RAM[0xf1] = wiizvMoveY;
        Memory.RAM[0xf2] = wiizvMoveFloor;
        if (eventReturn)
        {
            // NMI待ちがレジスタを戻した後にイベントを抜け、既存処理で確認表示を消す。
            Registers.S.W = 0x1fdc;
            Memory.RAM[0x1fdd] = 0xa3;
            Memory.RAM[0x1fde] = 0xad;
            Memory.RAM[0x1fdf] = 5;
            S9xSetPCBase(0x008fe7);
        }
        else S9xSetPCBase(0x05ada4);
    }
}

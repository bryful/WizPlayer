#pragma once

#include <array>

// 倍速中の方向入力を、実時間の押下状態からエミュレーションの各フレームへ割り当てる。
// 短押しは1回の入力にとどめ、長押しと歩行中は押し続けた状態で渡す。
class TurboDirections {
    static constexpr unsigned firstBit=4;
    static constexpr unsigned holdDelay=12; // 長押しと判定するまでの実フレーム数
    static constexpr unsigned moveGrace=4;  // 移動確認後に押下を保つエミュレーションフレーム数
    std::array<unsigned,4> heldTicks{};
    std::array<unsigned,4> pressFrames{};
    std::array<unsigned,4> tapFrames{};
    unsigned moveFrames=0;
    unsigned held=0;
public:
    static constexpr unsigned mask=0xf0;
    void reset(){*this={};}
    // 実フレームごとに一度呼ぶ。minimumは離しても残すフレーム数、
    // tapは押している間だけ渡すフレーム数で、原作のリピート開始より短くする。
    void begin(unsigned buttons,unsigned minimum,unsigned tap) {
        const unsigned current=buttons&mask,pressed=current&~held;
        if(current!=held)moveFrames=0;
        for(unsigned i=0;i<heldTicks.size();++i) {
            const unsigned bit=1u<<(i+firstBit);
            if(!(current&bit)) {
                heldTicks[i]=0;
                // 新しい方向へ切り替えたら、前の方向は残さない。
                if(pressed)pressFrames[i]=0;
            } else {
                if(pressed&bit){pressFrames[i]=minimum;tapFrames[i]=tap;}
                if(heldTicks[i]<=holdDelay)++heldTicks[i];
            }
        }
        held=current;
    }
    // エミュレーションの1フレームで渡す方向を返す。
    unsigned next(bool continuous=false) {
        unsigned result=0;
        const bool moving=moveFrames!=0;
        if(moving)--moveFrames;
        for(unsigned i=0;i<heldTicks.size();++i) {
            const unsigned bit=1u<<(i+firstBit);
            if(pressFrames[i]){--pressFrames[i];result|=bit;}
            const bool tapping=tapFrames[i]!=0;
            if(tapping)--tapFrames[i];
            if((held&bit)&&(continuous||moving||tapping||heldTicks[i]>holdDelay))result|=bit;
        }
        return result;
    }
    // 画面のスクロールを確認したフレームで呼ぶ。
    void moved(){if(held)moveFrames=moveGrace;}
};

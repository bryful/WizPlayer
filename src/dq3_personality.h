#pragma once

#include "game_support.h"

class Dq3Personality {
public:
    inline static constexpr const wchar_t* names[]={
        L"ふつう",L"ごうけつ",L"ちからじまん",L"らんぼうもの",L"おおぐらい",
        L"おとこまさり",L"おてんば",L"ねっけつかん",L"タフガイ",L"てつじん",
        L"がんこもの",L"くろうにん",L"がんばりや",L"まけずぎらい",L"いのちしらず",
        L"むっつりスケベ",L"でんこうせっか",L"すばしっこい",L"おっちょこちょい",L"ぬけめがない",
        L"うっかりもの",L"いっぴきおおかみ",L"わがまま",L"みえっぱり",L"きれもの",
        L"ずのうめいせき",L"あたまでっかち",L"ロマンチスト",L"おせっかい",L"さびしがりや",
        L"いくじなし",L"あまえんぼう",L"おちょうしもの",L"なきむし",L"なまけもの",
        L"ひねくれもの",L"ひっこみじあん",L"しょうじきもの",L"せけんしらず",L"のんきもの",
        L"やさしいひと",L"しあわせもの",L"ラッキーマン",L"おじょうさま",L"セクシーギャル"
    };
    static constexpr int count=sizeof(names)/sizeof(names[0]);
    using Pixels=std::array<gambatte::video_pixel_t,160*144>;
    using Sound=std::array<gambatte::uint_least32_t,40000>;
    enum class Progress { Idle, Running, Complete, Failed };

private:
    struct Input : gambatte::InputGetter {
        unsigned held=0;
        unsigned operator()() override {return held;}
    };
    struct Step {
        unsigned key, heldFrames, waitFrames, repeat;
    };
    enum Key { Wait=0, A=1, Right=16, Left=32, Up=64, Down=128 };
    inline static constexpr Step route[]={
        // Forest and ascent to the waterfall.
        {Wait,0,90,1},{A,1,90,2},{Up,100,100,1},{A,2,130,20},
        {Left,60,90,1},{Right,12,0,1},{Up,45,90,1},{Right,22,0,1},
        {Up,45,90,1},{Left,20,0,1},{Up,50,90,1},{A,2,120,1},
        // Questionnaire, well and village event.
        {A,2,110,66},{A,2,100,1},{Right,120,90,1},{Up,120,90,1},
        {Left,120,90,1},{Down,120,90,1},{Right,32,30,1},{Up,180,100,1},
        {Right,24,0,1},{Up,180,100,1},{A,2,100,2},{Down,130,90,1},
        {Left,130,90,1},{Down,200,90,1},{Right,140,90,1},{Down,200,90,1},
        {A,2,120,1},{Right,12,0,1},{A,2,120,5},{Down,180,100,1},
        {Left,180,100,1},{Down,250,100,1},{Right,28,70,1},{Down,180,100,1},
        {Right,24,0,1},{Down,180,100,1},
        // Result, fade and birthday narration.
        {A,2,180,12},{A,2,145,10},{A,2,110,7},{Wait,0,600,1},{A,2,180,5}
    };
    static constexpr unsigned personality=0x55f;
    static constexpr unsigned messageSpeed=0x30f;
    static constexpr unsigned homeSong=10;
    static constexpr unsigned wakeFrames=180;
    bool supported_=false,enabled_=false,pending_=false;
    bool resultSeen_=false;
    unsigned homeFrames_=0,step_=0,iteration_=0,frame_=0,savedSpeed_=0;
    Input input_;
    std::unique_ptr<gambatte::GB> candidate_;
    Pixels candidatePixels_{};

    static unsigned char* ram(gambatte::GB& core){
        return static_cast<unsigned char*>(core.rambank0_ptr());
    }
    static int heroPersonality(gambatte::GB& core){
        const auto* data=ram(core);
        const unsigned level=data[0x561], name=data[0x55a];
        return (data[0x55e]&0x7f)==0&&level>=1&&level<=99&&name!=0&&name!=0xf0
            &&data[personality]<count?data[personality]:-1;
    }
    static bool trace(void* user,unsigned pc,unsigned,unsigned address,unsigned value){
        auto& self=*static_cast<Dq3Personality*>(user);
        auto& core=*self.candidate_;
        if(address==0xc55f&&pc==0x5487&&core.mappedRomByte(0x5484)==0xf0&&
           core.mappedRomByte(0x5486)==0x77&&ram(core)[0x558]==0){
            self.resultSeen_=true;
            ram(core)[personality]=0; // The original code recalculates stats immediately after this write.
            return false;
        }
        if(self.resultSeen_&&address==0xccd1&&pc==0x5e1a&&value==homeSong)
            self.homeFrames_=1;
        return true;
    }

public:
    void attach(const std::vector<char>& rom){
        cancel();
        supported_=false;
        const auto matches=[&](size_t offset,std::initializer_list<unsigned char> bytes){
            return offset+bytes.size()<=rom.size()&&std::equal(bytes.begin(),bytes.end(),
                reinterpret_cast<const unsigned char*>(rom.data()+offset));
        };
        supported_=matches(0x13f,{0x42,0x44,0x33,0x4a,0xc0})&&matches(0x14c,{0x00})&&
            matches(0x21406,{0xcd,0xd8,0x2e,0xb1,0x77,0x21,0x22,0x54,0x11,0xd8,0xc4})&&
            matches(0x21484,{0xf0,0xc9,0x77,0x21,0xa7,0x41,0x06,0x13,0xd7,0xc3,0xe7,0x2d})&&
            matches(0x4c1a7,{0xfa,0x58,0xc5,0xcd,0x82,0x17,0xe5,0x11,0x05,0x00,0x19});
    }
    bool supported() const{return supported_;}
    bool enabled() const{return supported_&&enabled_;}
    void enable(bool value){enabled_=value;if(!value)cancel();}
    void cancel(){pending_=false;candidate_.reset();}
    bool busy() const{return pending_||candidate_!=nullptr;}
    int current(gambatte::GB& core) const{return supported_&&!busy()?heroPersonality(core):-1;}
    bool set(gambatte::GB& core,int value) const{
        if(value<0||value>=count||current(core)<0)return false;
        ram(core)[personality]=static_cast<unsigned char>(value);
        return true;
    }
    void observe(gambatte::GB& core,unsigned pc,unsigned address,unsigned value){
        if(enabled()&&pc==0x540b&&address==0xc83d&&value==1&&
           core.mappedRomByte(0x5408)==0x2e&&core.mappedRomByte(0x540a)==0x77&&
           core.mappedRomByte(0x540c)==0x22)
            pending_=true;
    }
    Progress advance(gambatte::GB& core,const std::vector<char>& rom,Pixels& pixels,Sound& sound){
        if(pending_){
            pending_=false;
            try {
                auto candidate=loadCoreBytes(rom,&input_);
                std::vector<char> state(core.stateSize());
                core.saveState(state.data());
                if(!candidate->loadState(state.data(),state.size()))return Progress::Failed;
                savedSpeed_=ram(*candidate)[messageSpeed];
                ram(*candidate)[messageSpeed]=3; // Replay at the reference text speed.
                candidate_=std::move(candidate);
                candidate_->setWriteFilter(trace,this);
                resultSeen_=false;
                homeFrames_=step_=iteration_=frame_=0;
            }catch(const std::exception&){
                return Progress::Failed;
            }
        }
        if(!candidate_)return Progress::Idle;
        for(unsigned budget=0;budget<512&&step_<std::size(route);++budget){
            const auto& step=route[step_];
            input_.held=!homeFrames_&&frame_<step.heldFrames?step.key:0;
            unsigned samples=35112;
            candidate_->runFor(candidatePixels_.data(),160,sound.data(),sound.size(),samples);
            if(homeFrames_&&++homeFrames_>=wakeFrames){
                ram(*candidate_)[messageSpeed]=static_cast<unsigned char>(savedSpeed_);
                if(heroPersonality(*candidate_)!=0)break;
                std::vector<char> state(candidate_->stateSize());
                candidate_->saveState(state.data());
                if(!core.loadState(state.data(),state.size()))break;
                pixels=candidatePixels_;
                cancel();
                return Progress::Complete;
            }
            if(++frame_>=step.heldFrames+step.waitFrames){
                frame_=0;
                if(++iteration_==step.repeat){iteration_=0;++step_;}
            }
        }
        if(step_<std::size(route)&&homeFrames_<wakeFrames)return Progress::Running;
        cancel();
        return Progress::Failed;
    }
};

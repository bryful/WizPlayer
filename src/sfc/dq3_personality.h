#pragma once

namespace sfcDq3 {
inline constexpr const wchar_t* personalityNames[]{
    L"",L"ちからじまん",L"ごうけつ",L"らんぼうもの",
    L"おとこまさり",L"おおぐらい",L"ねっけつかん",L"おてんば",
    L"いのちしらず",L"むっつりスケベ",L"おっちょこちょい",L"まけずぎらい",
    L"のんきもの",L"せけんしらず",L"がんこもの",L"おじょうさま",
    L"しょうじきもの",L"ふつう",L"でんこうせっか",L"すばしっこい",
    L"ぬけめがない",L"きれもの",L"ひねくれもの",L"みえっぱり",
    L"わがまま",L"なきむし",L"さびしがりや",L"タフガイ",
    L"てつじん",L"へこたれない",L"くろうにん",L"がんばりや",
    L"おせっかい",L"なまけもの",L"ずのうめいせき",L"あたまでっかち",
    L"ロマンチスト",L"あまえんぼう",L"ラッキーマン",L"しあわせもの",
    L"うっかりもの",L"いっぴきおおかみ",L"いくじなし",L"おちょうしもの",
    L"ひっこみじあん",L"やさしいひと",L"セクシーギャル"
};
inline constexpr int personalityCount=sizeof(personalityNames)/sizeof(personalityNames[0])-1;
}

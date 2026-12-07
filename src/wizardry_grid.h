#pragma once

#include <algorithm>
#include <cstdint>
#include "map_direction.h"

template<class Pixel,class Explored>
void renderWizardryGrid(const uint8_t* walls,Explored explored,unsigned position,
                        unsigned floor,unsigned targetX,unsigned targetY,
                        Pixel* frame,int width,int height) {
    std::fill_n(frame,width*height,static_cast<Pixel>(0xff080c12u));
    constexpr int cell=10;
    const int left=(width-20*cell)/2,top=std::min(20,height-20*cell-1);
    constexpr auto wallColor=static_cast<Pixel>(0xffe0e6eeu);
    if(left<0||top<0||left+20*cell>=width)return;
    for(int y=0;y<20;++y)for(int x=0;x<20;++x) {
        if(explored(x,y))
            for(int row=0;row<cell;++row)
                std::fill_n(frame+(top+(19-y)*cell+row)*width+left+x*cell,cell,0xff315e49u);
    }
    auto edge=[&](int x,int y,int dx,int dy,unsigned wall) {
        if(!wall)return;
        for(int i=0;i<=cell;++i) {
            if(wall==2&&i>2&&i<8)continue;
            frame[(y+dy*i)*width+x+dx*i]=wallColor;
        }
    };
    for(int y=0;y<20;++y)for(int x=0;x<20;++x) {
        const int px=left+x*cell,py=top+(19-y)*cell;
        const unsigned wall=walls[y*20+x];
        edge(px,py,1,0,wall&3);
        edge(px+cell,py,0,1,(wall>>2)&3);
        edge(px,py+cell,1,0,(wall>>4)&3);
        edge(px,py,0,1,(wall>>6)&3);
    }
    const unsigned playerX=position&255,playerY=(position>>8)&255;
    if(((position>>16)&255)==floor&&playerX<20&&playerY<20) {
        const int px=left+playerX*cell,py=top+(19-playerY)*cell;
        drawMapDirection(px+5,py+5,3,position>>24,[&](int x,int y) {
            frame[y*width+x]=static_cast<Pixel>(0xfff46b64u);
        });
    }
    const int px=left+targetX*cell,py=top+(19-targetY)*cell;
    for(int i=1;i<cell;++i) {
        constexpr auto cursor=static_cast<Pixel>(0xffffdd5au);
        frame[(py+1)*width+px+i]=cursor;
        frame[(py+cell-1)*width+px+i]=cursor;
        frame[(py+i)*width+px+1]=cursor;
        frame[(py+i)*width+px+cell-1]=cursor;
    }
}

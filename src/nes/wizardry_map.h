#pragma once

#include "wizardry.h"
#include "../wizardry_grid.h"
#include <array>

template<class Pixel>
void renderNesMap(WiizCore* core,const WizardryFeatures& wizardry,
                  unsigned floor,unsigned targetX,unsigned targetY,std::array<Pixel,256*240>& frame) {
    const auto* explored=wiiz_core_map_explored(core);
    renderWizardryGrid(wizardry.floors[floor-1].walls.data(),[=](int x,int y) {
        const unsigned i=(floor-1)*400+y*20+x;
        return (explored[i/8]&(1u<<(i%8)))!=0;
    },wiiz_core_map_position(core),floor,targetX,targetY,frame.data(),256,240);
}

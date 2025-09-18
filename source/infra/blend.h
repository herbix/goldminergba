#ifndef _INFRA_BLEND_H_
#define _INFRA_BLEND_H_

#include <tonc.h>

class BlendController {
    public:
        void blend_black(u16 layers, u8 weight) {
            REG_BLDCNT = BLD_BLACK | BLD_TOP(layers);
            REG_BLDY = weight;
        }
        void blend_white(u16 layers, u8 weight) {
            REG_BLDCNT = BLD_WHITE | BLD_TOP(layers);
            REG_BLDY = weight;
        }
        void blend_alpha(u16 top_layers, u16 bottom_layers, u8 top_alpha) {
            REG_BLDCNT = BLD_STD | BLD_TOP(top_layers) | BLD_BOT(bottom_layers);
            REG_BLDALPHA = BLD_EVA(top_alpha) | BLD_EVB(16 - top_alpha);
        }
        void blend_off() {
            REG_BLDCNT = BLD_OFF;
            REG_BLDY = 0;
            REG_BLDALPHA = 0;
        }
};

extern BlendController blend_controller;

#endif
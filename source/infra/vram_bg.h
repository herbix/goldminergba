#ifndef _INFRA_VRAM_BG_H_
#define _INFRA_VRAM_BG_H_

#include <tonc.h>
#include "vram_screen_block.h"
#include "vram_surface.h"

class VramRegularBg {
    public:
        VramRegularBg(const u8 bg_id);
        void set_offset(s16 x, s16 y);
        void set_screen_block(VramScreenBlockRegular &screen_block, VramSurface &surface, u8 priority);
        void set_visible(bool visible);
    private:
        const u8 bg_id;
};

class VramAffineBg {
    public:
        VramAffineBg(const u8 bg_id);
        void set_screen_block(VramScreenBlockAffine &screen_block, VramSurface8Bpp &surface, u8 priority);
        void set_visible(bool visible);
    private:
        const u8 bg_id;
};

#endif
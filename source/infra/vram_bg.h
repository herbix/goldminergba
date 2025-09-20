#ifndef _INFRA_VRAM_BG_H_
#define _INFRA_VRAM_BG_H_

#include <tonc.h>
#include "vram_screen_block.h"
#include "vram_surface.h"
#include "math.h"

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
        void set_offset(Fixed x, Fixed y);
        void set_offset(Vector2 screen, Vector2 bg);
        void set_affine(Matrix22 &matrix);
        void set_screen_block(VramScreenBlockAffine &screen_block, VramSurface8Bpp &surface, u8 priority);
        void set_visible(bool visible);
    private:
        const u8 bg_id;
        Matrix22 affine_matrix;
};

#endif
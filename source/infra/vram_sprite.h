#ifndef _INFRA_VRAM_SPRITE_H_
#define _INFRA_VRAM_SPRITE_H_

#include <tonc.h>
#include <vector>
#include "vram_surface.h"

#ifndef CHAR_BLOCK_OBJ
#define CHAR_BLOCK_OBJ 4
#endif

class VramSprite {
    public:
        VramSprite(OBJ_ATTR *attr);
    protected:
        OBJ_ATTR *attr;
};

class VramSpriteRegular : public VramSprite {
    public:
        VramSpriteRegular();
        VramSpriteRegular(OBJ_ATTR *attr);
        void set_position(s16 x, s16 y);
        void set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority, bool flip_x = false, bool flip_y = false);
        void set_priority(u8 priority);
        void show();
        void hide();
};

class VramSpriteManager {
    public:
        static VramSpriteManager& get_instance();
        VramSpriteManager();
        void reset();
        VramSpriteRegular allocate_regular();
    private:
        s16 sprite_id;
        s8 affine_id;
        OBJ_AFFINE dummy_affine;
        friend class VramSpriteRegular;
};

extern VramSpriteManager& vram_sprite_manager;

#endif
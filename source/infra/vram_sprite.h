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
        void set_visible(bool visible);
        void set_flip(bool flip_x, bool flip_y);
};

class AffineMatrix {
    public:
        AffineMatrix();
        void apply(OBJ_AFFINE &affine) const;
        void reset();
        void scale(FIXED x, FIXED y);
        void rotate(FIXED angle);
    private:
        s16 pa, pb, pc, pd;
};

class VramSpriteAffine : public VramSprite {
    public:
        VramSpriteAffine();
        VramSpriteAffine(OBJ_ATTR *attr, OBJ_AFFINE *affine);
        void set_position(s16 x, s16 y);
        void set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_affine_matrix(const AffineMatrix &matrix);
    private:
        OBJ_AFFINE *affine;
        friend class VramSpriteManager;
};

class VramSpriteManager {
    public:
        static VramSpriteManager& get_instance();
        VramSpriteManager();
        void reset();
        VramSpriteRegular allocate_regular();
        VramSpriteAffine allocate_affine(OBJ_AFFINE *affine_matrix = nullptr);
        OBJ_AFFINE* allocate_affine_matrix();
    private:
        s16 sprite_id;
        s8 affine_id;
        OBJ_AFFINE dummy_affine;
        friend class VramSpriteRegular;
        friend class VramSpriteAffine;
};

extern VramSpriteManager& vram_sprite_manager;

#endif
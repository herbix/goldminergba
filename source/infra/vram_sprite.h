#ifndef _INFRA_VRAM_SPRITE_H_
#define _INFRA_VRAM_SPRITE_H_

#include <tonc.h>
#include <vector>
#include <memory>
#include "vram_surface.h"

#ifndef CHAR_BLOCK_OBJ
#define CHAR_BLOCK_OBJ 4
#endif

class VramSprite {
    public:
        VramSprite(OBJ_ATTR *attr);
        u8 get_id();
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
        void set_palette(u8 palette);
        void set_flip(bool flip_x, bool flip_y);
};

class ObjAffineHolder {
    public:
        ObjAffineHolder(u8 id) : id(id) {}
        ~ObjAffineHolder();
        OBJ_AFFINE& affine() const;
        const u8 id;
        static const std::shared_ptr<ObjAffineHolder> empty;
};

typedef std::shared_ptr<ObjAffineHolder> ObjAffine;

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
        VramSpriteAffine(OBJ_ATTR *attr, ObjAffine &affine);
        void set_position(s16 x, s16 y);
        void set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority);
        void set_priority(u8 priority);
        void set_visible(bool visible);
        void set_palette(u8 palette);
        void set_affine_matrix(const AffineMatrix &matrix);
    private:
        ObjAffine affine;
        friend class VramSpriteManager;
};

class VramSpriteManager {
    public:
        VramSpriteManager();
        void reset();
        void reset_sprites();
        VramSpriteRegular allocate_regular();
        VramSpriteAffine allocate_affine(ObjAffine affine_matrix = nullptr);
        ObjAffine allocate_affine_matrix();
        void deallocate_affine_matrix(u8 id);
        void deallocate_sprite(u8 id);
    private:
        s16 sprite_id;
        OBJ_AFFINE dummy_affine;
        u32 affine_bitmap;
        u32 sprite_bitmap[4];
        friend class VramSprite;
        friend class VramSpriteRegular;
        friend class VramSpriteAffine;
        friend class ObjAffineHolder;
};

extern VramSpriteManager vram_sprite_manager;

inline u8 VramSprite::get_id() {
    return attr == (OBJ_ATTR*)&vram_sprite_manager.dummy_affine ? -1 : (attr - obj_mem);
}

inline ObjAffineHolder::~ObjAffineHolder() {
    vram_sprite_manager.deallocate_affine_matrix(id);
}

inline OBJ_AFFINE& ObjAffineHolder::affine() const {
    return id < 32 ? obj_aff_mem[id] : vram_sprite_manager.dummy_affine;
}

#endif
#ifndef _INFRA_VRAM_SPRITE_H_
#define _INFRA_VRAM_SPRITE_H_

#include <tonc.h>
#include <vector>
#include <memory>
#include "vram_surface.h"
#include "math.h"

#ifndef CHAR_BLOCK_OBJ
#define CHAR_BLOCK_OBJ 4
#endif

class VramSprite {
    public:
        VramSprite(OBJ_ATTR *attr): attr(attr) {}
        u8 get_id();
        void set_priority(u8 priority) { attr->attr2 = (attr->attr2 & ~ATTR2_PRIO_MASK) | ATTR2_PRIO(priority); }
        void set_palette(u8 palette) { attr->attr2 = (attr->attr2 & ~ATTR2_PALBANK_MASK) | ATTR2_PALBANK(palette); }
    protected:
        OBJ_ATTR *attr;
};

class VramSpriteRegular : public VramSprite {
    public:
        VramSpriteRegular();
        VramSpriteRegular(OBJ_ATTR *attr): VramSprite(attr) {}
        void set_position(s16 x, s16 y);
        void set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority, bool flip_x = false, bool flip_y = false);
        void set_visible(bool visible);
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

class VramSpriteAffine : public VramSprite {
    public:
        VramSpriteAffine();
        VramSpriteAffine(OBJ_ATTR *attr, ObjAffine &affine): VramSprite(attr), affine(affine) {}
        void set_position(s16 x, s16 y);
        void set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority);
        void set_visible(bool visible);
        void set_affine_matrix(const Matrix22 &matrix) {
            OBJ_AFFINE &affine = this->affine->affine();
            affine.pa = matrix.pa.get_value();
            affine.pb = matrix.pb.get_value();
            affine.pc = matrix.pc.get_value();
            affine.pd = matrix.pd.get_value();
        };
        ObjAffine get_affine() { return affine; }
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

inline VramSpriteRegular::VramSpriteRegular() : VramSprite((OBJ_ATTR*)&vram_sprite_manager.dummy_affine) {
}

inline void VramSpriteRegular::set_position(s16 x, s16 y) {
    attr->attr0 = ATTR0_Y(y & ATTR0_Y_MASK) | (attr->attr0 & ~ATTR0_Y_MASK);
    attr->attr1 = ATTR1_X(x & ATTR1_X_MASK) | (attr->attr1 & ~ATTR1_X_MASK);
}

inline void VramSpriteRegular::set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority, bool flip_x, bool flip_y) {
    if (surface.char_block_id != CHAR_BLOCK_OBJ) {
        return;
    }

    attr->attr0 = (attr->attr0 & ~(ATTR0_SHAPE_MASK | ATTR0_8BPP)) | shape | (surface.bpp8 ? ATTR0_8BPP : ATTR0_4BPP);
    attr->attr1 = (attr->attr1 & ATTR1_X_MASK) | size | (flip_x ? ATTR1_HFLIP : 0) | (flip_y ? ATTR1_VFLIP : 0);
    attr->attr2 = ATTR2_ID((surface.base_index + surface_offset) & ATTR2_ID_MASK) | ATTR2_PALBANK(palette) | ATTR2_PRIO(priority);
}

inline void VramSpriteRegular::set_visible(bool visible) {
    attr->attr0 = visible ? (attr->attr0 & ~ATTR0_HIDE) : (attr->attr0 | ATTR0_HIDE);
}

inline void VramSpriteRegular::set_flip(bool flip_x, bool flip_y) {
    attr->attr1 &= ~(ATTR1_HFLIP | ATTR1_VFLIP);
    if (flip_x) {
        attr->attr1 |= ATTR1_HFLIP;
    }
    if (flip_y) {
        attr->attr1 |= ATTR1_VFLIP;
    }
}

inline VramSpriteAffine::VramSpriteAffine() : VramSprite((OBJ_ATTR*)&vram_sprite_manager.dummy_affine), affine(ObjAffineHolder::empty) {
}

inline void VramSpriteAffine::set_position(s16 x, s16 y) {
    const u8 *oam_size = oam_sizes[(attr->attr0 & ATTR0_SHAPE_MASK) >> ATTR0_SHAPE_SHIFT][(attr->attr1 & ATTR1_SIZE_MASK) >> ATTR1_SIZE_SHIFT];
    x -= oam_size[0] / 2;
    y -= oam_size[1] / 2;
    attr->attr0 = ATTR0_Y(y & ATTR0_Y_MASK) | (attr->attr0 & ~ATTR0_Y_MASK);
    attr->attr1 = ATTR1_X(x & ATTR1_X_MASK) | (attr->attr1 & ~ATTR1_X_MASK);
}

inline void VramSpriteAffine::set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority) {
    if (surface.char_block_id != CHAR_BLOCK_OBJ) {
        return;
    }

    attr->attr0 = (attr->attr0 & ~(ATTR0_SHAPE_MASK | ATTR0_8BPP)) | shape | (surface.bpp8 ? ATTR0_8BPP : ATTR0_4BPP);
    attr->attr1 = (attr->attr1 & (ATTR1_X_MASK | ATTR1_AFF_ID_MASK)) | size;
    attr->attr2 = ATTR2_ID((surface.base_index + surface_offset) & ATTR2_ID_MASK) | ATTR2_PALBANK(palette) | ATTR2_PRIO(priority);
}

inline void VramSpriteAffine::set_visible(bool visible) {
    attr->attr0 = visible ? ((attr->attr0 & ~ATTR0_AFF_DBL) | ATTR0_AFF_DBL) : ((attr->attr0 & ~ATTR0_AFF_DBL) | ATTR0_HIDE);
}

#endif
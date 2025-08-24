#include "vram_sprite.h"
 
VramSpriteManager &vram_sprite_manager = VramSpriteManager::get_instance();

VramSpriteManager& VramSpriteManager::get_instance() {
    static VramSpriteManager instance;
    return instance;
}

VramSpriteManager::VramSpriteManager() : sprite_id(128), affine_id(32) {
    reset();
}

void VramSpriteManager::reset() {
    sprite_id = 128;
    affine_id = 32;
    obj_hide_multi(obj_mem, 128);
}

VramSpriteRegular VramSpriteManager::allocate_regular() {
    if (sprite_id == 0) {
        return VramSpriteRegular();
    } else {
        OBJ_ATTR &attr = obj_mem[--sprite_id];
        attr.attr0 = ATTR0_HIDE;
        attr.attr1 = 0;
        attr.attr2 = 0;
        return VramSpriteRegular(&attr);
    }
}

VramSpriteAffine VramSpriteManager::allocate_affine(OBJ_AFFINE *affine_matrix) {
    if (sprite_id == 0 || (affine_id == 0 && affine_matrix == nullptr)) {
        return VramSpriteAffine();
    } else {
        OBJ_ATTR &attr = obj_mem[--sprite_id];
        OBJ_AFFINE *affine = affine_matrix == nullptr ? allocate_affine_matrix() : affine_matrix;
        attr.attr0 = ATTR0_HIDE;
        attr.attr1 = ATTR1_AFF_ID(affine_id);
        attr.attr2 = 0;
        return VramSpriteAffine(&attr, affine);
    }
}

OBJ_AFFINE* VramSpriteManager::allocate_affine_matrix() {
    if (affine_id == 0) {
        return &dummy_affine;
    }
    OBJ_AFFINE &affine = obj_aff_mem[--affine_id];
    affine.pa = 1 << 8;
    affine.pb = 0;
    affine.pc = 0;
    affine.pd = 1 << 8;
    return &affine;
}

VramSprite::VramSprite(OBJ_ATTR *attr) : attr(attr) {
}

VramSpriteRegular::VramSpriteRegular(OBJ_ATTR *attr) : VramSprite(attr) {
}

VramSpriteRegular::VramSpriteRegular() : VramSprite((OBJ_ATTR*)&vram_sprite_manager.dummy_affine) {
}

void VramSpriteRegular::set_position(s16 x, s16 y) {
    attr->attr0 = ATTR0_Y(y & ATTR0_Y_MASK) | (attr->attr0 & ~ATTR0_Y_MASK);
    attr->attr1 = ATTR1_X(x & ATTR1_X_MASK) | (attr->attr1 & ~ATTR1_X_MASK);
}

void VramSpriteRegular::set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority, bool flip_x, bool flip_y) {
    if (surface.char_block_id != CHAR_BLOCK_OBJ) {
        return;
    }

    attr->attr0 = (attr->attr0 & ~(ATTR0_SHAPE_MASK | ATTR0_8BPP)) | shape | (surface.bpp8 ? ATTR0_8BPP : ATTR0_4BPP);
    attr->attr1 = (attr->attr1 & ATTR1_X_MASK) | size | (flip_x ? ATTR1_HFLIP : 0) | (flip_y ? ATTR1_VFLIP : 0);
    attr->attr2 = ATTR2_ID((surface.base_index + surface_offset) & ATTR2_ID_MASK) | ATTR2_PALBANK(palette) | ATTR2_PRIO(priority);
}

void VramSpriteRegular::set_priority(u8 priority) {
    attr->attr2 = (attr->attr2 & ~ATTR2_PRIO_MASK) | ATTR2_PRIO(priority);
}

void VramSpriteRegular::set_visible(bool visible) {
    attr->attr0 = visible ? (attr->attr0 & ~ATTR0_HIDE) : (attr->attr0 | ATTR0_HIDE);
}

void VramSpriteRegular::set_flip(bool flip_x, bool flip_y) {
    attr->attr1 &= ~(ATTR1_HFLIP | ATTR1_VFLIP);
    if (flip_x) {
        attr->attr1 |= ATTR1_HFLIP;
    }
    if (flip_y) {
        attr->attr1 |= ATTR1_VFLIP;
    }
}

VramSpriteAffine::VramSpriteAffine(OBJ_ATTR *attr, OBJ_AFFINE *affine) : VramSprite(attr), affine(affine) {
}

VramSpriteAffine::VramSpriteAffine() : VramSprite((OBJ_ATTR*)&vram_sprite_manager.dummy_affine), affine(&vram_sprite_manager.dummy_affine) {
}

void VramSpriteAffine::set_position(s16 x, s16 y) {
    const u8 *oam_size = oam_sizes[(attr->attr0 & ATTR0_SHAPE_MASK) >> ATTR0_SHAPE_SHIFT][(attr->attr1 & ATTR1_SIZE_MASK) >> ATTR1_SIZE_SHIFT];
    x -= oam_size[0] / 2;
    y -= oam_size[1] / 2;
    attr->attr0 = ATTR0_Y(y & ATTR0_Y_MASK) | (attr->attr0 & ~ATTR0_Y_MASK);
    attr->attr1 = ATTR1_X(x & ATTR1_X_MASK) | (attr->attr1 & ~ATTR1_X_MASK);
}

void VramSpriteAffine::set_image(VramSurface &surface, u16 shape, u16 size, u16 surface_offset, u8 palette, u8 priority) {
    if (surface.char_block_id != CHAR_BLOCK_OBJ) {
        return;
    }

    attr->attr0 = (attr->attr0 & ~(ATTR0_SHAPE_MASK | ATTR0_8BPP)) | shape | (surface.bpp8 ? ATTR0_8BPP : ATTR0_4BPP);
    attr->attr1 = (attr->attr1 & (ATTR1_X_MASK | ATTR1_AFF_ID_MASK)) | size;
    attr->attr2 = ATTR2_ID((surface.base_index + surface_offset) & ATTR2_ID_MASK) | ATTR2_PALBANK(palette) | ATTR2_PRIO(priority);
}

void VramSpriteAffine::set_priority(u8 priority) {
    attr->attr2 = (attr->attr2 & ~ATTR2_PRIO_MASK) | ATTR2_PRIO(priority);
}

void VramSpriteAffine::set_visible(bool visible) {
    attr->attr0 = visible ? ((attr->attr0 & ~ATTR0_AFF_DBL) | ATTR0_AFF_DBL) : ((attr->attr0 & ~ATTR0_AFF_DBL) | ATTR0_HIDE);
}

void VramSpriteAffine::set_affine_matrix(const AffineMatrix &matrix) {
    matrix.apply(*affine);
}

AffineMatrix::AffineMatrix() : pa(1 << 8), pb(0), pc(0), pd(1 << 8) {
}

void AffineMatrix::apply(OBJ_AFFINE &affine) const {
    affine.pa = pa;
    affine.pb = pb;
    affine.pc = pc;
    affine.pd = pd;
}

void AffineMatrix::reset() {
    pa = 1 << 8;
    pb = 0;
    pc = 0;
    pd = 1 << 8;
}

void AffineMatrix::scale(FIXED x, FIXED y) {
    pa = fxdiv(pa, x);
    pb = fxdiv(pb, y);
    pc = fxdiv(pc, x);
    pd = fxdiv(pd, y);
}

void AffineMatrix::rotate(FIXED angle) {
    // 182 = ((1 << 8) / 360) << 8
    s16 sin_a = lu_sin(fxmul(angle, 182)) >> 4;
    s16 cos_a = lu_cos(fxmul(angle, 182)) >> 4;
    s16 new_pa = fxmul(pa, cos_a) + fxmul(pb, sin_a);
    s16 new_pb = -fxmul(pa, sin_a) + fxmul(pb, cos_a);
    s16 new_pc = fxmul(pc, cos_a) + fxmul(pd, sin_a);
    s16 new_pd = -fxmul(pc, sin_a) + fxmul(pd, cos_a);
    pa = new_pa;
    pb = new_pb;
    pc = new_pc;
    pd = new_pd;
}

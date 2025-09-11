#include "vram_sprite.h"
 
VramSpriteManager vram_sprite_manager;
const ObjAffine ObjAffineHolder::empty(std::make_shared<ObjAffineHolder>(-1));

VramSpriteManager::VramSpriteManager() : sprite_id(128), affine_bitmap(0xFFFFFFFF), sprite_bitmap{0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF} {
    reset();
}

void VramSpriteManager::reset() {
    affine_bitmap = 0xFFFFFFFF;
    reset_sprites();
}

void VramSpriteManager::reset_sprites() {
    obj_hide_multi(obj_mem, 128);
    sprite_id = 128;
    sprite_bitmap[0] = 0xFFFFFFFF;
    sprite_bitmap[1] = 0xFFFFFFFF;
    sprite_bitmap[2] = 0xFFFFFFFF;
    sprite_bitmap[3] = 0xFFFFFFFF;
}

VramSpriteRegular VramSpriteManager::allocate_regular() {
    if (sprite_id == 0) {
        return VramSpriteRegular();
    } else {
        OBJ_ATTR &attr = obj_mem[--sprite_id];
        attr.attr0 = ATTR0_HIDE;
        attr.attr1 = 0;
        attr.attr2 = 0;
        sprite_bitmap[sprite_id / 32] &= ~(1 << (sprite_id % 32));
        return VramSpriteRegular(&attr);
    }
}

VramSpriteAffine VramSpriteManager::allocate_affine(ObjAffine affine) {
    if (sprite_id == 0 || (affine == nullptr && affine_bitmap == 0)) {
        return VramSpriteAffine();
    } else {
        if (affine == nullptr) {
            affine = allocate_affine_matrix();
        }
        OBJ_ATTR &attr = obj_mem[--sprite_id];
        attr.attr0 = ATTR0_HIDE;
        attr.attr1 = ATTR1_AFF_ID(affine->id);
        attr.attr2 = 0;
        sprite_bitmap[sprite_id / 32] &= ~(1 << (sprite_id % 32));
        return VramSpriteAffine(&attr, affine);
    }
}

ObjAffine VramSpriteManager::allocate_affine_matrix() {
    if (affine_bitmap == 0) {
        return ObjAffineHolder::empty;
    }
    int affine_id = __builtin_ffsl(affine_bitmap) - 1;
    affine_bitmap &= ~(1 << affine_id);
    OBJ_AFFINE &affine = obj_aff_mem[affine_id];
    affine.pa = 1 << 8;
    affine.pb = 0;
    affine.pc = 0;
    affine.pd = 1 << 8;
    return std::make_shared<ObjAffineHolder>(affine_id);
}

void VramSpriteManager::deallocate_affine_matrix(u8 id) {
    if (id < 32) {
        affine_bitmap |= (1 << id);
    }
}

void VramSpriteManager::deallocate_sprite(u8 id) {
    if (id >= 128) {
        return;
    }

    obj_mem[id].attr0 = ATTR0_HIDE;
    sprite_bitmap[id / 32] |= (1 << (id % 32));
    while (sprite_id < 128 && (sprite_bitmap[sprite_id / 32] & (1 << (sprite_id % 32))) != 0) {
        sprite_id++;
    }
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


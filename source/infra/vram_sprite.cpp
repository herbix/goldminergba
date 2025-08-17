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
        OBJ_ATTR &attr = oam_mem[--sprite_id];
        attr.attr0 = ATTR0_HIDE;
        attr.attr1 = 0;
        attr.attr2 = 0;
        return VramSpriteRegular(&attr);
    }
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

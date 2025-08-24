#include <tonc.h>
#include "sprite.h"
#include "vram_manager.h"
#include "debug.h"

bool Sprite::keep_vram_sprites = true;

struct sprite_size_info get_sprite_size_info(u16 width, u16 height) {
    if (width <= 8 && height <= 8) {
        return { .size = ATTR1_SIZE_8x8, .shape = ATTR0_SQUARE, .tile_width = 1, .tile_height = 1 };
    } else if (width <= 16 && height <= 8) {
        return { .size = ATTR1_SIZE_16x8, .shape = ATTR0_WIDE, .tile_width = 2, .tile_height = 1 };
    } else if (width <= 32 && height <= 8) {
        return { .size = ATTR1_SIZE_32x8, .shape = ATTR0_WIDE, .tile_width = 4, .tile_height = 1 };
    } else if (width <= 8 && height <= 16) {
        return { .size = ATTR1_SIZE_8x16, .shape = ATTR0_TALL, .tile_width = 1, .tile_height = 2 };
    } else if (width <= 8 && height <= 32) {
        return { .size = ATTR1_SIZE_8x32, .shape = ATTR0_TALL, .tile_width = 1, .tile_height = 4 };
    } else if (width <= 16 && height <= 16) {
        return { .size = ATTR1_SIZE_16x16, .shape = ATTR0_SQUARE, .tile_width = 2, .tile_height = 2 };
    } else if (width <= 32 && height <= 16) {
        return { .size = ATTR1_SIZE_32x16, .shape = ATTR0_WIDE, .tile_width = 4, .tile_height = 2 };
    } else if (width <= 16 && height <= 32) {
        return { .size = ATTR1_SIZE_16x32, .shape = ATTR0_TALL, .tile_width = 2, .tile_height = 4 };
    } else if (width <= 32 && height <= 32) {
        return { .size = ATTR1_SIZE_32x32, .shape = ATTR0_SQUARE, .tile_width = 4, .tile_height = 4 };
    } else if (width <= 64 && height <= 32) {
        return { .size = ATTR1_SIZE_64x32, .shape = ATTR0_WIDE, .tile_width = 8, .tile_height = 4 };
    } else if (width <= 32 && height <= 64) {
        return { .size = ATTR1_SIZE_32x64, .shape = ATTR0_TALL, .tile_width = 4, .tile_height = 8 };
    } else if (width <= 64 && height <= 64) {
        return { .size = ATTR1_SIZE_64x64, .shape = ATTR0_SQUARE, .tile_width = 8, .tile_height = 8 };
    } else {
        // larger than 64x64 is not supported
        return { .size = ATTR1_SIZE_64x64, .shape = ATTR0_SQUARE, .tile_width = 8, .tile_height = 8 };
    }
}

Sprite::Sprite(const Scene &scene, u16 width, u16 height, u8 palette)
    : Object(scene), sprite({ .size = {0, 0} }), x(0), y(0), palette(palette), priority(0), shared_surface(false) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, sas.tile_width, sas.tile_height);
    surface->clear();
    if (Sprite::keep_vram_sprites) {
        VramSpriteRegular spr = vram_sprite_manager.allocate_regular();
        spr.set_image(*surface, sas.shape, sas.size, 0, palette, priority);
        sprite = { .sprite = spr };
    } else {
        sprite = { .size = { .size = sas.size, .shape = sas.shape } };
    }
}

Sprite::Sprite(const Scene &scene, VramSurface &surface, u8 palette)
    : Object(scene), surface(&surface), sprite({ .size = {0, 0} }), x(0), y(0), palette(palette), priority(0), shared_surface(true) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    if (sas.tile_width != surface.tile_width || sas.tile_height != surface.tile_height) {
        nocash_printf("Warning: Sprite surface size (%u, %u) can't be used for sprites (%u, %u)\n",
                      surface.tile_width, surface.tile_height,
                      sas.tile_width, sas.tile_height);
    }
    if (Sprite::keep_vram_sprites) {
        VramSpriteRegular spr = vram_sprite_manager.allocate_regular();
        spr.set_image(surface, sas.shape, sas.size, 0, palette, priority);
        sprite = { .sprite = spr };
    } else {
        sprite = { .size = { .size = sas.size, .shape = sas.shape } };
    }
}

Sprite::~Sprite() {
    if (!shared_surface) {
        delete surface;
    }
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_visible(false);
    }
}

void Sprite::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
}

void Sprite::set_priority(u8 priority) {
    this->priority = priority;
}

void Sprite::set_image(const ImageData &img, u16 sx, u16 sy, u16 w, u16 h) {
    surface->clear();
    surface->draw_image(img, sx, sy, 0, 0, w, h);
}

void Sprite::set_visible(bool visible) {
    this->visible = visible;
}

void Sprite::set_flip(bool flip_x, bool flip_y) {
    this->flip_x = flip_x;
    this->flip_y = flip_y;
}

void Sprite::draw() {
    VramSpriteRegular spr;
    bool has_spr = true;
    if (!Sprite::keep_vram_sprites) {
        if (visible) {
            spr = vram_sprite_manager.allocate_regular();
            spr.set_image(*surface, sprite.size.shape, sprite.size.size, 0, palette, priority, flip_x, flip_y);
        } else {
            has_spr = false;
        }
    } else {
        spr = sprite.sprite;
        spr.set_priority(priority);
        spr.set_flip(flip_x, flip_y);
    }

    if (has_spr) {
        spr.set_position(x, y);
        spr.set_visible(visible);
    }
}

AffineSprite::AffineSprite(const Scene &scene, u16 width, u16 height, u8 palette, OBJ_AFFINE *affine_matrix)
    : Object(scene), sprite({ .size = {0, 0} }), x(0), y(0), palette(palette), priority(0), shared_surface(false) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, sas.tile_width, sas.tile_height);
    surface->clear();
    if (Sprite::keep_vram_sprites) {
        VramSpriteAffine spr = vram_sprite_manager.allocate_affine(affine_matrix);
        spr.set_image(*surface, sas.shape, sas.size, 0, palette, priority);
        sprite = { .sprite = spr };
    } else {
        sprite = { .size = { .size = sas.size, .shape = sas.shape, .allocated_affine_matrix = affine_matrix } };
    }
}

AffineSprite::AffineSprite(const Scene &scene, VramSurface &surface, u8 palette, OBJ_AFFINE *affine_matrix)
    : Object(scene), surface(&surface), sprite({ .size = {0, 0} }), x(0), y(0), palette(palette), priority(0), shared_surface(true) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    if (sas.tile_width != surface.tile_width || sas.tile_height != surface.tile_height) {
        nocash_printf("Warning: AffineSprite surface size (%u, %u) can't be used for sprites (%u, %u)\n",
                      surface.tile_width, surface.tile_height,
                      sas.tile_width, sas.tile_height);
    }
    if (Sprite::keep_vram_sprites) {
        VramSpriteAffine spr = vram_sprite_manager.allocate_affine(affine_matrix);
        spr.set_image(surface, sas.shape, sas.size, 0, palette, priority);
        sprite = { .sprite = spr };
    } else {
        sprite = { .size = { .size = sas.size, .shape = sas.shape, .allocated_affine_matrix = affine_matrix } };
    }
}

AffineSprite::~AffineSprite() {
    if (!shared_surface) {
        delete surface;
    }
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_visible(false);
    }
}

void AffineSprite::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
}

void AffineSprite::set_center_position(s16 x, s16 y) {
    set_position(x - surface->tile_width * VramSurface::TILE_SIZE / 2, y - surface->tile_height * VramSurface::TILE_SIZE / 2);
}

void AffineSprite::set_priority(u8 priority) {
    this->priority = priority;
}

void AffineSprite::set_image(const ImageData &img, u16 sx, u16 sy, u16 dx, u16 dy, u16 w, u16 h) {
    surface->clear();
    surface->draw_image(img, sx, sy, dx, dy, w, h);
}

void AffineSprite::set_visible(bool visible) {
    this->visible = visible;
}

void AffineSprite::set_affine_matrix(AffineMatrix &matrix) {
    affine_matrix = matrix;
}

void AffineSprite::draw() {
    VramSpriteAffine spr;
    bool has_spr = true;
    if (!Sprite::keep_vram_sprites) {
        if (visible) {
            spr = vram_sprite_manager.allocate_affine(sprite.size.allocated_affine_matrix);
            spr.set_image(*surface, sprite.size.shape, sprite.size.size, 0, palette, priority);
        } else {
            has_spr = false;
        }
    } else {
        spr = sprite.sprite;
        spr.set_priority(priority);
    }

    if (has_spr) {
        if (visible) {
            spr.set_affine_matrix(affine_matrix);
            spr.set_position(x, y);
        }
        spr.set_visible(visible);
    }
}

AnimSprite::AnimSprite(const Scene &scene, const AnimData &anim_data, std::vector<u8> palettes)
    : Container(scene), anim_data(anim_data), x(0), y(0), frame(0) {

    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimData::anim_layer_data &layer = anim_data.layers[i];
        add(new Sprite(scene, layer.width, layer.height, palettes[layer.palette]));
    }

    set_frame(0, true);
}

AnimSprite::~AnimSprite() {
    for (Object *obj : objects) {
        delete obj;
    }
    objects.clear();
}

void AnimSprite::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
    set_sprites_position();
}

void AnimSprite::set_frame(u16 frame, bool force_redraw) {
    if (frame >= anim_data.data.frame_num) {
        return;
    }
    if (!force_redraw && this->frame == frame) {
        return;
    }

    u16 old_frame = this->frame;
    this->frame = frame;

    const ImageData &img = anim_data.img_data;
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimData::anim_layer_frame_data &old_layer_frame = anim_data.get_layer_frame(i, old_frame);
        const AnimData::anim_layer_frame_data &layer_frame = anim_data.get_layer_frame(i, frame);
        Sprite *sprite = static_cast<Sprite*>(objects[i]);
        if (force_redraw || old_layer_frame.img_index != layer_frame.img_index) {
            const AnimData::anim_img_frame_data &img_frame = anim_data.img_frames[layer_frame.img_index];
            sprite->set_image(img, img_frame.x, img_frame.y, img_frame.width, img_frame.height);
        }
    }
    set_sprites_position();
}

void AnimSprite::set_priority(u8 priority) {
    for (Object *obj : objects) {
        Sprite *sprite = static_cast<Sprite*>(obj);
        sprite->set_priority(priority);
    }
}

void AnimSprite::set_visible(bool visible) {
    for (Object *obj : objects) {
        Sprite *sprite = static_cast<Sprite*>(obj);
        sprite->set_visible(visible);
    }
}

void AnimSprite::set_layer_visible(u16 layer, bool visible) {
    if (layer >= anim_data.data.layer_num) {
        return;
    }
    Sprite *sprite = static_cast<Sprite*>(objects[layer]);
    sprite->set_visible(visible);
}

void AnimSprite::set_flip(bool flip_x, bool flip_y) {
    this->flip_x = flip_x;
    this->flip_y = flip_y;
    for (Object *obj : objects) {
        Sprite *sprite = static_cast<Sprite*>(obj);
        sprite->set_flip(flip_x, flip_y);
    }
    set_sprites_position();
}

void AnimSprite::set_sprites_position() {
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        auto &layer_frame = anim_data.layer_frames[i * anim_data.data.frame_num + frame];
        Sprite *sprite = static_cast<Sprite*>(objects[i]);
        sprite->set_position(
            x + (flip_x ? anim_data.data.width - sprite->get_width() - layer_frame.x : layer_frame.x),
            y + (flip_y ? anim_data.data.height - sprite->get_height() - layer_frame.y : layer_frame.y));
    }
}

#include <tonc.h>
#include "sprite.h"
#include "vram_manager.h"
#include "debug.h"

bool Sprite::keep_vram_sprites = true;

struct size_and_shape {
    u16 size;
    u16 shape;
    u8 tile_width;
    u8 tile_height;
};

static struct size_and_shape get_minimal_size_and_shape(u16 width, u16 height) {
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
    const struct size_and_shape sas = get_minimal_size_and_shape(width, height);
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
    const struct size_and_shape sas = get_minimal_size_and_shape(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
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
}

void Sprite::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_position(x, y);
    }
}

void Sprite::set_priority(u8 priority) {
    this->priority = priority;
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_priority(priority);
    }
}

void Sprite::set_image(const ImageData &img, u16 sx, u16 sy, u16 w, u16 h) {
    surface->clear();
    surface->draw_image(img, sx, sy, 0, 0, w, h);
}

void Sprite::set_visible(bool visible) {
    this->visible = visible;
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_visible(visible);
    }
}

void Sprite::draw() {
    if (!Sprite::keep_vram_sprites && visible) {
        VramSpriteRegular spr = vram_sprite_manager.allocate_regular();
        spr.set_image(*surface, sprite.size.shape, sprite.size.size, 0, palette, priority);
        spr.set_position(x, y);
        spr.set_visible(true);
    }
}

AffineSprite::AffineSprite(const Scene &scene, u16 width, u16 height, u8 palette, OBJ_AFFINE *affine_matrix)
    : Object(scene), sprite({ .size = {0, 0} }), x(0), y(0), palette(palette), priority(0), shared_surface(false) {
    const struct size_and_shape sas = get_minimal_size_and_shape(width, height);
    surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, sas.tile_width, sas.tile_height);
    surface->clear();
    if (Sprite::keep_vram_sprites) {
        VramSpriteAffine spr = vram_sprite_manager.allocate_affine(affine_matrix);
        spr.set_image(*surface, sas.shape, sas.size, 0, palette, priority);
        sprite = { .sprite = spr };
    } else {
        sprite = { .size = { .size = sas.size, .shape = sas.shape, .affine_matrix = AffineMatrix(), .allocated_affine_matrix = affine_matrix } };
    }
}

AffineSprite::AffineSprite(const Scene &scene, VramSurface &surface, u8 palette, OBJ_AFFINE *affine_matrix)
    : Object(scene), surface(&surface), sprite({ .size = {0, 0} }), x(0), y(0), palette(palette), priority(0), shared_surface(true) {
    const struct size_and_shape sas = get_minimal_size_and_shape(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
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
        sprite = { .size = { .size = sas.size, .shape = sas.shape, .affine_matrix = AffineMatrix(), .allocated_affine_matrix = affine_matrix } };
    }
}

AffineSprite::~AffineSprite() {
    if (!shared_surface) {
        delete surface;
    }
}

void AffineSprite::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_position(x, y);
    }
}

void AffineSprite::set_center_position(s16 x, s16 y) {
    set_position(x - surface->tile_width * VramSurface::TILE_SIZE / 2, y - surface->tile_height * VramSurface::TILE_SIZE / 2);
}

void AffineSprite::set_priority(u8 priority) {
    this->priority = priority;
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_priority(priority);
    }
}

void AffineSprite::set_image(const ImageData &img, u16 sx, u16 sy, u16 dx, u16 dy, u16 w, u16 h) {
    surface->clear();
    surface->draw_image(img, sx, sy, dx, dy, w, h);
}

void AffineSprite::set_visible(bool visible) {
    this->visible = visible;
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_visible(visible);
    }
}
void AffineSprite::set_affine_matrix(AffineMatrix &matrix) {
    if (Sprite::keep_vram_sprites) {
        sprite.sprite.set_affine_matrix(matrix);
    } else {
        sprite.size.affine_matrix = matrix;
    }
}

void AffineSprite::draw() {
    if (!Sprite::keep_vram_sprites && visible) {
        VramSpriteAffine spr = vram_sprite_manager.allocate_affine(sprite.size.allocated_affine_matrix);
        spr.set_image(*surface, sprite.size.shape, sprite.size.size, 0, palette, priority);
        spr.set_position(x, y);
        spr.set_affine_matrix(sprite.size.affine_matrix);
        spr.set_visible(true);
    }
}

AnimSprite::AnimSprite(const Scene &scene, const AnimData &anim_data, std::vector<u8> palettes)
    : Container(scene), anim_data(anim_data), x(0), y(0), frame(0) {

    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimData::anim_layer_data &layer = anim_data.layers[i];
        Sprite *sprite = new Sprite(scene, layer.width, layer.height, palettes[layer.palette]);
        add(sprite);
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
    
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimData::anim_layer_frame_data &layer_frame = anim_data.layer_frames[i * anim_data.data.frame_num + frame];
        Sprite *sprite = static_cast<Sprite*>(objects[i]);
        sprite->set_position(x + layer_frame.x, y + layer_frame.y);
    }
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

        sprite->set_position(x + layer_frame.x, y + layer_frame.y);
    }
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

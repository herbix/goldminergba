#include <tonc.h>
#include "sprite.h"
#include "vram_manager.h"
#include "debug.h"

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

SpriteBase::SpriteBase(const Scene &scene, u16 width, u16 height, u8 palette)
    : Object(scene), surface(nullptr), x(0), y(0), palette(palette), priority(0), visible(false), shared_surface(false) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, sas.tile_width, sas.tile_height);
    surface->clear();
}

SpriteBase::SpriteBase(const Scene &scene, VramSurface &surface, u8 palette)
    : Object(scene), surface(&surface), x(0), y(0), palette(palette), priority(0), visible(false), shared_surface(true) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    if (sas.tile_width != surface.tile_width || sas.tile_height != surface.tile_height) {
        nocash_printf("Warning: SpriteBase surface size (%u, %u) can't be used for sprites (%u, %u)\n",
                      surface.tile_width, surface.tile_height,
                      sas.tile_width, sas.tile_height);
    }
}

SpriteBase::~SpriteBase() {
    if (!shared_surface) {
        delete surface;
    }
}

void SpriteBase::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
}

void SpriteBase::set_priority(u8 priority) {
    this->priority = priority;
}

void SpriteBase::set_image(const ImageData &img, u16 sx, u16 sy, u16 w, u16 h) {
    surface->clear();
    surface->draw_image(img, sx, sy, 0, 0, w, h);
}

void SpriteBase::set_image(const ImageData &img, u16 sx, u16 sy, u16 dx, u16 dy, u16 w, u16 h) {
    surface->clear();
    surface->draw_image(img, sx, sy, dx, dy, w, h);
}

void SpriteBase::set_image_tile_set(const TileSetData &tile_set, u16 src_tile_index, u16 tile_width, u16 tile_height) {
    surface->clear();
    surface->draw_tile_set(tile_set, src_tile_index, 0, 0, tile_width, tile_height);
}

void SpriteBase::set_visible(bool visible) {
    this->visible = visible;
}

void SpriteBase::set_palette(u8 palette) {
    this->palette = palette;
}

SpriteRegularBase::SpriteRegularBase(const Scene &scene, u16 width, u16 height, u8 palette)
    : SpriteBase(scene, width, height, palette), flip_x(false), flip_y(false) {
}

SpriteRegularBase::SpriteRegularBase(const Scene &scene, VramSurface &surface, u8 palette)
    : SpriteBase(scene, surface, palette), flip_x(false), flip_y(false) {
}

void SpriteRegularBase::set_flip(bool flip_x, bool flip_y) {
    this->flip_x = flip_x;
    this->flip_y = flip_y;
}

SpriteRegular::SpriteRegular(const Scene &scene, u16 width, u16 height, u8 palette)
    : SpriteRegularBase(scene, width, height, palette) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    sprite = vram_sprite_manager.allocate_regular();
    sprite.set_image(*surface, sas.shape, sas.size, 0, palette, priority);
}

SpriteRegular::SpriteRegular(const Scene &scene, VramSurface &surface, u8 palette)
    : SpriteRegularBase(scene, surface, palette) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    sprite = vram_sprite_manager.allocate_regular();
    sprite.set_image(surface, sas.shape, sas.size, 0, palette, priority);
}

SpriteRegular::~SpriteRegular() {
    vram_sprite_manager.deallocate_sprite(sprite.get_id());
}

void SpriteRegular::set_surface(VramSurface &surface) {
    if (!shared_surface) {
        return;
    }
    this->surface = &surface;
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    sprite.set_image(surface, sas.shape, sas.size, 0, palette, priority);
}

void SpriteRegular::draw() {
    sprite.set_palette(palette);
    sprite.set_priority(priority);
    sprite.set_flip(flip_x, flip_y);
    sprite.set_position(x, y);
    sprite.set_visible(visible);
}

SpriteRegularDynamic::SpriteRegularDynamic(const Scene &scene, u16 width, u16 height, u8 palette)
    : SpriteRegularBase(scene, width, height, palette), size(0), shape(0) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    size = sas.size;
    shape = sas.shape;
}

SpriteRegularDynamic::SpriteRegularDynamic(const Scene &scene, VramSurface &surface, u8 palette)
    : SpriteRegularBase(scene, surface, palette), size(0), shape(0) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    size = sas.size;
    shape = sas.shape;
}

void SpriteRegularDynamic::set_surface(VramSurface &surface) {
    if (!shared_surface) {
        return;
    }
    this->surface = &surface;
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    size = sas.size;
    shape = sas.shape;
}

void SpriteRegularDynamic::draw() {
    if (visible) {
        VramSpriteRegular spr = vram_sprite_manager.allocate_regular();
        spr.set_image(*surface, shape, size, 0, palette, priority, flip_x, flip_y);
        spr.set_priority(priority);
        spr.set_position(x, y);
        spr.set_visible(true);
    }
}

SpriteAffineBase::SpriteAffineBase(const Scene &scene, u16 width, u16 height, u8 palette)
    : SpriteBase(scene, width, height, palette) {
}

SpriteAffineBase::SpriteAffineBase(const Scene &scene, VramSurface &surface, u8 palette)
    : SpriteBase(scene, surface, palette) {
}

void SpriteAffineBase::set_center_position(s16 x, s16 y) {
    set_position(x - surface->tile_width * VramSurface::TILE_SIZE / 2, y - surface->tile_height * VramSurface::TILE_SIZE / 2);
}

void SpriteAffineBase::set_affine_matrix(AffineMatrix &matrix) {
    affine_matrix = matrix;
}

SpriteAffine::SpriteAffine(const Scene &scene, u16 width, u16 height, u8 palette, ObjAffine affine)
    : SpriteAffineBase(scene, width, height, palette) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    sprite = vram_sprite_manager.allocate_affine(affine);
    sprite.set_image(*surface, sas.shape, sas.size, 0, palette, priority);
}

SpriteAffine::SpriteAffine(const Scene &scene, VramSurface &surface, u8 palette, ObjAffine affine)
    : SpriteAffineBase(scene, surface, palette) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    sprite = vram_sprite_manager.allocate_affine(affine);
    sprite.set_image(surface, sas.shape, sas.size, 0, palette, priority);
}

SpriteAffine::~SpriteAffine() {
    vram_sprite_manager.deallocate_sprite(sprite.get_id());
}

void SpriteAffine::set_surface(VramSurface &surface) {
    if (!shared_surface) {
        return;
    }
    this->surface = &surface;
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    sprite.set_image(surface, sas.shape, sas.size, 0, palette, priority);
}

void SpriteAffine::draw() {
    if (visible) {
        sprite.set_palette(palette);
        sprite.set_priority(priority);
        sprite.set_affine_matrix(affine_matrix);
        sprite.set_position(x, y);
    }
    sprite.set_visible(visible);
}

SpriteAffineDynamic::SpriteAffineDynamic(const Scene &scene, u16 width, u16 height, u8 palette, ObjAffine affine)
    : SpriteAffineBase(scene, width, height, palette), size(0), shape(0), allocated_affine(affine) {
    const struct sprite_size_info sas = get_sprite_size_info(width, height);
    size = sas.size;
    shape = sas.shape;
}

SpriteAffineDynamic::SpriteAffineDynamic(const Scene &scene, VramSurface &surface, u8 palette, ObjAffine affine)
    : SpriteAffineBase(scene, surface, palette), size(0), shape(0), allocated_affine(affine) {
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    size = sas.size;
    shape = sas.shape;
}

void SpriteAffineDynamic::set_surface(VramSurface &surface) {
    if (!shared_surface) {
        return;
    }
    this->surface = &surface;
    const struct sprite_size_info sas = get_sprite_size_info(surface.tile_width * VramSurface::TILE_SIZE, surface.tile_height * VramSurface::TILE_SIZE);
    size = sas.size;
    shape = sas.shape;
}

void SpriteAffineDynamic::draw() {
    if (visible) {
        VramSpriteAffine spr = vram_sprite_manager.allocate_affine(allocated_affine);
        spr.set_image(*surface, shape, size, 0, palette, priority);
        spr.set_affine_matrix(affine_matrix);
        spr.set_priority(priority);
        spr.set_position(x, y);
        spr.set_visible(true);
    }
}

AnimSpriteBase::AnimSpriteBase(const Scene &scene)
    : Container(scene), x(0), y(0), frame(0), frame_image(0), flip_x(false), flip_y(false) {
}

AnimSpriteBase::~AnimSpriteBase() {
    for (Object *obj : objects) {
        delete obj;
    }
    objects.clear();
}

void AnimSpriteBase::set_frame(u16 frame) {
    this->frame = frame;
}

void AnimSpriteBase::set_position(s16 x, s16 y) {
    this->x = x;
    this->y = y;
    set_sprites_position();
}

void AnimSpriteBase::set_priority(u8 priority) {
    for (Object *obj : objects) {
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(obj);
        sprite->set_priority(priority);
    }
}

void AnimSpriteBase::set_visible(bool visible) {
    for (Object *obj : objects) {
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(obj);
        sprite->set_visible(visible);
    }
}

void AnimSpriteBase::set_flip(bool flip_x, bool flip_y) {
    this->flip_x = flip_x;
    this->flip_y = flip_y;
    for (Object *obj : objects) {
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(obj);
        sprite->set_flip(flip_x, flip_y);
    }
    set_sprites_position();
}

void AnimSpriteBase::draw() {
    set_frame_image(frame);
    Container::draw();
}

AnimSprite::AnimSprite(const Scene &scene, const AnimData &anim_data, std::vector<u8> palettes, const bool dynamic)
    : AnimSpriteBase(scene), anim_data(anim_data) {

    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimData::anim_layer_data &layer = anim_data.layers[i];
        if (dynamic) {
            add(new SpriteRegularDynamic(scene, layer.width, layer.height, palettes[layer.palette]));
        } else {
            add(new SpriteRegular(scene, layer.width, layer.height, palettes[layer.palette]));
        }
    }

    set_frame_image(0, true);
}

void AnimSprite::set_frame_image(u16 frame, bool force_redraw) {
    if (frame >= anim_data.data.frame_num) {
        return;
    }
    if (!force_redraw && this->frame_image == frame) {
        return;
    }

    u16 old_frame = this->frame_image;
    this->frame_image = frame;

    const ImageData &img = anim_data.img_data;
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimData::anim_layer_frame_data &old_layer_frame = anim_data.get_layer_frame(i, old_frame);
        const AnimData::anim_layer_frame_data &layer_frame = anim_data.get_layer_frame(i, frame);
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[i]);
        if (force_redraw || old_layer_frame.img_index != layer_frame.img_index) {
            const AnimData::anim_img_frame_data &img_frame = anim_data.img_frames[layer_frame.img_index];
            sprite->set_image(img, img_frame.x, img_frame.y, img_frame.width, img_frame.height);
        }
    }
    set_sprites_position();
}

void AnimSprite::set_layer_visible(u16 layer, bool visible) {
    if (layer >= anim_data.data.layer_num) {
        return;
    }
    SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[layer]);
    sprite->set_visible(visible);
}

void AnimSprite::set_sprites_position() {
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        auto &layer_frame = anim_data.layer_frames[i * anim_data.data.frame_num + frame];
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[i]);
        sprite->set_position(
            x + (flip_x ? anim_data.data.width - sprite->get_width() - layer_frame.x : layer_frame.x),
            y + (flip_y ? anim_data.data.height - sprite->get_height() - layer_frame.y : layer_frame.y));
    }
}

AnimSpriteV2::AnimSpriteV2(const Scene &scene, const AnimDataV2 &anim_data, std::vector<u8> palettes, const bool dynamic)
    : AnimSpriteBase(scene), anim_data(anim_data) {

    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimDataV2::anim_layer_data &layer = anim_data.layers[i];
        if (dynamic) {
            add(new SpriteRegularDynamic(scene, layer.width, layer.height, palettes[layer.palette]));
        } else {
            add(new SpriteRegular(scene, layer.width, layer.height, palettes[layer.palette]));
        }
    }

    set_frame_image(0, true);
}

void AnimSpriteV2::set_frame_image(u16 frame, bool force_redraw) {
    if (frame >= anim_data.data.frame_num) {
        return;
    }
    if (!force_redraw && this->frame_image == frame) {
        return;
    }

    u16 old_frame = this->frame_image;
    this->frame_image = frame;

    const TileSetData &tile_set = anim_data.tile_set_data;
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimDataV2::anim_layer_frame_data &old_layer_frame = anim_data.get_layer_frame(i, old_frame);
        const AnimDataV2::anim_layer_frame_data &layer_frame = anim_data.get_layer_frame(i, frame);
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[i]);
        if (force_redraw || old_layer_frame.img_index != layer_frame.img_index) {
            const AnimDataV2::anim_img_frame_data &img_frame = anim_data.img_frames[layer_frame.img_index];
            sprite->set_image_tile_set(tile_set, img_frame.tile_index, img_frame.tile_width, img_frame.tile_height);
        }
    }
    set_sprites_position();
}

void AnimSpriteV2::set_layer_visible(u16 layer, bool visible) {
    if (layer >= anim_data.data.layer_num) {
        return;
    }
    SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[layer]);
    sprite->set_visible(visible);
}

void AnimSpriteV2::set_sprites_position() {
    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        auto &layer_frame = anim_data.layer_frames[i * anim_data.data.frame_num + frame];
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[i]);
        sprite->set_position(
            x + (flip_x ? anim_data.data.width - sprite->get_width() - layer_frame.x : layer_frame.x),
            y + (flip_y ? anim_data.data.height - sprite->get_height() - layer_frame.y : layer_frame.y));
    }
}

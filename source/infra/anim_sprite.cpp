#include "anim_sprite.h"
#include "sprite.h"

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

AnimSpriteV2::AnimSpriteV2(const Scene &scene, const AnimDataV2 &anim_data)
    : AnimSpriteBase(scene), anim_data(anim_data) {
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

AnimSpriteV2SurfaceShared::AnimSpriteV2SurfaceShared(const Scene &scene, const AnimDataV2 &anim_data, std::vector<u8> palettes, std::vector<VramSurface*> anim_surfaces, const bool dynamic)
    : AnimSpriteV2(scene, anim_data), anim_surfaces(std::move(anim_surfaces)) {

    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimDataV2::anim_layer_data &layer = anim_data.layers[i];
        const AnimDataV2::anim_layer_frame_data &frame = anim_data.get_layer_frame(i, 0);
        if (dynamic) {
            add(new SpriteRegularDynamic(scene, *this->anim_surfaces[frame.img_index], palettes[layer.palette]));
        } else {
            add(new SpriteRegular(scene, *this->anim_surfaces[frame.img_index], palettes[layer.palette]));
        }
    }
}

void AnimSpriteV2SurfaceShared::set_frame_image(u16 frame, bool force_redraw) {
    if (frame >= anim_data.data.frame_num) {
        return;
    }
    if (!force_redraw && this->frame_image == frame) {
        return;
    }

    u16 old_frame = this->frame_image;
    this->frame_image = frame;

    for (u16 i = 0; i < anim_data.data.layer_num; i++) {
        const AnimDataV2::anim_layer_frame_data &old_layer_frame = anim_data.get_layer_frame(i, old_frame);
        const AnimDataV2::anim_layer_frame_data &layer_frame = anim_data.get_layer_frame(i, frame);
        SpriteRegularBase *sprite = static_cast<SpriteRegularBase*>(objects[i]);
        if (force_redraw || old_layer_frame.img_index != layer_frame.img_index) {
            sprite->set_surface(*anim_surfaces[layer_frame.img_index]);
        }
    }

    set_sprites_position();
}

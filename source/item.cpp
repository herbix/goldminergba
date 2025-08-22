#include "item.h"

Item::Item(const Scene &scene, u8 type, u16 price, FIXED weight, u16 diameter, s8 sprite_x_offset, s8 sprite_y_offset)
    : Object(scene), center_x(0), center_y(0),
    sprite_x_offset(sprite_x_offset), sprite_y_offset(sprite_y_offset),
    shape(CIRCLE), type(type), weight(weight), price(price), width(diameter), height(diameter) {
}

Item::Item(const Scene &scene, u8 type, u16 price, FIXED weight, u16 width, u16 height, s8 sprite_x_offset, s8 sprite_y_offset)
    : Object(scene), center_x(0), center_y(0),
    sprite_x_offset(sprite_x_offset), sprite_y_offset(sprite_y_offset),
    shape(RECTANGLE), type(type), weight(weight), price(price), width(width), height(height) {
}

void Item::set_position(s16 x, s16 y) {
    center_x = x;
    center_y = y;
    if (sprite != nullptr) {
        set_sprite_position(x - width / 2, y - height / 2);
    }
}

void Item::set_image(VramSurface &image, u8 palette) {
    if (sprite != nullptr) {
        delete sprite;
    }

    sprite = new Sprite(scene, image, palette);
    set_position(center_x, center_y);
    sprite->set_visible(true);
    sprite->set_priority(3);
}

void Item::set_sprite_position(s16 x, s16 y) {
    sprite->set_position(x + sprite_x_offset, y + sprite_y_offset);
}

void Item::draw() {
    if (sprite != nullptr) {
        sprite->draw();
    }
}

void Item::update() {
    if (sprite != nullptr) {
        sprite->update();
    }
}
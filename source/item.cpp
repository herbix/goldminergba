#include "item.h"
#include "game.h"

Item::Item(const Scene &scene, item_info &info, VramSurface &image)
    : Item(scene, info) {
    sprite = new Sprite(scene, image, info.palette);
    sprite->set_visible(true);
    sprite->set_priority(3);
}

Item::Item(const Scene &scene, item_info &info)
    : Object(scene), info(info), sprite(nullptr) {
    if (info.shape == RECTANGLE) {
        collision_zone.set_size_rectangle(info.width, info.height);
    } else if (info.shape == CIRCLE) {
        collision_zone.set_size_circle(info.width);
    }
}

void Item::set_center_position(s16 x, s16 y) {
    x -= info.width / 2;
    y -= info.height / 2;
    collision_zone.set_position(x, y);
    if (sprite != nullptr) {
        set_sprite_position(x, y);
    }
}

void Item::set_sprite_position(s16 x, s16 y) {
    if (sprite != nullptr) {
        sprite->set_position(x + info.sprite_x_offset, y + info.sprite_y_offset);
    }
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

void Item::collect() {
    game_state.money += info.price;
}

#include <cstdlib>
#include "item.h"
#include "game_scene.h"
#include "font_png_bin.h"
#include "pig_png_bin.h"
#include "explosion_png_bin.h"
#include "item_anim_bin.h"
#include "infra/audio.h"
#include "sound_collect_bin.h"
#include "sound_hit_bad_bin.h"
#include "sound_hit_good_bin.h"
#include "sound_hit_normal_bin.h"
#include "sound_explode_bin.h"
#include "game_state.h"

Item::Item(Scene &scene, item_info &info, VramSurface &image)
    : Item(scene, info) {
    sprite = new SpriteRegular(scene, image, info.palette);
    sprite->set_visible(true);
    sprite->set_priority(3);
}

Item::Item(Scene &scene, item_info &info)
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
    set_sprite_position(x, y);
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

void Item::start_drag(Fixed &weight) {
    weight = info.weight;
    switch (info.collect_sound) {
        case NORMAL:
            direct_sound_player.play(SoundData(sound_hit_normal_bin, sound_hit_normal_bin_size));
            break;
        case GOOD:
            direct_sound_player.play(SoundData(sound_hit_good_bin, sound_hit_good_bin_size));
            break;
        case BAD:
            direct_sound_player.play(SoundData(sound_hit_bad_bin, sound_hit_bad_bin_size));
            break;
        default:
        case NONE:
            break;
    }
}

void Item::start_collect(SpriteRegular &collect_effect_sprite, u8 &target_x, u8 &target_y, bool &is_strength) {
    FontData font(font_png_bin);
    char buffer[32];
    price = info.price;
    if (info.category == ROCK && game_state.rock_collector_book) {
        price *= 3;
    } else if (info.category == BONE && game_state.bone_collector_book) {
        price *= 20;
    } else if (info.category == DIAMOND && game_state.diamond_polish) {
        price += 300;
    }
    sprintf(buffer, "+$%u", price);
    u16 text_width = collect_effect_sprite.get_surface().draw_text(font, buffer, 0, 0, FONT_COLOR_GREEN);
    collect_effect_sprite.set_palette(PALETTE_TEXT);
    collect_effect_sprite.set_position(collision_zone.get_center_x() - text_width / 2, collision_zone.get_center_y() - 5);
    target_x = 30;
    target_y = 4;
    is_strength = false;
    direct_sound_player.play(SoundData(sound_collect_bin, sound_collect_bin_size));
}

void Item::complete_collect() {
    game_state.money += price;
}

void Item::on_exploded() {
    parent->remove_delete_defered(this);
}

Pig::Pig(Scene &scene, item_info &info, bool has_diamond,  std::vector<VramSurface*> &anim_surfaces)
    : Item(scene, info), has_diamond(has_diamond) {
    sprite = new AnimSpriteV2SurfaceShared(scene, AnimDataV2(pig_png_bin), {PALETTE_ITEM3}, anim_surfaces);
    sprite->set_visible(true);
    sprite->set_priority(3);
    if (has_diamond) {
        sprite->set_layer_visible(1, true);
    } else {
        sprite->set_layer_visible(1, false);
    }
}

void Pig::set_move(bool face_left, u16 move_timer, u16 move_timer_max) {
    this->face_left = face_left;
    this->move_timer = move_timer;
    this->move_timer_max = move_timer_max > move_timer ? move_timer_max : move_timer;
    sprite->set_flip(face_left, false);
}

void Pig::update() {
    sprite->update();
    if (dragged) {
        return;
    }

    if (move_timer == 0) {
        move_timer = move_timer_max;
        face_left = !face_left;
        sprite->set_flip(face_left, false);
        move_speed = 0;
    } else if (move_timer < 30) {
        move_timer--;
        move_speed -= 0.2f;
        if (move_speed < Fixed(0)) {
            move_speed = 0;
        }
    } else {
        move_timer--;
        move_speed += 0.2f;
        if (move_speed > Fixed(max_move_speed)) {
            move_speed = max_move_speed;
        }
    }

    move_accumulated += face_left ? -move_speed : move_speed;
    s16 move_accumulated_int = s32(move_accumulated);
    if (move_accumulated_int > 1 || move_accumulated_int < -1) {
        s16 new_center_x = collision_zone.get_center_x() + move_accumulated_int;
        set_center_position(new_center_x, collision_zone.get_center_y());
        move_accumulated -= move_accumulated_int;
    }
}

void Pig::draw() {
    sprite->set_frame(3 - (move_timer / 10) % 4);
    sprite->draw();
}

void Pig::start_drag(Fixed &weight) {
    dragged = true;
    Item::start_drag(weight);
}

void Pig::set_sprite_position(s16 x, s16 y) {
    if (sprite != nullptr) {
        sprite->set_position(x + info.sprite_x_offset, y + info.sprite_y_offset);
    }
}

TNT::TNT(Scene &scene, item_info &info, VramSurface &image, VramSurface &explode_image)
    : Item(scene, info), explosion_anim_data(explosion_png_bin), explosion_sprite(nullptr),
    exploded_image(explode_image), explode_timer(0), exploded(false), keep_remaining(true) {
    sprite = new SpriteRegular(scene, image, info.palette);
    sprite->set_visible(true);
    sprite->set_priority(3);
}

void TNT::update() {
    Item::update();
    if (explode_timer > 0) {
        explosion_sprite->update();
        explosion_sprite->set_visible(true);
        if (explode_timer == explode_timer_max / 2) {
            MineField &mine_field = static_cast<MineField&>(*parent);
            CollisionZone explosion_zone;
            explosion_zone.set_size_circle(60);
            explosion_zone.set_center_position(explosion_center_x, explosion_center_y);
            std::vector<Item*> items = mine_field.get_intersecting_items(explosion_zone);
            for (Item *item : items) {
                if (item != this) {
                    item->on_exploded();
                }
            }
        }
        explode_timer--;
    } else if (explosion_sprite != nullptr) {
        delete explosion_sprite;
        explosion_sprite = nullptr;
        if (!keep_remaining) {
            parent->remove_delete_defered(this);
        }
    }
}

void TNT::draw() {
    Item::draw();
    if (explosion_sprite != nullptr) {
        explosion_sprite->set_frame((explode_timer_max - explode_timer) * explosion_anim_data.data.frame_num / explode_timer_max);
        explosion_sprite->draw();
    }
}

void TNT::start_drag(Fixed &weight) {
    Item::start_drag(weight);
    trigger_explosion(true);
}

void TNT::on_exploded() {
    trigger_explosion(false);
}

void TNT::trigger_explosion(bool keep_remaining) {
    if (exploded) {
        return;
    }

    this->keep_remaining = keep_remaining;
    explode_timer = explode_timer_max;
    exploded = true;

    explosion_sprite = new AnimSpriteV2(scene, explosion_anim_data, {PALETTE_ITEM1});
    explosion_sprite->set_visible(false);
    explosion_sprite->set_priority(2);
    explosion_sprite->set_position(collision_zone.get_center_x() - explosion_anim_data.data.width / 2,
                                   collision_zone.get_center_y() - explosion_anim_data.data.height / 2);
    explosion_center_x = collision_zone.get_center_x();
    explosion_center_y = collision_zone.get_center_y();

    if (keep_remaining) {
        sprite->set_surface(exploded_image);
    } else {
        sprite->set_visible(false);
    }

    if (!direct_sound_player.is_playing_a()) {
        direct_sound_player.play_a(SoundData(sound_explode_bin, sound_explode_bin_size));
    } else {
        if (direct_sound_player.is_playing_b()) {
            direct_sound_player.stop_b();
        }
        direct_sound_player.play_b(SoundData(sound_explode_bin, sound_explode_bin_size));
    }
}

Bag::Bag(Scene &scene, item_info &info, VramSurface &image)
    : Item(scene, info, image) {
}

void Bag::start_drag(Fixed &weight) {
    Item::start_drag(weight);
    switch (rand() % 4) {
        default:
        case 0: weight = ITEM_WEIGHT(0.9); break;
        case 1: weight = ITEM_WEIGHT(10.0); break;
        case 2: weight = ITEM_WEIGHT(10.0 / (10 - (1 + rand() % 9))); break;
        case 3: weight = ITEM_WEIGHT(10.0 / (10 + (1 + rand() % 5))); break;
    }
}

void Bag::start_collect(SpriteRegular &collect_effect_sprite, u8 &target_x, u8 &target_y, bool &is_strength) {
    if (game_state.lucky_clover) {
        switch (rand() % 3)
        {
        default: case 0:
            price = 700;
            type = GOLD;
            break;
        case 1:
            if (game_state.num_dynamite <= 3) {
                type = DYNAMITE;
            } else {
                price = 300 + rand() % 300;
                type = GOLD;
            }
            break;
        case 2:
            type = STRENGTH;
            break;
        }

    } else {
        switch (rand() % 6) {
            default: case 0: case 1: case 2:
                price = 1 + rand() % 600;
                type = GOLD;
                break;
            case 3:
                price = 800;
                type = GOLD;
                break;
            case 4:
                if (game_state.num_dynamite <= 3) {
                    type = DYNAMITE;
                } else {
                    price = 100 + rand() % 100;
                    type = GOLD;
                }
                break;
            case 5:
                type = STRENGTH;
                break;
        }
    }

    is_strength = (type == STRENGTH);
    if (type == GOLD) {
        FontData font(font_png_bin);
        char buffer[32];
        sprintf(buffer, "+$%u", price);
        u16 text_width = collect_effect_sprite.get_surface().draw_text(font, buffer, 0, 0, FONT_COLOR_GREEN);
        collect_effect_sprite.set_palette(PALETTE_TEXT);
        collect_effect_sprite.set_position(collision_zone.get_center_x() - text_width / 2, collision_zone.get_center_y() - 5);
        target_x = 30;
        target_y = 4;
        direct_sound_player.play(SoundData(sound_collect_bin, sound_collect_bin_size));
    } else if (type == DYNAMITE) {
        AnimData item(item_anim_bin);
        const AnimData::anim_img_frame_data &img = item.get_img_frame(ITEM_IMG_DYNAMITE, 0);
        collect_effect_sprite.set_palette(PALETTE_ITEM2);
        collect_effect_sprite.get_surface().draw_image(item.img_data, img.x, img.y, 0, 0, img.width, img.height);
        collect_effect_sprite.set_position(collision_zone.get_center_x() - img.width / 2, collision_zone.get_center_y() - img.height / 2);
        target_x = 155;
        target_y = 19;
        direct_sound_player.play(SoundData(sound_hit_good_bin, sound_hit_good_bin_size));
    } else if (type == STRENGTH) {
        AnimData item(item_anim_bin);
        const AnimData::anim_img_frame_data &img = item.get_img_frame(ITEM_IMG_STRENGTH, 0);
        collect_effect_sprite.set_palette(PALETTE_ITEM3);
        collect_effect_sprite.get_surface().draw_image(item.img_data, img.x, img.y, 0, 0, img.width, img.height);
        collect_effect_sprite.set_position(collision_zone.get_center_x() - img.width / 2, collision_zone.get_center_y() - img.height / 2);
        target_x = 108;
        target_y = 14;
        direct_sound_player.play(SoundData(sound_hit_good_bin, sound_hit_good_bin_size));
    }
}

void Bag::complete_collect() {
    switch (type) {
        case GOLD:
        default:
            game_state.money += price;
            break;
        case DYNAMITE:
            game_state.num_dynamite++;
            break;
        case STRENGTH:
            game_state.strength = true;
            break;
    }
}


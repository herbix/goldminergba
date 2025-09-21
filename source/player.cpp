#include "infra/vram_manager.h"
#include "infra/audio.h"
#include "game_scene.h"
#include "game_state.h"
#include "miner_png_bin.h"
#include "item_anim_bin.h"
#include "explosion_small_png_bin.h"
#include "sound_throw_bin.h"
#include "sound_drag_bin.h"
#include "sound_collect_bin.h"
#include "sound_ding_bin.h"
#include "sound_explode_bin.h"
#include "hook_anim_png_bin.h"
#include <cstdlib>

Player::Player(Scene &scene, TimerSet &timer_set, MineField &mine_field)
    : Container(scene), mine_field(mine_field), timer_set(timer_set), state(SWING) {
}

void Player::enter() {
    Container::enter();

    AnimDataV2 miner(miner_png_bin);
    add(player_sprite = new AnimSpriteV2(scene, miner, {PALETTE_WHEEL, PALETTE_MINER, PALETTE_ITEM2}));
    player_sprite->set_position(114, 6);
    player_sprite->set_priority(3);
    player_sprite->set_visible(true);

    AnimDataV2 hook_anim(hook_anim_png_bin);
    add(hook_sprite_left = new AnimSpriteV2(scene, hook_anim, {PALETTE_WHEEL}));
    hook_sprite_left->set_priority(2);
    hook_sprite_left->set_visible(true);
    add(hook_sprite_right = new AnimSpriteV2(scene, hook_anim, {PALETTE_WHEEL}));
    hook_sprite_right->set_priority(3);
    hook_sprite_right->set_visible(true);
    hook_sprite_right->set_flip(true, false);

    rope_surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, 2, 2);
    rope_surface->clear();
    rope_surface->fill(7, 0, 1, 16, 14);
    add(rope_head_sprite = new SpriteAffine(scene, *rope_surface, PALETTE_WHEEL));
    rope_head_sprite->set_priority(2);

    rope_affine = vram_sprite_manager.allocate_affine_matrix();
    
    player_sprite_timer = 0;
    state = SWING;
    rope_swing_timer = rand() % ROPE_SWING_TIMER_MAX;
    rope_length = ROPE_LENGTH_MIN;
    draging_item = nullptr;
}

void Player::exit() {
    remove_delete_setnull(player_sprite);
    remove_delete_setnull(hook_sprite_left);
    remove_delete_setnull(hook_sprite_right);
    remove_delete_setnull(rope_head_sprite);
    for (SpriteAffine *rope_sprite : rope_sprites) {
        remove_delete(rope_sprite);
    }
    rope_sprites.clear();
    delete rope_surface;
    rope_affine = nullptr;

    Container::exit();
}

void Player::draw() {
    player_sprite->set_frame(player_sprite_timer / 10);
    Container::draw();
}

#define ROPE_POS_X(length) (ROPE_START_X + 1 + s32(sin_angle * (length)))
#define ROPE_POS_Y(length) (ROPE_START_Y + s32(cos_angle * (length)))
#define ROPE_POS(length) ROPE_POS_X(length), ROPE_POS_Y(length)

void Player::update() {
    GameScene &game_scene = static_cast<GameScene&>(scene);
    if (game_scene.is_exiting_game_scene()) {
        Container::update();
        return;
    }

    u32 sin_base = rope_swing_timer * 0x10000 / ROPE_SWING_TIMER_MAX;
    s8 max_swing_degree = 80;
    Fixed swing_angle = Fixed::from_FIXED(lu_sin(sin_base) >> 4) * max_swing_degree;
    Fixed sin_angle = swing_angle.sin();
    Fixed cos_angle = swing_angle.cos();

    update_rope_and_hook(swing_angle, sin_angle, cos_angle);
    update_player_state(sin_angle, cos_angle);

    Container::update();
}

void Player::update_rope_and_hook(Fixed swing_angle, Fixed sin_angle, Fixed cos_angle) {
    hook_sprite_left->set_position(ROPE_POS_X(rope_length + 1) - 8, ROPE_POS_Y(rope_length + 1) - 8);
    hook_sprite_right->set_position(hook_sprite_left->get_x() - 1, hook_sprite_left->get_y());
    Fixed hook_left_frame = (swing_angle + 95.625f) / 11.25f;
    u16 swing_frame = s32(hook_left_frame);
    u16 frame_offset = (state == DRAG || state == COLLECT) && draging_item != nullptr ?
        (draging_item->get_collision_zone().get_width() > 10 ? 1 : 2) : 0;
    hook_sprite_left->set_frame(swing_frame + frame_offset);
    hook_sprite_right->set_frame(16 - swing_frame + frame_offset);
    hook_sprite_left->set_priority(swing_frame <= 8 ? 2 : 3);
    hook_sprite_right->set_priority(swing_frame <= 8 ? 3 : 2);

    Matrix22 matrix;
    matrix.scale(1, 2);
    matrix.rotate(swing_angle);
    u16 rope_length_remaining, rope_index;
    for (rope_length_remaining = s32(rope_length), rope_index = 0; rope_length_remaining > 32; rope_length_remaining -= 32, rope_index++) {
        if (rope_index >= rope_sprites.size()) {
            SpriteAffine *rope_sprite = new SpriteAffine(scene, *rope_surface, PALETTE_WHEEL, rope_affine);
            add_defered(rope_sprite);
            rope_sprite->set_priority(2);
            rope_sprites.push_back(rope_sprite);
        }

        SpriteAffine *rope_sprite = rope_sprites[rope_index];
        rope_sprite->set_center_position(ROPE_POS(rope_length_remaining - 16));
        rope_sprite->set_visible(true);
        rope_sprite->set_affine_matrix(matrix);
    }

    u16 used_rope_sprite_index = rope_index;
    for (; rope_index < rope_sprites.size(); rope_index++) {
        remove_delete_defered(rope_sprites[rope_index]);
    }
    rope_sprites.resize(used_rope_sprite_index);
    
    matrix.reset();
    matrix.scale(1, Fixed(2) * rope_length_remaining / 32);
    matrix.rotate(swing_angle);
    rope_head_sprite->set_center_position(
        ROPE_START_X + 1 + s32(sin_angle * rope_length_remaining / 2),
        ROPE_START_Y + s32(cos_angle * rope_length_remaining / 2));
    rope_head_sprite->set_affine_matrix(matrix);
    rope_head_sprite->set_visible(true);
}

void Player::update_player_state(Fixed sin_angle, Fixed cos_angle) {
    switch (state) {
        case SWING: {
            if (key_hit(KEY_DOWN) || key_hit(KEY_A)) {
                player_sprite_timer = 30;
                state = THROW;
                direct_sound_player.play(SoundData(sound_throw_bin, sound_throw_bin_size));
            } else {
                rope_swing_timer++;
                if (rope_swing_timer >= ROPE_SWING_TIMER_MAX) {
                    rope_swing_timer = 0;
                }
            }
            break;
        }
        case THROW: {
            CollisionZone hook_zone;
            hook_zone.set_size_circle(7);
            hook_zone.set_position(ROPE_POS_X(rope_length + 1) - 4, ROPE_POS_Y(rope_length + 1) - 4);

            Item *item = mine_field.get_intersecting_item(hook_zone);
            if (item != nullptr) {
                state = DRAG;
                draging_item = item;
                Fixed weight;
                item->start_drag(weight);
                if (game_state.strength) {
                    dragging_speed = 1 / ITEM_WEIGHT(0.66);
                } else {
                    dragging_speed = 1 / weight;
                    if (game_state.strength_tonic) {
                        dragging_speed += 1 / ITEM_WEIGHT(5);
                    }
                }
                break;
            }

            CollisionZone screen_zone;
            screen_zone.set_size_rectangle(SCREEN_WIDTH - 10, SCREEN_HEIGHT - 10);
            screen_zone.set_position(5, 5);

            rope_length += 1.2f;
            if (!hook_zone.intersects(screen_zone)) {
                state = DRAG;
                dragging_speed = 2;
            }
            break;
        }
        case DRAG: {
            player_sprite_timer++;
            if (player_sprite_timer >= 50) {
                player_sprite_timer = 0;
            }

            if (player_sprite_timer == 30 || player_sprite_timer == 0) {
                direct_sound_player.play(SoundData(sound_drag_bin, sound_drag_bin_size));
            }

            if (draging_item != nullptr) {
                u16 size = max(draging_item->info.width, draging_item->info.height);
                draging_item->set_center_position(ROPE_POS(rope_length + 3 + size / 2));
            }

            rope_length -= dragging_speed;
            if (rope_length <= Fixed(ROPE_LENGTH_MIN)) {
                rope_length = ROPE_LENGTH_MIN;
                player_sprite_timer = 0;
                if (draging_item != nullptr) {
                    state = COLLECT;
                    do_collect_effect();
                } else {
                    state = SWING;
                    rope_swing_timer = rand() % ROPE_SWING_TIMER_MAX;
                }
            }

            if ((key_hit(KEY_UP) || key_hit(KEY_B)) && draging_item != nullptr && game_state.num_dynamite > 0) {
                state = THROW_DYNAMITE;
                throw_dynamite();
            }

            break;
        }
        default:
            break;
    }
}

#undef ROPE_POS
#undef ROPE_POS_X
#undef ROPE_POS_Y

void Player::do_collect_effect() {
    SpriteRegular *sprite = new SpriteRegular(scene, 32, 16, PALETTE_TEXT);
    u8 target_x, target_y;
    bool is_strength;
    add(sprite);

    sprite->set_priority(2);
    sprite->get_surface().clear();
    draging_item->start_collect(*sprite, target_x, target_y, is_strength);
    sprite->set_visible(true);
    u8 start_x = sprite->get_x();
    u8 start_y = sprite->get_y();
    u8 mid_x = (start_x + target_x) / 2;
    u8 mid_y = (start_y + target_y) / 2;
    
    timer_set
        .add_timer(15, [this, is_strength, sprite, start_x, start_y, mid_x, mid_y](u16 d, u16 md) {
            sprite->set_position((start_x * d + mid_x * (md - d)) / md, (start_y * d + mid_y * (md - d)) / md);
            if (is_strength) {
                player_sprite_timer = 90 + (md - d - 1) % 20;
            }
        })
        .then(30, [this, is_strength](u16 d, u16 md) {
            if (is_strength && d >= 5) {
                player_sprite_timer = 90 + (md - d - 1 + 15) % 20;
            }
        })
        .then(15, [sprite, mid_x, mid_y, target_x, target_y](u16 d, u16 md) {
            sprite->set_position((mid_x * d + target_x * (md - d)) / md, (mid_y * d + target_y * (md - d)) / md);
        }, [this, sprite]() {
            draging_item->complete_collect();
            mine_field.remove_delete(draging_item);
            draging_item = nullptr;
            state = SWING;
            rope_swing_timer = rand() % ROPE_SWING_TIMER_MAX;
            direct_sound_player.play(SoundData(sound_ding_bin, sound_ding_bin_size));
            player_sprite_timer = 0;
        }, [this, sprite]() {
            remove_delete_defered(sprite);
        });
}

void Player::throw_dynamite() {
    game_state.num_dynamite--;

    SpriteRegular *dynamite_sprite = new SpriteRegular(scene, 16, 16, PALETTE_ITEM2);
    add_defered(dynamite_sprite);
    AnimData item_image(item_anim_bin);
    auto &img = item_image.get_img_frame(ITEM_IMG_DYNAMITE, 0);
    dynamite_sprite->set_image(item_image.img_data, img.x, img.y, img.width, img.height);
    dynamite_sprite->set_position(120, 28);
    dynamite_sprite->set_priority(2);
    dynamite_sprite->set_visible(false);

    AnimDataV2 explosion_data(explosion_small_png_bin);
    AnimSpriteV2 *explosion_sprite = new AnimSpriteV2(scene, explosion_data, {PALETTE_ITEM1});
    add_defered(explosion_sprite);
    explosion_sprite->set_visible(false);
    explosion_sprite->set_priority(2);
    explosion_sprite->set_position(draging_item->get_collision_zone().get_center_x() - explosion_data.data.width / 2,
                                   draging_item->get_collision_zone().get_center_y() - explosion_data.data.height / 2);

    u8 target_x = draging_item->get_collision_zone().get_center_x() - img.width / 2;
    u8 target_y = draging_item->get_collision_zone().get_center_y() - img.height / 2;
    timer_set
        .add_timer(6, [this](u16 d, u16 md) {
            player_sprite_timer = 50 + (md - d - 1) * 5;
        })
        .then(15, [this, dynamite_sprite, target_x, target_y](u16 d, u16 md) {
            if (md - d > 3) {
                player_sprite_timer = 21;
            } else {
                player_sprite_timer = 80;
            }
            dynamite_sprite->set_visible(true);
            dynamite_sprite->set_position((120 * d + target_x * (md - d)) / md, (28 * d + target_y * (md - d)) / md);
        }, [this, dynamite_sprite, explosion_sprite]() {
            dynamite_sprite->set_visible(false);
            explosion_sprite->set_visible(true);
            direct_sound_player.play(SoundData(sound_explode_bin, sound_explode_bin_size));
        }, [this, dynamite_sprite]() {
            remove_delete_defered(dynamite_sprite);
        })
        .then(15, [this, explosion_sprite, explosion_data](u16 d, u16 md) {
            explosion_sprite->set_frame((md - d) * explosion_data.data.frame_num / md);
            if (d == 7 && draging_item != nullptr) {
                draging_item->on_exploded();
                mine_field.remove_delete(draging_item);
                draging_item = nullptr;
                dragging_speed = 2;
            }
        }, [this, explosion_sprite]() {
            state = DRAG;
        }, [this, explosion_sprite]() {
            remove_delete_defered(explosion_sprite);
        });
}
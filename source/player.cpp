#include "infra/vram_manager.h"
#include "game.h"
#include "miner_png_bin.h"
#include "hook_png_bin.h"

Player::Player(const Scene &scene, MineField &mine_field)
    : Container(scene), mine_field(mine_field), state(SWING) {
}

void Player::enter() {
    Container::enter();

    AnimDataV2 miner(miner_png_bin);
    add(player_sprite = new AnimSpriteV2(scene, miner, {0, 1}));
    player_sprite->set_position(114, 6);
    player_sprite->set_priority(3);
    player_sprite->set_visible(true);

    ImageData hook_image(hook_png_bin);
    add(hook_sprite = new SpriteAffine(scene, 16, 16, PALETTE_WHEEL));
    hook_sprite->set_priority(2);
    hook_sprite->set_image(hook_image, 0, 8, 0, 0, 16, 16);
    hook_sprite->set_visible(true);

    rope_surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, 2, 2);
    rope_surface->clear();
    rope_surface->fill(7, 0, 1, 16, 14);
    add(rope_head_sprite = new SpriteAffine(scene, *rope_surface, PALETTE_WHEEL));
    rope_head_sprite->set_priority(2);

    rope_affine = vram_sprite_manager.allocate_affine_matrix();

    add(collect_effect_sprite = new SpriteRegular(scene, 32, 16, PALETTE_TEXT));
    collect_effect_sprite->set_visible(false);
    
    player_sprite_timer = 0;
    state = SWING;
    rope_length = int2fx(ROPE_LENGTH_MIN);
    draging_item = nullptr;
}

void Player::exit() {
    remove_delete_setnull(player_sprite);
    remove_delete_setnull(hook_sprite);
    remove_delete_setnull(rope_head_sprite);
    remove_delete_setnull(collect_effect_sprite);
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

#define ROPE_POS_X(length) (ROPE_START_X + 1 + (sin_angle * (length) >> FIX_SHIFT))
#define ROPE_POS_Y(length) (ROPE_START_Y + (cos_angle * (length) >> FIX_SHIFT))
#define ROPE_POS(length) ROPE_POS_X(length), ROPE_POS_Y(length)

void Player::update() {
    u32 sin_base = rope_swing_timer * 0x10000 / ROPE_SWING_TIMER_MAX;
    s8 max_swing_degree = 80;
    FIXED swing_angle = fxmul(lu_sin(sin_base) >> 4, int2fx(max_swing_degree));
    FIXED sin_angle = lu_sin(fxmul(swing_angle, 182)) >> 4;
    FIXED cos_angle = lu_cos(fxmul(swing_angle, 182)) >> 4;

    update_rope_and_hook(swing_angle, sin_angle, cos_angle);
    update_player_state(sin_angle, cos_angle);

    Container::update();
}

void Player::update_rope_and_hook(FIXED swing_angle, FIXED sin_angle, FIXED cos_angle) {
    AffineMatrix matrix;
    matrix.rotate(swing_angle);
    hook_sprite->set_affine_matrix(matrix);
    hook_sprite->set_center_position(ROPE_POS(fx2int(rope_length) + 8));

    matrix.reset();
    matrix.scale(int2fx(1), int2fx(2));
    matrix.rotate(swing_angle);
    u16 rope_length_remaining, rope_index;
    for (rope_length_remaining = fx2int(rope_length), rope_index = 0; rope_length_remaining > 32; rope_length_remaining -= 32, rope_index++) {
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
    matrix.scale(int2fx(1), int2fx(2) * rope_length_remaining / 32);
    matrix.rotate(swing_angle);
    rope_head_sprite->set_center_position(
        ROPE_START_X + 1 + (sin_angle * rope_length_remaining / 2 >> FIX_SHIFT),
        ROPE_START_Y + (cos_angle * rope_length_remaining / 2 >> FIX_SHIFT));
    rope_head_sprite->set_affine_matrix(matrix);
    rope_head_sprite->set_visible(true);
}

void Player::update_player_state(FIXED sin_angle, FIXED cos_angle) {
    switch (state) {
        case SWING: {
            if (key_hit(KEY_DOWN)) {
                player_sprite_timer = 30;
                state = THROW;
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
            hook_zone.set_size_circle(9);
            hook_zone.set_position(ROPE_POS_X(fx2int(rope_length) + 1) - 4, ROPE_POS_Y(fx2int(rope_length) + 1) - 4);

            Item *item = mine_field.get_intersecting_item(hook_zone);
            if (item != nullptr) {
                state = DRAG;
                draging_item = item;
                FIXED weight;
                item->start_drag(weight);
                if (game_state.strength) {
                    dragging_speed = fxdiv(int2fx(1), ITEM_WEIGHT(0.66));
                } else {
                    dragging_speed = fxdiv(int2fx(1), weight);
                }
                break;
            }

            CollisionZone screen_zone;
            screen_zone.set_size_rectangle(SCREEN_WIDTH - 10, SCREEN_HEIGHT - 10);
            screen_zone.set_position(5, 5);

            rope_length += float2fx(1.2);
            if (!hook_zone.intersects(screen_zone)) {
                state = DRAG;
                dragging_speed = int2fx(2);
            }
            break;
        }
        case DRAG: {
            player_sprite_timer++;
            if (player_sprite_timer >= 50) {
                player_sprite_timer = 0;
            }

            if (draging_item != nullptr) {
                u16 size = max(draging_item->info.width, draging_item->info.height);
                draging_item->set_center_position(ROPE_POS(fx2int(rope_length) + 6 + size / 2));
            }

            rope_length -= dragging_speed;
            if (rope_length <= int2fx(ROPE_LENGTH_MIN)) {
                rope_length = int2fx(ROPE_LENGTH_MIN);
                player_sprite_timer = 0;
                if (draging_item != nullptr) {
                    state = COLLECT;
                    draging_item->start_collect(*collect_effect_sprite, collect_effect_target_x, collect_effect_target_y);
                    collect_effect_sprite->set_visible(true);
                    collect_effect_timer = COLLECT_EFFECT_TIMER_MAX;
                } else {
                    state = SWING;
                }
            }
            break;
        }
        case COLLECT: {
            if (collect_effect_timer == 0) {
                draging_item->complete_collect();
                mine_field.remove_delete(draging_item);
                draging_item = nullptr;
                collect_effect_sprite->set_visible(false);
                collect_effect_sprite->get_surface().clear();
                state = SWING;
                break;
            }
            
            s16 r = 0;
            if (collect_effect_timer >= COLLECT_EFFECT_TIMER_MAX * 3 / 4) {
                r = collect_effect_timer - COLLECT_EFFECT_TIMER_MAX / 2;
            } else if (collect_effect_timer <= COLLECT_EFFECT_TIMER_MAX / 4) {
                r = collect_effect_timer;
            }
            if (r != 0) {
                s16 cx = collect_effect_sprite->get_x();
                s16 cy = collect_effect_sprite->get_y();
                collect_effect_sprite->set_position(((s16)collect_effect_target_x + (r - 1) * cx) / r, ((s16)collect_effect_target_y + (r - 1) * cy) / r);
            }
            collect_effect_timer--;
            break;
        }
        default:
            break;
    }
}

#undef ROPE_POS
#undef ROPE_POS_X
#undef ROPE_POS_Y
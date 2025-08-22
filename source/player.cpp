#include "infra/vram_manager.h"
#include "game.h"
#include "miner_anim_bin.h"
#include "hook_png_bin.h"

Player::Player(const Scene &scene)
    : Container(scene), state(SWING) {
}

void Player::enter() {
    Container::enter();

    AnimData miner(miner_anim_bin);
    add(player_sprite = new AnimSprite(scene, miner, {0, 1}));
    player_sprite->set_position(114, 6);
    player_sprite->set_priority(3);
    player_sprite->set_visible(true);

    ImageData hook_image(hook_png_bin);
    add(hook_sprite = new AffineSprite(scene, 16, 16, PALETTE_WHEEL));
    hook_sprite->set_priority(2);
    hook_sprite->set_image(hook_image, 0, 8, 0, 0, 16, 16);
    hook_sprite->set_visible(true);

    rope_surface = &vram_manager.allocate_surface(CHAR_BLOCK_OBJ, 2, 2);
    rope_surface->clear();
    rope_surface->draw_image(hook_image, 0, 0, 0, 0, 16, 8);
    rope_surface->draw_image(hook_image, 0, 0, 0, 8, 16, 8);
    add(rope_head_sprite = new AffineSprite(scene, *rope_surface, PALETTE_WHEEL));
    rope_head_sprite->set_priority(2);

    rope_affine = vram_sprite_manager.allocate_affine_matrix();
    
    player_sprite_timer = 0;
    state = SWING;
    rope_length = ROPE_LENGTH_MIN;
}

void Player::exit() {
    remove_delete(player_sprite);
    remove_delete(hook_sprite);
    remove_delete(rope_head_sprite);
    for (AffineSprite *rope_sprite : rope_sprites) {
        remove_delete(rope_sprite);
    }
    rope_sprites.clear();
    delete rope_surface;
    rope_affine = nullptr;

    Container::exit();
}

void Player::draw() {
    player_sprite->set_frame(player_sprite_timer / 10);

    u32 sin_base = rope_swing_timer * 0x10000 / ROPE_SWING_TIMER_MAX;
    FIXED swing_angle = fxmul(lu_sin(sin_base) >> 4, int2fx(80));
    FIXED sin_angle = lu_sin(fxmul(swing_angle, 182)) >> 4;
    FIXED cos_angle = lu_cos(fxmul(swing_angle, 182)) >> 4;

    AffineMatrix matrix;
    matrix.rotate(swing_angle);
    hook_sprite->set_affine_matrix(matrix);
    hook_sprite->set_center_position(
        ROPE_START_X + 1 + (sin_angle * (rope_length + 8) >> FIX_SHIFT),
        ROPE_START_Y + (cos_angle * (rope_length + 8) >> FIX_SHIFT));

    for (AffineSprite *rope_sprite : rope_sprites) {
        rope_sprite->set_visible(false);
    }

    matrix.reset();
    matrix.scale(int2fx(1), int2fx(2));
    matrix.rotate(swing_angle);
    matrix.apply(*rope_affine);
    u16 rope_length_remaining, rope_index;
    for (rope_length_remaining = rope_length, rope_index = 0; rope_length_remaining > 32; rope_length_remaining -= 32, rope_index++) {
        if (rope_index >= rope_sprites.size()) {
            AffineSprite *rope_sprite = new AffineSprite(scene, *rope_surface, PALETTE_WHEEL, rope_affine);
            add(rope_sprite);
            rope_sprite->set_priority(2);
            rope_sprites.push_back(rope_sprite);
        }

        AffineSprite *rope_sprite = rope_sprites[rope_index];
        rope_sprite->set_center_position(
            ROPE_START_X + 1 + (sin_angle * (rope_length_remaining - 16) >> FIX_SHIFT),
            ROPE_START_Y + (cos_angle * (rope_length_remaining - 16) >> FIX_SHIFT));
        rope_sprite->set_visible(true);
    }
    
    matrix.reset();
    matrix.scale(int2fx(1), int2fx(2) * rope_length_remaining / 32);
    matrix.rotate(swing_angle);
    rope_head_sprite->set_center_position(
        ROPE_START_X + 1 + (sin_angle * rope_length_remaining / 2 >> FIX_SHIFT),
        ROPE_START_Y + (cos_angle * rope_length_remaining / 2 >> FIX_SHIFT));
    rope_head_sprite->set_affine_matrix(matrix);
    rope_head_sprite->set_visible(true);

    Container::draw();
}

void Player::update() {
    switch (state)
    {
        case SWING:
        {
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
        case THROW:
        {
            rope_length += 1;
            if (rope_length > 140) {
                state = DRAG;
            }
            break;
        }
        case DRAG:
        {
            player_sprite_timer++;
            if (player_sprite_timer >= 50) {
                player_sprite_timer = 0;
            }

            rope_length -= 1;
            if (rope_length <= ROPE_LENGTH_MIN) {
                rope_length = ROPE_LENGTH_MIN;
                player_sprite_timer = 0;
                state = SWING;
            }
            break;
        }
    
    default:
        break;
    }

    Container::update();
}

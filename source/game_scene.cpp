#include "game.h"
#include "infra/vram_manager.h"
#include "infra/vram_sprite.h"
#include "infra/sprite.h"
#include "palette_bin.h"
#include "bg1_png_bin.h"
#include "bg2_png_bin.h"
#include "bg3_png_bin.h"
#include "bg4_png_bin.h"
#include "miner_anim_bin.h"
#include "item_anim_bin.h"
#include "font_png_bin.h"

struct game_state game_state = {
    .money = 0,
    .money_target = 100,
    .level = 1,
    .time = 60 * 60,
    .num_bomb = 0,
};

struct bg_image_data {
    ImageData image;
    u8 palette;
};

static struct bg_image_data get_bg_image_data(u16 level) {
    switch (((level - 1) / 2) % 4) {
        default:
        case 0:
            return { ImageData(bg1_png_bin), PALETTE_BG_1 };
        case 1:
            return { ImageData(bg2_png_bin), PALETTE_BG_2 };
        case 2:
            return { ImageData(bg3_png_bin), PALETTE_BG_3 };
        case 3:
            return { ImageData(bg4_png_bin), PALETTE_BG_4 };
    }
}

GameScene::GameScene()
    : Scene(),
    top_panel(new TopPanel(*this)),
    player(new Player(*this)) {
    add(top_panel);
    add(player);
}

void GameScene::enter() {
    // Set first tile to transparent
    vram_manager.allocate_surface(0, 1, 1).clear();

    struct bg_image_data bg_data = get_bg_image_data(game_state.level);
    VramSurface &bg_surface = vram_manager.allocate_surface(0, 30, 18);
    bg_surface.draw_image(bg_data.image, 0, 0, 0, 0, bg_data.image.data.width, bg_data.image.data.height);

    VramScreenBlockRegular &bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    bg_screen_block.clear();
    bg_screen_block.put_surface(bg_surface, bg_data.palette, 0, 0, 0, 0, 30, 18);

    bg.set_offset(0, -16);
    bg.set_screen_block(bg_screen_block, bg_surface, 3);

    Scene::enter();
    
    VramControl::set_mode(DCNT_MODE0);
    VramControl::set_obj_mapping_mode(DCNT_OBJ_1D);
    bg.set_visible(true);
    VramControl::set_obj_visible(true);

    Sprite::keep_vram_sprites = true;
}

void GameScene::draw() {
    Scene::draw();
}

void GameScene::update() {
    key_poll();
    Scene::update();

    game_state.time--;
    if (game_state.time == 0) {
        game_state.level++;
        game_state.time = 60 * 60; // reset time to 1 minute
        set_next_scene(*this);
    }
}

void GameScene::exit() {
    bg.set_visible(false);
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}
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
    game_state({ .money = 0, .money_target = 100, .level = 1, .time = 60 * 60, .num_bomb = 0 }),
    top_panel(new TopPanel(*this, game_state)) {
    add(top_panel);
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

    /*
    vram_sprite_manager.reset();

    AnimData miner(miner_anim_bin);
    player = new AnimSprite(*this, miner, {0, 1});
    add(player);

    player->set_position(114, 6);
    player->set_priority(3);
    player->set_visible(true);

    asprite = new AffineSprite(*this, 32, 32, PALETTE_ITEM1);
    AnimData item(item_anim_bin);
    asprite->set_center_position(16, 16);
    asprite->set_priority(2);
    const AnimData::anim_img_frame_data &img = item.img_frames[item.layer_frames[2].img_index];
    asprite->set_image(item.img_data, img.x, img.y, 0, 0, img.width, img.height);
    asprite->set_visible(true);
    add(asprite);*/
}

void GameScene::draw() {
    Scene::draw();
}

void GameScene::update() {
    Scene::update();

    game_state.time--;
    if (game_state.time == 0) {
        game_state.level++;
        game_state.time = 60 * 60; // reset time to 1 minute
        set_next_scene(*this);
    }
    
    /*
    player_anim_frame_cd++;
    if (player_anim_frame_cd >= 10) {
        player_anim_frame_cd = 0;
        player->set_frame((player->get_frame() + 1) % 5);
    }

    rotate++;
    if (rotate >= 360) {
        rotate = 0;
    }

    AffineMatrix matrix;
    matrix.rotate(rotate << 8);
    asprite->set_affine_matrix(matrix);*/
}

void GameScene::exit() {
    bg.set_visible(false);
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}
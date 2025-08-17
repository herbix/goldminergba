#include "game.h"
#include "infra/vram_manager.h"
#include "infra/vram_sprite.h"
#include "infra/sprite.h"
#include "palette_bin.h"
#include "bg1_png_bin.h"
#include "toppaneltiles_png_bin.h"
#include "toppanel_bin.h"
#include "miner_anim_bin.h"
#include "item_anim_bin.h"
#include "font_png_bin.h"

void GameScene::enter() {
    ImageData bg1(bg1_png_bin);
    ImageData toppaneltiles(toppaneltiles_png_bin);

    VramSurface &blank_surface = vram_manager.allocate_surface(0, 1, 1);
    blank_surface.clear(0, 0, 16, 16);

    VramSurface &bg_surface = vram_manager.allocate_surface(0, 30, 18);
    bg_surface.draw_image(bg1, 0, 0, 0, 0, bg1.data.width, bg1.data.height);

    VramSurface &toppaneltiles_surface = vram_manager.allocate_surface(0, toppaneltiles.data.width / 8, toppaneltiles.data.height / 8);
    toppaneltiles_surface.draw_image(toppaneltiles, 0, 0, 0, 0, toppaneltiles.data.width, toppaneltiles.data.height);

    VramScreenBlockRegular &bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    bg_screen_block.clear();
    bg_screen_block.put_surface(bg_surface, PALETTE_BG_1, 0, 0, 0, 0, 30, 18);

    TileMapData toppanel_tiles(toppanel_bin);
    VramScreenBlockRegular &toppanel_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    toppanel_screen_block.clear();
    toppanel_screen_block.put_tilemap(toppaneltiles_surface, toppanel_tiles, PALETTE_TOP_PANEL, 0, 0, 0, 0, toppanel_tiles.data.width, toppanel_tiles.data.height);

    VramControl::set_mode(DCNT_MODE0);
    VramControl::set_obj_mapping_mode(DCNT_OBJ_1D);
    VramControl::set_obj_visible(true);

    toppanel_bg.set_offset(0, 1);
    toppanel_bg.set_screen_block(toppanel_screen_block, toppaneltiles_surface, 3);
    toppanel_bg.set_visible(true);

    bg.set_offset(0, -16);
    bg.set_screen_block(bg_screen_block, bg_surface, 3);
    bg.set_visible(true);

    Sprite::keep_vram_sprites = true;
    vram_sprite_manager.reset();

    AnimData miner(miner_anim_bin);
    player = new AnimSprite(*this, miner, {0, 1});
    add(player);

    player->set_position(114, 6);
    player->set_priority(3);
    player->set_visible(true);

    FontData font(font_png_bin);
    Sprite *sprite = new Sprite(*this, 64, 32, PALETTE_ITEM3); 
    sprite->set_position(30, 4);
    sprite->set_priority(3);
    sprite->get_surface().draw_font(font, "$0", 0, 0, 10);
    sprite->get_surface().draw_font(font, "$100", 0, 14, 9);
    sprite->set_visible(true);
    add(sprite);

    sprite = new Sprite(*this, 32, 32, PALETTE_ITEM3);
    sprite->set_position(219, 4);
    sprite->set_priority(3);
    sprite->get_surface().draw_font(font, "60", 0, 0, 9);
    sprite->get_surface().draw_font(font, "1", 0, 14, 9);
    sprite->set_visible(true);
    add(sprite);

    asprite = new AffineSprite(*this, 32, 32, PALETTE_ITEM1);
    AnimData item(item_anim_bin);
    asprite->set_center_position(16, 16);
    asprite->set_priority(2);
    const AnimData::anim_img_frame_data &img = item.img_frames[item.layer_frames[2].img_index];
    asprite->set_image(item.img_data, img.x, img.y, 0, 0, img.width, img.height);
    asprite->set_visible(true);
    add(asprite);
}

void GameScene::draw() {
    Scene::draw();
}

void GameScene::update() {
    Scene::update();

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
    asprite->set_affine_matrix(matrix);
}

void GameScene::exit() {
    toppanel_bg.set_visible(false);
    bg.set_visible(false);

    vram_manager.reset();
    vram_sprite_manager.reset();
}
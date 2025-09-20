#include "title_scene.h"
#include "common.h"
#include "infra/vram_manager.h"
#include "title_bg_png_bin.h"
#include "palette_bin.h"
#include "game_state.h"
#include "info_scene.h"

extern InfoScene info_scene;

TitleScene::TitleScene() : Scene(), title_bg(3), timer_set(scene) {
    add(&timer_set);
}

void TitleScene::enter() {
    vram_control.set_mode(DCNT_MODE0);
    blend_controller.blend_black(BLD_ALL, 16);
    timer_set.fade_in_black(10);
    
    PaletteData palette(palette_bin, palette_bin_size);
    for (u8 i = PALETTE_TITLE; i < PALETTE_TITLE + 12; i++) {
        palette.set_bg_palette(i, i - PALETTE_TITLE + 4);
    }

    TileSetData title_tileset(title_bg_png_bin);
    VramSurface &title_bg_surface = vram_manager.allocate_surface(0, 30, 20, true);
    title_bg_surface.draw_tile_set(title_tileset);
    VramScreenBlockRegular &title_bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    title_bg_screen_block.clear(0, 0, title_bg_screen_block.tile_width, title_bg_screen_block.tile_height);
    title_bg_screen_block.put_surface(title_bg_surface, PALETTE_TITLE, 0, 0, 0, 0, title_bg_surface.tile_width, title_bg_surface.tile_height);
    title_bg.set_offset(0, 0);
    title_bg.set_screen_block(title_bg_screen_block, title_bg_surface, 3);
    title_bg.set_visible(true);

    Scene::enter();

    exiting_title = false;
}

void TitleScene::exit() {
    PaletteData palette(palette_bin, palette_bin_size);
    for (u8 i = PALETTE_BG; i < PALETTE_BG + 12; i++) {
        palette.set_bg_palette(i, i);
    }

    title_bg.set_visible(false);

    Scene::exit();
    vram_manager.reset();
}

void TitleScene::update() {
    key_poll();
    Scene::update();

    if (!exiting_title && key_hit(KEY_START)) {
        exiting_title = true;
        timer_set.fade_out_black(10, [this]() {
            info_scene.mode = InfoScene::START_GAME;
            game_state.reset();
            set_next_scene(info_scene);
        });
    }
}
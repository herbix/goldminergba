#include "infra/vram_manager.h"
#include "infra/vram_sprite.h"
#include "infra/vram_screen_block.h"
#include "infra/blend.h"
#include "info_scene.h"
#include "common.h"
#include "info_bg_png_bin.h"
#include "info_board_tiles_png_bin.h"
#include "info_board_bin.h"

InfoScene::InfoScene() : Scene(), info_bg(1), board_bg(2) {
}

void InfoScene::enter() {
    vram_control.set_mode(DCNT_MODE1);
    // blend_controller.blend_black(BLD_ALL, 16);
    
    TileSetData info_bg_tileset(info_bg_png_bin);
    VramSurface &info_bg_surface = vram_manager.allocate_surface(0, 30, 20, true);
    info_bg_surface.draw_tile_set(info_bg_tileset);

    VramScreenBlockRegular &info_bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    info_bg_screen_block.clear(0, 0, info_bg_screen_block.tile_width, info_bg_screen_block.tile_height);
    info_bg_screen_block.put_surface(info_bg_surface, PALETTE_INFO_BG, 0, 0, 0, 0, info_bg_surface.tile_width, info_bg_surface.tile_height);

    info_bg.set_offset(0, 0);
    info_bg.set_screen_block(info_bg_screen_block, info_bg_surface, 3);
    info_bg.set_visible(true);

    TileSetData board_tileset(info_board_tiles_png_bin);
    VramSurface &board_surface = vram_manager.allocate_surface(2, board_tileset.data.tile_num, 1, true);
    board_surface.draw_tile_set(board_tileset);
    VramSurface8Bpp &board_surface8bpp = static_cast<VramSurface8Bpp&>(board_surface);

    VramScreenBlockAffine &board_screen_block = vram_manager.allocate_screen_block_affine(BG_AFF_32x32);
    board_screen_block.fill(0, 0, board_screen_block.tile_width, board_screen_block.tile_height, board_surface.base_index);
    TileMapData board_tilemap(info_board_bin);
    board_screen_block.put_tilemap(board_surface8bpp, board_tilemap, 0, 0, 0, 0, board_tilemap.data.width, board_tilemap.data.height);

    //board_bg.set_offset(0, 0);
    board_bg.set_screen_block(board_screen_block, board_surface8bpp, 2);
    board_bg.set_visible(true);

    VramSurface8Bpp &text_surface = static_cast<VramSurface8Bpp&>(vram_manager.allocate_surface(2, 17, 7, true));
    text_surface.fill(0, 0, text_surface.tile_width * VramSurface::TILE_SIZE, text_surface.tile_height * VramSurface::TILE_SIZE, 182);
    board_screen_block.put_surface(text_surface, 0, 0, 1, 1, text_surface.tile_width, text_surface.tile_height);

    Scene::enter();
}

void InfoScene::exit() {
    info_bg.set_visible(false);
    Scene::exit();

    vram_manager.reset();
    vram_sprite_manager.reset();
}


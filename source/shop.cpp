#include <cstdlib>
#include "shop.h"
#include "infra/vram_manager.h"
#include "infra/vram_sprite.h"
#include "shoptiles_png_bin.h"
#include "shopbg_bin.h"
#include "shopkeeper_bin.h"
#include "shopitem_png_bin.h"

ShopScene::ShopScene() : Scene(), shop_bg(3), keeper_and_text(2), fade_controller(*this) {
    add(&fade_controller);
}

void ShopScene::enter() {
	std::srand(REG_VCOUNT + random_counter);

    VramControl::set_mode(DCNT_MODE0);
    fade_controller.fade_in(10);

    // Set first tile to transparent
    vram_manager.allocate_surface(0, 1, 1).clear();
    
    TileSetData shoptiles(shoptiles_png_bin);
    shop_bg_surface = &vram_manager.allocate_surface(0, shoptiles.data.tile_num, 1);
    shop_bg_surface->draw_tile_set(shoptiles);
    
    TileMapData shop_bg_tiles(shopbg_bin);
    VramScreenBlockRegular &shop_bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    shop_bg_screen_block.clear();
    shop_bg_screen_block.put_tilemap(*shop_bg_surface, shop_bg_tiles, PALETTE_SHOP, 0, 0, 0, 0, shop_bg_tiles.data.width, shop_bg_tiles.data.height);
    shop_bg.set_offset(0, 0);
    shop_bg.set_screen_block(shop_bg_screen_block, *shop_bg_surface, 3);
    shop_bg.set_visible(true);

    TileMapData keeper(shopkeeper_bin);
    VramScreenBlockRegular &keeper_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    item_desc_surface = &vram_manager.allocate_surface(0, 26, 4);
    item_desc_surface->clear();
    help_text_surface = &vram_manager.allocate_surface(0, 21, 4);
    help_text_surface->clear();
    keeper_screen_block.clear();
    keeper_screen_block.put_tilemap(*shop_bg_surface, keeper, PALETTE_SHOP, 0, 0, 20, 6, keeper.data.width, keeper.data.height);
    keeper_screen_block.put_surface(*item_desc_surface, PALETTE_SHOP, 0, 0, 2, 16, item_desc_surface->tile_width, item_desc_surface->tile_height);
    keeper_screen_block.put_surface(*help_text_surface, PALETTE_SHOP, 0, 0, 1, 4, help_text_surface->tile_width, help_text_surface->tile_height);
    keeper_and_text.set_offset(0, 0);
    keeper_and_text.set_screen_block(keeper_screen_block, *shop_bg_surface, 3);
    keeper_and_text.set_visible(true);

    AnimDataV2 shop_item_anim_data(shopitem_png_bin);
    for (u16 i = 0; i < shop_item_anim_data.data.img_num; i++) {
        auto img_frame = shop_item_anim_data.img_frames[i];
        VramSurface &shop_item_surface = vram_manager.allocate_surface(CHAR_BLOCK_OBJ, img_frame.tile_width, img_frame.tile_height);
        shop_item_surface.clear();
        shop_item_surface.draw_tile_set(shop_item_anim_data.tile_set_data, img_frame.tile_index);
        shop_item_surfaces.push_back(&shop_item_surface);
    }

    Scene::enter();

    VramControl::set_obj_mapping_mode(DCNT_OBJ_1D);
    VramControl::set_obj_visible(true);
}

void ShopScene::exit() {
    shop_bg.set_visible(false);
    keeper_and_text.set_visible(false);
    Scene::exit();

    delete shop_bg_surface;
    delete item_desc_surface;
    delete help_text_surface;
    shop_bg_surface = nullptr;
    item_desc_surface = nullptr;
    help_text_surface = nullptr;
    for (VramSurface *surface : shop_item_surfaces) {
        delete surface;
    }
    shop_item_surfaces.clear();

    vram_manager.reset();
    vram_sprite_manager.reset();
}

void ShopScene::draw() {
    Scene::draw();
}

void ShopScene::update() {
    key_poll();
    Scene::update();
}

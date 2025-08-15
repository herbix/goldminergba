#include <tonc.h>
#include "bg1_png_bin.h"
#include "toppaneltiles_png_bin.h"
#include "toppanel_bin.h"
#include "miner_anim_bin.h"
#include "palette_bin.h"
#include "infra/core.h"

int main(void) {
    irq_init(NULL);
    irq_enable(II_VBLANK);
    REG_DISPCNT = 0;
    
    PaletteData palette(palette_bin, palette_bin_size);
    for (u8 i = 0; i < palette.num_palettes; i++) {
        if (i < 5) {
            palette.set_bg_palette(i, i);
        } else {
            palette.set_obj_palette(i, i - 5);
        }
    }

    ImageData bg1(bg1_png_bin);
    ImageData toppaneltiles(toppaneltiles_png_bin);

    VramSurface &blank_surface = vram_manager.allocate_surface(0, 1, 1);
    blank_surface.clear(0, 0, 16, 16);

    VramSurface &bg_surface = vram_manager.allocate_surface(0, 30, 18);
    bg_surface.draw_image(bg1, 0, 0, 0, 0, bg1.data.width, bg1.data.height);

    VramSurface &toppaneltiles_surface = vram_manager.allocate_surface(0, toppaneltiles.data.width / 8, toppaneltiles.data.height / 8);
    toppaneltiles_surface.draw_image(toppaneltiles, 0, 0, 0, 0, toppaneltiles.data.width, toppaneltiles.data.height);

    VramScreenBlockRegular& bg_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    bg_screen_block.put_surface(bg_surface, 0, 0, 0, 0, 0, 30, 18);

    TileMapData toppanel_tiles(toppanel_bin);
    VramScreenBlockRegular& toppanel_screen_block = vram_manager.allocate_screen_block_regular(BG_REG_32x32);
    toppanel_screen_block.put_tilemap(toppaneltiles_surface, toppanel_tiles, 4, 0, 0, 0, 0, toppanel_tiles.data.width, toppanel_tiles.data.height);

    VramControl::set_mode(DCNT_MODE0);
    VramControl::set_obj_mapping_mode(DCNT_OBJ_1D);
    VramControl::set_obj_visible(true);

    VramRegularBg toppanel_bg(2);
    VramRegularBg bg(3);

    toppanel_bg.set_offset(0, 1);
    toppanel_bg.set_screen_block(toppanel_screen_block, toppaneltiles_surface, 3);
    toppanel_bg.set_visible(true);

    bg.set_offset(0, -16);
    bg.set_screen_block(bg_screen_block, bg_surface, 3);
    bg.set_visible(true);
    
    AnimData miner(miner_anim_bin);
    VramSurface &miner_surface = vram_manager.allocate_surface(4, 4, 4);
    miner_surface.draw_image(miner.img_data, 0, 0, 0, 0, miner.img_data.data.width, miner.img_data.data.height);
    VramSpriteRegular sprite = vram_sprite_manager.allocate_regular();
    u16 y = 100;
    sprite.set_image(miner_surface, ATTR0_SQUARE, ATTR1_SIZE_32x32, 0, 1, 3);
    sprite.set_position(100, y);
    sprite.show();

    while (true) {
        VBlankIntrWait();

        y = (y + 1) % 100;
        sprite.set_position(100, y);
    }
}
#include <tonc.h>
#include "bg1_png_bin.h"
#include "toppaneltiles_png_bin.h"
#include "toppanel_bin.h"
#include "miner_anim_bin.h"
#include "palette_bin.h"
#include "infra/core.h"
#include "infra/types.h"

int main(void) {
    irq_init(NULL);
    irq_enable(II_VBLANK);
    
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
    AnimData miner(miner_anim_bin);

    VramSurface &blank_surface = vram_manager.allocate_surface(0, 1, 1);
    blank_surface.clear(0, 0, 16, 16);

    VramSurface &bg_surface = vram_manager.allocate_surface(0, 30, 18);
    bg_surface.draw_image(bg1, 0, 0, 0, 0, bg1.data.width, bg1.data.height);

    VramSurface &toppaneltiles_surface = vram_manager.allocate_surface(0, toppaneltiles.data.width / 8, toppaneltiles.data.height / 8);
    toppaneltiles_surface.draw_image(toppaneltiles, 0, 0, 0, 0, toppaneltiles.data.width, toppaneltiles.data.height);

    VramScreenBlock& bg_screen_block = vram_manager.allocate_screen_block(1);
    SCR_ENTRY *screen = se_mem[bg_screen_block.sbb_id];
    for (u16 y = 0, idx = bg_surface.base_index; y < 18; y++) {
        for (u16 x = 0; x < 30; x++, idx++) {
            screen[y * 32 + x] = idx | SE_PALBANK(0);
        }
    }

    const tilemap_data &toppanel_tiles_data = to_tilemap_data(toppanel_bin);

    VramScreenBlock& toppanel_screen_block = vram_manager.allocate_screen_block(1);
    SCR_ENTRY *toppanel_screen = se_mem[toppanel_screen_block.sbb_id];
    for (u16 y = 0, idx = 0; y < toppanel_tiles_data.height; y++) {
        for (u16 x = 0; x < toppanel_tiles_data.width; x++, idx++) {
            toppanel_screen[y * 32 + x] = (toppanel_tiles_data.data[idx] + toppaneltiles_surface.base_index) | SE_PALBANK(4);
        }
    }

    REG_BG_OFS[2].x = 0;
    REG_BG_OFS[2].y = 1;
	REG_BGCNT[2] = BG_SBB(toppanel_screen_block.sbb_id) | BG_CBB(0) | BG_PRIO(3);
    
    REG_BG_OFS[3].x = 0;
    REG_BG_OFS[3].y = -16;
	REG_BGCNT[3] = BG_SBB(bg_screen_block.sbb_id) | BG_CBB(0) | BG_PRIO(3);

	REG_DISPCNT = DCNT_MODE0 | DCNT_BG3 | DCNT_BG2;


    while (true) {
        VBlankIntrWait();

    }
}
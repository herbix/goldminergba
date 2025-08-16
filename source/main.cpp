#include <tonc.h>
#include "bg1_png_bin.h"
#include "toppaneltiles_png_bin.h"
#include "toppanel_bin.h"
#include "miner_anim_bin.h"
#include "palette_bin.h"
#include "infra/core.h"
#include "game.h"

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

    GameScene game_scene;
    Scene::main_loop(game_scene);
    
    /*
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
    }*/
}
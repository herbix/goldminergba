#include <tonc.h>
#include "palette_bin.h"
#include "game.h"
#include "shop.h"

GameScene game_scene;
ShopScene shop_scene;

static void load_palette() {
    PaletteData palette(palette_bin, palette_bin_size);
    for (u8 i = 0; i < palette.num_palettes; i++) {
        if (i < 6) {
            palette.set_bg_palette(i, i);
        } else {
            palette.set_obj_palette(i, i - 6);
        }
    }
}

int main(void) {
    irq_init(NULL);
    irq_enable(II_VBLANK);
    REG_DISPCNT = 0;

    load_palette();

    Scene::main_loop(shop_scene);
}
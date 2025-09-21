#include <tonc.h>
#include "palette_bin.h"
#include "game_scene.h"
#include "shop.h"
#include "info_scene.h"
#include "title_scene.h"
#include "game_state.h"

GameScene game_scene;
ShopScene shop_scene;
InfoScene info_scene;
TitleScene title_scene;

static void load_palette() {
    PaletteData palette(palette_bin, palette_bin_size);

    for (u8 i = 0; i < palette.num_palettes; i++) {
        if (i < NUM_BG_PALETTE) {
            if (i < 16) {
                palette.set_bg_palette(i, i);
            }
        } else {
            palette.set_obj_palette(i, i - NUM_BG_PALETTE);
        }
    }
}

int main(void) {
    irq_init(NULL);
    irq_enable(II_VBLANK);
    REG_DISPCNT = 0;

    load_palette();
    save_state.load();

    Scene::main_loop(title_scene);
}